#include "../pagefile.h"
#include "../invoker.h"

#include <errno.h>
#include <fcntl.h>
#include <linux/fs.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/random.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/swap.h>
#include <sys/wait.h>
#include <unistd.h>

#define PAGEFILE_NAME "pagefile.sys"
#define MIN_SIZE (1ull << 30)
#define DISK_LEFT_MIN (4ull << 30)
#define RESTART_GRACE_S 5

/* the header mkswap writes, version 1, in the first page. */
typedef struct SwapHeader {
    uint8_t boot[1024];
    uint32_t version, last_page, bad_pages;
    uint8_t uuid[16];
    char label[16];
} SwapHeader;

static uint64_t host_memory(void)
{
    FILE *f = fopen("/proc/meminfo", "r");
    unsigned long long kb = 0;
    if (f) {
        if (fscanf(f, "MemTotal: %llu kB", &kb) != 1)
            kb = 0;
        fclose(f);
    }
    return (uint64_t)kb << 10;
}

/* the size windows would pick for a page file it manages, the memory of the machine, if the disk keeps room. */
static uint64_t wanted_size(int dir)
{
    struct statvfs fs;
    if (fstatvfs(dir, &fs) != 0)
        return 0;
    uint64_t free = (uint64_t)fs.f_bavail * fs.f_frsize;
    uint64_t left = MIME_MAX(DISK_LEFT_MIN, (uint64_t)fs.f_blocks * fs.f_frsize / 10);
    uint64_t size = MIME_MIN(host_memory(), free > left ? free - left : 0);
    return MIME_ALIGN_DOWN(size, 1ull << 20);
}

/* the machine's files belong to the user, so a first start makes them as the user. */
static bool ensure_paths(const MimePaths *paths)
{
    if (mime_dir_exists(paths->data))
        return true;
    pid_t pid = fork();
    if (pid == 0)
        _exit(mime_invoker_drop() && mime_paths_ensure(paths) ? 0 : 1);
    int status = 0;
    return pid > 0 && waitpid(pid, &status, 0) == pid && WIFEXITED(status) && !WEXITSTATUS(status);
}

static void fd_path(int fd, char *out, size_t size) { snprintf(out, size, "/proc/self/fd/%d", fd); }

/* a file of root alone, linked once: what the user's directory may hold under the name is never trusted. */
static bool ours(int fd)
{
    struct stat st;
    return fstat(fd, &st) == 0 && S_ISREG(st.st_mode) && st.st_uid == 0 && st.st_nlink == 1 &&
           !(st.st_mode & (S_IRWXG | S_IRWXO));
}

static bool still_named(int dir, int fd)
{
    struct stat a, b;
    return fstat(fd, &a) == 0 && fstatat(dir, PAGEFILE_NAME, &b, AT_SYMLINK_NOFOLLOW) == 0 && a.st_dev == b.st_dev &&
           a.st_ino == b.st_ino;
}

static void remove_file(int dir, int fd)
{
    if (still_named(dir, fd))
        unlinkat(dir, PAGEFILE_NAME, 0);
}

