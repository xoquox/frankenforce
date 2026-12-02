# Externe Bibliotheken und Werkzeuge

Das Quellcode-Repository bündelt keine dieser Bibliotheken. Ihre Rechte bleiben
bei den jeweiligen Urhebern. Wer später Binärdateien mit Bibliotheken ausliefert,
muss die Lizenzen der tatsächlich mitgelieferten Versionen mitführen/beachten.

| Komponente | Verwendung | Lizenzhinweis / Primärquelle |
|---|---|---|
| SDL 2.x | Fenster, Eingaben, CPU-Pixel-Ausgabe | zlib-Lizenz, https://www.libsdl.org/license.php |
| zlib | komprimierte Karten | zlib-Lizenz, https://zlib.net/zlib_license.html |
| libc / libm | native C-Laufzeit | hängt vom Zielsystem ab; nicht gebündelt |
| Python 3, numpy, rasterio, pyproj | ausschließlich Import-/Entwicklungswerkzeuge | separat vom Paketmanager installiert; deren Lizenzen und transitive Abhängigkeiten bleiben erhalten |
| GCC / Make / Nix | Build-Werkzeuge | separat installiert, nicht Bestandteil des Spielpakets |

SDL2 und zlib erlauben die Verwendung durch MIT-lizenzierten eigenen Spielcode.
Das ändert ihre eigenen Lizenzbedingungen nicht. Eine Systembibliothek mit
anderer Lizenz kann bei späterer statischer oder gebündelter Auslieferung weitere
Pflichten auslösen. Der Nix-Entwicklungsbuild mit SDL2/SDL3-Kompatibilitätsschicht
ist kein pauschal lizenzierter Binärrelease und kein Nachweis alter Linux-Kompatibilität.

Geodaten werden getrennt in [LICENSING.md](LICENSING.md) und [NOTICE](NOTICE)
behandelt. Originalassets anderer Spiele werden nicht mitgeliefert.
