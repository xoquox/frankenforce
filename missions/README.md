# Missionen

Jede Mission ist ein Lua-4.0-Skript. `missions/index.txt` legt die Reihenfolge
in der Missionsauswahl fest. Spiel und Editor lesen dieselben Dateien.
Koordinaten sind Meter im lokalen Koordinatensystem der vorbereiteten Karte.

## Editor

`./frankenforce-editor` öffnet die Kartenansicht. **Laden** zeigt die
Missionsdateien zur Auswahl. Die Routenpunkte erscheinen im Spiel auf der
mit M geöffneten Karte. **Neue Mission** legt einen Einsatz an. Das
Dateifeld bestimmt den Namen beim Speichern, beispielsweise
`missions/einsatz.lua`. Feld anklicken, mit Strg+A leeren und den Text eingeben.
**In Missionsliste aufnehmen** trägt eine gespeicherte Datei in die Auswahl ein.
Das Spiel liest die Liste beim Start.

- Werkzeug im Menü wählen, dann mit der linken Maustaste auf die Karte setzen.
- Rechtsklick wählt ein vorhandenes Element; mit dem Auswahlwerkzeug ziehen.
- Gegner bieten Blickrichtung, Waffe, Ausrüstung und Gesicht.
- Bei Zielen lassen sich Aktionstext und Aktion einstellen.
- Entf entfernt einen ausgewählten Gegner oder Wegpunkt.
- Strg+Z macht eine Bearbeitung rückgängig; Strg+S speichert.
- Mausrad vergrößert, mittlere Maustaste verschiebt, Pfeiltasten bewegen die Ansicht.
- Das Kartenfeld enthält den Pfad zur vorbereiteten DCMAP-Datei. Enter lädt sie.

`--mission missions/flussufer.lua` öffnet eine bestimmte Mission;
`--map data/sector-01.dcm.gz` wählt die Arbeitskarte.
Die Kartenansicht zeichnet Gelände und die Grundrisse der vorbereiteten Gebäude,
Mauern und Brücken aus den Kartendaten. Kartenaufbereitung erfolgt im Mapbuilder.

## Skriptaufbau

```lua
mission("EINSATZ", "Drei Posten sichern.", "SEKTOR 01", "data/sector-01.dcm.gz")
start(map_spawn_x, map_spawn_z)
waypoint(map_spawn_x, map_spawn_z - 40)
goal(map_spawn_x, map_spawn_z - 80, 0, "A: E HALTEN - SICHERN")
goal(map_spawn_x + 80, map_spawn_z - 160, 1, "B: POSITION ERREICHEN")
goal(map_spawn_x, map_spawn_z - 240, 2, "C: WACHEN BESIEGEN / E SICHERN")
enemy(map_spawn_x + 10, map_spawn_z - 80, 3.14159265, 0, 0, 4)

-- LOGIC
function on_tick()
  for i=1,3 do
    if not done(i) then update_goal(i) end
  end
end
```

`enemy(x,z,yaw,weapon,kit,face)` verwendet Radiant für die Blickrichtung.
Waffen: 0 Sturmgewehr, 1 Präzisionsgewehr, 2 Maschinenpistole, 3 schweres
Präzisionsgewehr. Ausrüstung 0–3 und Gesicht 0–15 entsprechen der Spielauswahl.
Es gibt bis zu 15 Gegner, 32 Routenpunkte, drei Ziele und 32 Missionsdateien.

Zielaktionen für `update_goal(i)`:

| Wert | Bedingung |
| --- | --- |
| 0 | Innerhalb 12 m fünf Sekunden E halten |
| 1 | Ein lebender Spieler erreicht einen Umkreis von 32 m |
| 2 | Voriges Ziel erfüllt, keine lebenden Gegner innerhalb 65 m, dann sichern |
| 3 | Voriges Ziel erfüllt und ein Fährpassagier erreicht das andere Ufer |

Der Editor schreibt die Daten vor `-- LOGIC` und bewahrt den gesamten Text danach,
auch beim Speichern unter einem anderen Dateinamen. Eigene Variablen und Funktionen
stehen deshalb im Logikabschnitt. Die Deklarationen dürfen Lua-Schleifen und
Berechnungen verwenden; der Editor speichert ihre ausgewerteten Positionen.

## Missionslogik

`on_tick()` läuft auf dem Host beziehungsweise im Singleplayer. Globale Werte
`time` und `dt` enthalten Spielzeit und Simulationsschritt in Sekunden.
Lua 4.0 verwendet `nil` für falsch; die Zahl 0 ist wahr.

| Funktion | Wirkung |
| --- | --- |
| `done(i)` | Liefert 1 oder nil für den Zielzustand |
| `complete(i)` | Erfüllt Ziel i |
| `near(i, radius)` | Lebender Spieler im Zielumkreis: 1 oder nil |
| `alive(first,last)` | Zahl lebender Gegner in der inklusiven Nummernspanne |
| `secure(i)` | Verarbeitet E halten, Abstand und Fortschritt |
| `arrived()` | Fährpassagier am dritten Ziel: 1 oder nil |
| `update_goal(i)` | Verarbeitet die im Editor gewählte Zielaktion |

Ziel- und Gegnernummern beginnen bei 1. `ferry_lock(2)` bindet den Fährstart
an das zweite Ziel. `ferry_1` bis `ferry_4` enthalten die beiden Anlegepunkte
in der Reihenfolge x,z,x,z. `map_spawn_x` und `map_spawn_z` sind der Kartenstart.
Die mathematische Lua-Bibliothek ist verfügbar; ihre Winkelfunktionen verwenden Grad.

Skripte haben keinen Datei-, Betriebssystem- oder Netzwerkzugriff. Eingelesen
werden maximal 64 KiB Quelltext. Eine Lua-Instanz ist auf 8 MiB begrenzt;
Auswertung und Simulationsschritte haben ein Instruktionslimit. Kompilierte
Lua-Dateien werden nicht geladen. Netzwerkpartner benötigen dieselbe Karte
und dieselben Missionsdateien in derselben Listenreihenfolge.
