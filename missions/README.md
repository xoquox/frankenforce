# Missionen

Jede Mission ist ein Lua-4.0-Skript. `missions/index.txt` legt die Reihenfolge
in der Missionsauswahl fest. Koordinaten sind Meter im lokalen Koordinatensystem
der vorbereiteten Karte. Missionen enthalten bis zu 16 Ziele, 15 Gegner,
48 Missionsobjekte und 32 Routenpunkte. Eine Mission ohne Ziele ist ein freier Einsatz.

## Editor

`./frankenforce-editor` öffnet die Kartenansicht. **Neue Mission** bietet
Flaggensicherung, Geiselbefreiung, Turmeroberung, Gegnereliminierung und
Konvoiabfang als Auftragsvorlagen. **Laden** zeigt vorhandene Missionsdateien.

- Werkzeug wählen, dann mit der linken Maustaste auf die Karte setzen.
- Rechtsklick wählt ein Element; das Auswahlwerkzeug verschiebt es.
- Bei **Ziel** wechseln die Pfeile zwischen den Zielen. **Zielanzahl** erhöht
  oder verringert die Anzahl. Jedes Ziel hat eine eigene Aktion.
- **Objekt** wählt einen Typ aus der Palette. Objekte gehören zur Mission;
  beim Verlassen oder Neustart wird der Missionsaufbau zurückgesetzt.
- Ein Klick auf **Eigenschaften** oder P öffnet die Eigenschaften der Auswahl.
  Links verringert einen Wert, rechts erhöht ihn.
- Gegner bieten Blickrichtung, Waffe, Ausrüstung, Gesicht und Höhe über Gelände.
  Die oberen Turmplattformen liegen bei 3, 6 und 9 Metern.
- Ziele bieten Aktion, Text, Radius und Zielobjekt. Zielobjekt 0 verwendet
  alle passenden Objekte; eine Objektzahl verknüpft ein bestimmtes Objekt.
- Für eine Fahrtroute ein Fahrzeug auswählen, **Tempo / Fahrroute** öffnen,
  Tempo einstellen und **Fahrroute auf Karte setzen** wählen. Kartenklicks
  hängen bis zu 16 Fahrpunkte an. Tempo 0 bedeutet geparkt.
- Entf entfernt die Auswahl. Strg+Z macht eine Bearbeitung rückgängig.
- Strg+S speichert. Das Dateifeld bestimmt den Namen, etwa `missions/einsatz.lua`.
  Feld anklicken, Strg+A und neuen Text eingeben.
- **In Missionsliste aufnehmen** trägt die gespeicherte Datei in die Spielauswahl ein.
- Mausrad vergrößert, mittlere Maustaste und Pfeiltasten verschieben die Ansicht.
- Das Kartenfeld enthält den Pfad zur vorbereiteten DCMAP-Datei. Enter lädt sie.

`--mission missions/flussufer.lua` öffnet eine bestimmte Mission;
`--map data/sector-01.dcm.gz` wählt die Arbeitskarte.
Die Ansicht zeigt Gelände, vorbereitete Gebäude und Missionsobjekte.
Kartenaufbereitung erfolgt im eigenständigen Mapbuilder.

## Zielarten

| Wert | Auftrag und Bedingung |
| --- | --- |
| 0 | Flagge sichern: im Zielradius fünf Sekunden E halten |
| 1 | Position erreichen: lebender Spieler im Zielradius |
| 2 | Posten erobern: voriges Ziel erfüllt, keine lebenden Gegner innerhalb 65 m, dann sichern |
| 3 | Fährankunft: voriges Ziel erfüllt und Fährpassagier erreicht das andere Ufer |
| 4 | Geiseln befreien: mit E aus nächster Nähe lösen und lebend zum Sammelpunkt eskortieren |
| 5 | Wachturm erobern: Wachen im Umkreis ausschalten und oberste Plattform mit E sichern |
| 6 | Alle Gegner eliminieren: sämtliche platzierten Gegner ausschalten |
| 7 | Fahrzeuge zerstören: alle Militärfahrzeuge oder das verknüpfte Fahrzeug ausschalten |

Nur Flaggenziele setzen sichtbare Flaggen. Die anderen Zielarten verwenden
Objekte und ihre jeweiligen Bedingungen. Getötete Geiseln und entkommene
Konvoifahrzeuge lassen den Auftrag scheitern. Nach Erfolg oder Fehlschlag
bietet das Spiel Neustart, Weiterspielen und Hauptmenü. Im LAN führt der Host
den gemeinsamen Neustart aus.

Der Standardradius beträgt 12 m; bei Erreichen-Zielen 32 m. Radius 0 wählt
den Standard. Zum Sichern sind fünf Sekunden Fortschritt nötig; ohne Interaktion nimmt
der Fortschritt langsam ab.

## Objektpalette

