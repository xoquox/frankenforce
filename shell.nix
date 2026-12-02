{ pkgs ? import <nixpkgs> {} }:
let sdl12 = import ./nix/sdl12.nix { inherit pkgs; };
in pkgs.mkShell {
  packages = with pkgs; [ gcc gnumake pkg-config sdl12 zlib
    (python3.withPackages (p: [p.numpy p.rasterio p.pyproj])) ];
}
