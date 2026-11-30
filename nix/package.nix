{
  lib,
  stdenv,
  fetchurl,
  autoPatchelfHook,
  wayland,
  libxkbcommon,
  pipewire,
  curl,
  systemdLibs,
  vulkan-loader,
  xdg-utils,
  desktop-file-utils,
}:

stdenv.mkDerivation (finalAttrs: {
  pname = "mime";
  version = "0.1.1";

  src = fetchurl {
    url = "https://github.com/vexcited/mime/releases/download/${finalAttrs.version}/mime-x86_64-linux.tar.gz";
    hash = "sha256-WYdG9XnYBdjzfeY1DKrEPvdx5KCtELtTtuA8hRVcfzU=";
  };
  sourceRoot = ".";

  nativeBuildInputs = [ autoPatchelfHook ];

  buildInputs = [
    wayland
    libxkbcommon
    curl
    systemdLibs
    (lib.getLib stdenv.cc.cc)
  ];

  runtimeDependencies = [
    vulkan-loader
    pipewire
  ];

  propagatedUserEnvPkgs = [
    xdg-utils
    desktop-file-utils
  ];

  installPhase = ''
    runHook preInstall
    install -Dm755 mime $out/bin/mime
    runHook postInstall
  '';

  meta = {
    description = "Running Windows programs on Linux by reimplementing Windows.";
    homepage = "https://code.vexcited.com/mime/mime";
    platforms = [ "x86_64-linux" ];
    sourceProvenance = [ lib.sourceTypes.binaryNativeCode ];
    mainProgram = "mime";
  };
})