| Wert | Objekt |
| --- | --- |
| 0 | Wachturm mit drei begehbaren oberen Ebenen und Treppen |
| 1 | Militär-LKW mit Fahrerhaus und Plane |
| 2 | Pickup mit Ladefläche |
| 3 | Munitionskiste mit drei Vorräten für Primärmunition |
| 4 | Betonsperre |
| 5 | Sandsackmauer |
| 6 | Stacheldrahtzaun; blockiert und verletzt bei Berührung |
| 7 | Geisel; E befreit sie, danach folgt sie dem Spieler |
| 8 | Transportkisten |
| 9 | Panzersperre |

Fahrzeuge folgen ihren Fahrpunkten und halten vor Spielern und Hindernissen.
Schüsse und Splittergranaten beschädigen Fahrzeuge. Zerstörte Fahrzeuge bleiben
als ausgebrannte Deckung stehen. Munitionskisten werden mit E benutzt.
Geiseln folgen auf begehbarem Gelände; im Rettungsradius bleiben sie am Sammelpunkt.

## Skriptaufbau

```lua
mission("EINSATZ", "Zwei Geiseln retten.", "SEKTOR 01", "data/sector-01.dcm.gz")
start(map_spawn_x, map_spawn_z)
goal(map_spawn_x, map_spawn_z, 4, "A: GEISELN RETTEN", 0, 12)
object(7, map_spawn_x + 60, map_spawn_z - 40, 0, 0)
object(7, map_spawn_x + 70, map_spawn_z - 40, 0, 0)
object(3, map_spawn_x + 4, map_spawn_z + 4, 0, 0)
enemy(map_spawn_x + 80, map_spawn_z - 50, 3.14159265, 0, 0, 4, 0)

-- LOGIC
function on_tick()
  for i=1,goal_count do
    if not done(i) then update_goal(i) end
  end
end
```

`goal(x,z,kind,text,target,radius)` fügt ein Ziel hinzu. Target und Radius sind optional.
`object(kind,x,z,yaw,speed)` fügt ein Missionsobjekt hinzu.
`object_route(object,x,z)` hängt einen Fahrpunkt an ein Fahrzeug an.
`enemy(x,z,yaw,weapon,kit,face,height)` fügt einen Gegner hinzu; Höhe ist optional.
Blickrichtungen verwenden Radiant. Waffen 0–3, Ausrüstung 0–3 und Gesicht 0–15
entsprechen der Spielauswahl. Objekt- und Zielnummern beginnen bei 1.

Der Editor schreibt die Daten vor `-- LOGIC` und bewahrt den gesamten Text danach,
auch beim Speichern unter einem anderen Dateinamen. Eigene Variablen und Funktionen
stehen im Logikabschnitt. Die Deklarationen dürfen Lua-Schleifen und Berechnungen
verwenden; der Editor speichert ihre ausgewerteten Positionen.

## Missionslogik

`on_tick()` läuft auf dem Host beziehungsweise im Singleplayer. Globale Werte
`time`, `dt` und `goal_count` enthalten Spielzeit, Simulationsschritt in Sekunden
und Zielanzahl. Lua 4.0 verwendet `nil` für falsch; die Zahl 0 ist wahr.

| Funktion | Wirkung |
| --- | --- |
| `done(i)` | Zielzustand als 1 oder nil |
| `complete(i)` | Ziel i erfüllen |
| `near(i, radius)` | Lebender Spieler im Zielumkreis: 1 oder nil |
| `alive(first,last)` | Zahl lebender Gegner in der inklusiven Nummernspanne |
| `secure(i)` | Interaktion und Sicherungsfortschritt verarbeiten |
| `arrived()` | Fährpassagier am dritten Ziel: 1 oder nil |
| `update_goal(i)` | Die gewählte Zielart verarbeiten |
| `object_hp(i)` | Lebenspunkte eines Missionsobjekts |
| `object_state(i)` | Objektzustand; Geisel: 0 gebunden, 1 folgt, 2 gerettet; Fahrzeug: Bit 4 entkommen |
| `fail(reason)` | Auftrag scheitern lassen: 1 Geisel, 2 Konvoi, 3 Auftrag |

`ferry_lock(2)` bindet den Fährstart an das zweite Ziel. `ferry_1` bis `ferry_4`
enthalten die beiden Anlegepunkte in der Reihenfolge x,z,x,z. `map_spawn_x` und
`map_spawn_z` sind der Kartenstart. Die mathematische Lua-Bibliothek ist verfügbar;
ihre Winkelfunktionen verwenden Grad.

Skripte haben keinen Datei-, Betriebssystem- oder Netzwerkzugriff. Eingelesen
werden maximal 64 KiB Quelltext. Eine Lua-Instanz ist auf 8 MiB begrenzt;
Auswertung und Simulationsschritte haben ein Instruktionslimit. Kompilierte
Lua-Dateien werden nicht geladen. Netzwerkpartner benötigen dieselbe Karte
und dieselben Missionsdateien in derselben Listenreihenfolge.
