{ pkgs ? import <nixpkgs> {} }:
pkgs.mkShell {
  packages = [ (pkgs.python3.withPackages (p: [p.numpy p.rasterio p.pyproj p.pillow])) ];
}
