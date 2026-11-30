## Requirements

### macOS >=26

```sh
xcode-select --install
brew install llvm lld cmake ninja

# apple's clang can't produce windows binaries so force to use the one from llvm.
export PATH="$(brew --prefix llvm)/bin:$PATH"
```

### Linux

Running Mime requires x86_64 Linux with KVM enabled and RW access to `/dev/kvm`.

#### Arch Linux

```sh
sudo pacman -Syu --needed base-devel clang llvm lld cmake ninja wayland libxkbcommon \
  libpipewire curl vulkan-icd-loader
```

#### Debian and Ubuntu

```sh
sudo apt install clang lld llvm cmake ninja-build pkg-config libwayland-dev \
  libwayland-bin libxkbcommon-dev libcurl4-openssl-dev libsystemd-dev \
  libpipewire-0.3-dev libvulkan1
```

#### Fedora

```sh
sudo dnf install clang lld llvm cmake ninja-build pkgconf-pkg-config wayland-devel \
  libxkbcommon-devel libcurl-devel systemd-devel pipewire-devel vulkan-loader
```

#### NixOS

```sh
nix develop
```

The shell has the toolchain and libraries, the build below works as is.

## Build

```sh
cmake -B build -G Ninja
cmake --build build
```

## Run

```sh
sudo build/mime up
build/mime run /path/to/program.exe
build/mime down
```

`up` runs as root because it reads this machine's firmware tables from `/sys/firmware` for the guest, then drops back to you.

| Path                                       | Content                                |
|--------------------------------------------|----------------------------------------|
| `~/.local/share/com.vexcited.mime/drive_c` | The C: drive seen by Windows programs. |
| `~/.local/state/com.vexcited.mime/vmm.log` | Kernel and machine log.                |

Mime names its directories `com.vexcited.mime`. Until 1.0.0, any command moves the ones named `mime` of an older build there, and links what lies on another disk.

Each set of XDG directories gives a machine of its own, so machines started with another `XDG_*_HOME`/`XDG_RUNTIME_DIR` run side by side. Two starts on the same directories meet on the same lock, and one machine per set runs.

## Issues or PRs

If you're on GitHub, you should use [code.vexcited.com](https://code.vexcited.com/mime/mime/issues) instead. GitHub is a read-only mirror.

## Commits

You should absolutely follow [Conventional Commits](https://www.conventionalcommits.org).
