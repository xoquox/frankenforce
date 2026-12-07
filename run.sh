#!/bin/sh
set -eu
cd "$(dirname "$0")"
if [ ! -x ./frankenforce ]; then
  printf '%s\n' 'Frankenforce fehlt. Bitte ein fertiges Spielpaket verwenden oder zuerst make ausfuehren.' >&2
  exit 1
fi
exec ./frankenforce "$@"
