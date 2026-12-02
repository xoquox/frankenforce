{ pkgs ? import <nixpkgs> {} }:
pkgs.stdenv.mkDerivation {
  pname = "frankenforce-sdl12";
  version = "1.2.15";
  src = pkgs.fetchurl {
    url = "https://www.libsdl.org/release/SDL-1.2.15.tar.gz";
    hash = "sha256-1tMWp5Pl40gVXw3ZO5eXmJM/uYqh7evMEIgp1kdKrQA=";
  };
  nativeBuildInputs = [ pkgs.pkg-config ];
  buildInputs = with pkgs.xorg; [ libX11 libXext libXrandr libXrender ];
  configureFlags = [ "--disable-audio" "--disable-cdrom" "--disable-joystick" "--disable-video-opengl" "--disable-video-dga" "--disable-video-fbcon" ];
  enableParallelBuilding = true;
}
