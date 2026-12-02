{ pkgs ? import <nixpkgs> {} }:
pkgs.mkShell {
  packages = with pkgs; [ gcc gnumake pkg-config SDL2 zlib (python3.withPackages (p: [p.numpy p.rasterio p.pyproj])) ];
}
