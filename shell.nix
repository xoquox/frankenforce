{ pkgs ? import <nixpkgs> {} }:
let sdl12 = import ./nix/sdl12.nix { inherit pkgs; };
in pkgs.mkShell {
  packages = with pkgs; [ gcc gnumake pkg-config sdl12 zlib alsa-lib xorg.libX11
    python3 ];
}