static int create_file(int dir, uint64_t size)
{
    int fd = openat(dir, PAGEFILE_NAME, O_RDWR | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (fd < 0)
        return -1;
    /* btrfs swaps only to a file it does not copy on write, which must be set while the file is empty. */
    int flags = 0;
    if (ioctl(fd, FS_IOC_GETFLAGS, &flags) == 0) {
        flags |= FS_NOCOW_FL;
        ioctl(fd, FS_IOC_SETFLAGS, &flags);
    }
    long page = sysconf(_SC_PAGESIZE);
    SwapHeader header = {.version = 1, .last_page = (uint32_t)(size / (uint64_t)page - 1)};
    memcpy(header.label, "mime", 4);
    uint8_t *first = calloc(1, (size_t)page);
    bool made = first && fallocate(fd, 0, 0, (off_t)size) == 0 && getrandom(header.uuid, sizeof(header.uuid), 0) > 0;
    if (made) {
        memcpy(first, &header, sizeof(header));
        memcpy(first + page - 10, "SWAPSPACE2", 10);
        made = pwrite(fd, first, (size_t)page, 0) == page && fsync(fd) == 0;
    }
    free(first);
    if (!made) {
        int err = errno;
        remove_file(dir, fd);
        close(fd);
        errno = err;
        return -1;
    }
    return fd;
}

/* a machine runs while its lock is held. the lock file is not made here, root would own it. */
static bool machine_running(const MimePaths *paths)
{
    int fd = open(paths->lockfile, O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0)
        return false;
    bool running = flock(fd, LOCK_SH | LOCK_NB) != 0 && errno == EWOULDBLOCK;
    close(fd);
    return running;
}

/*
 * the file locked, swapped on. a lock held by another means the process of an earlier start owns the file: while its
 * machine runs that is the file to use, after it the file is on its way out, and a new one is made once it is gone.
 */
static int take_file(const MimePaths *paths, int dir, bool *owned)
{
    *owned = false;
    for (int attempt = 0; attempt < 4; attempt++) {
        int fd = openat(dir, PAGEFILE_NAME, O_RDWR | O_NOFOLLOW | O_CLOEXEC);
        if (fd < 0 && errno == ENOENT) {
            uint64_t size = wanted_size(dir);
            if (size < MIN_SIZE) {
                mime_warn("the disk has no room for a page file, video memory past the host's memory fails");
                return -1;
            }
            fd = create_file(dir, size);
            if (fd < 0 && errno == EEXIST)
                continue;
            if (fd < 0) {
                mime_warn("cannot make the page file in %s: %s", paths->data, strerror(errno));
                return -1;
            }
        } else if (fd < 0 || !ours(fd)) {
            mime_warn("%s/%s is not a page file mime made, the machine starts without one", paths->data, PAGEFILE_NAME);
            if (fd >= 0)
                close(fd);
            return -1;
        }
        if (flock(fd, LOCK_EX | LOCK_NB) != 0) {
            if (machine_running(paths))
                return fd;
            flock(fd, LOCK_EX);
            if (!still_named(dir, fd)) {
                close(fd);
                continue;
            }
        }
        char path[64];
        fd_path(fd, path, sizeof(path));
        if (swapon(path, 0) != 0 && errno != EBUSY) {
            /* a file of another size or a header another tool wrote is made again. */
            if (errno == EINVAL && attempt == 0) {
                remove_file(dir, fd);
                close(fd);
                continue;
            }
            mime_warn("cannot swap on the page file %s/%s: %s", paths->data, PAGEFILE_NAME, strerror(errno));
            remove_file(dir, fd);
            close(fd);
            return -1;
        }
        *owned = true;
        return fd;
    }
    return -1;
}

/* the process left behind: once told the machine runs, it waits for the machine's lock, then takes the file away. */
[[noreturn]] static void keeper(const MimePaths *paths, int dir, int fd, int control)
{
    setsid();
    /* whoever reads the output of mime up waits for it to close. */
    int null = open("/dev/null", O_RDWR | O_CLOEXEC);
    for (int i = 0; null >= 0 && i < 3; i++)
        dup2(null, i);
    char started = 0;
    /* mime up restarts a machine of another build, so a machine back within a moment keeps the file. */
    for (bool wait = read(control, &started, 1) == 1 && started; wait; wait = machine_running(paths)) {
        int lock = open(paths->lockfile, O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
        if (lock < 0)
            break;
        while (flock(lock, LOCK_SH) != 0 && errno == EINTR)
            ;
        close(lock);
        sleep(RESTART_GRACE_S);
    }
    char path[64];
    fd_path(fd, path, sizeof(path));
    /* a page file still holding pages the host cannot take back stays for the next start. */
    if (swapoff(path) == 0 || errno == EINVAL)
        remove_file(dir, fd);
    _exit(0);
}

int mime_pagefile_prepare(const MimePaths *paths)
{
    if (geteuid() != 0 || !ensure_paths(paths))
        return -1;
    int dir = open(paths->data, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (dir < 0)
        return -1;
    bool owned = false;
    int fd = take_file(paths, dir, &owned);
    int control[2] = {-1, -1};
    if (fd < 0 || !owned || pipe2(control, O_CLOEXEC) != 0) {
        if (fd >= 0)
            close(fd);
        close(dir);
        return -1;
    }
    pid_t pid = fork();
    if (pid == 0) {
        close(control[1]);
        keeper(paths, dir, fd, control[0]);
    }
    close(control[0]);
    close(fd);
    close(dir);
    if (pid < 0) {
        close(control[1]);
        return -1;
    }
    return control[1];
}

void mime_pagefile_release(int fd, bool started)
{
    if (fd < 0)
        return;
    char byte = started;
    if (write(fd, &byte, 1) != 1)
        mime_warn("the page file's keeper did not hear the machine started: %s", strerror(errno));
    close(fd);
}
