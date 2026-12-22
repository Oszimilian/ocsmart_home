# Gehäuse für das OCSMART-Bedienpult

Das Pult hängt mit zwei Haltern unter der Tischplatte, die Bedienfläche ist um 25° nach oben geneigt.

| Datei | Inhalt |
|---|---|
| `ocsmart_gehaeuse.FCStd` | Baugruppe mit Gehäuse, Platine, Nucleo und Tisch |
| `druck/*.stl`, `druck/*.step` | Wanne, Deckel, zwei Halter, schon in Drucklage |
| `gehaeuse.py` | erzeugt alles neu, die Maße stehen oben in der Datei |
| `ansichten.py` | färbt die Baugruppe ein und erzeugt die Bilder |
| `ocsmart_platine.step` | 3D-Export der Platine aus KiCad |

Neu erzeugen:

    FreeCAD.AppImage freecadcmd gehaeuse.py
    FreeCAD.AppImage ansichten.py

Änderungen direkt in der FCStd gehen dabei verloren.

## Schrauben

- 4 Einschmelzmuttern M3 (Bohrung 4,0 mm) in die Säulen der Wanne
- 4 Abstandsbolzen M3, 5 mm lang, innen/außen: halten die Platine und tragen den Deckel
- 4 Schrauben M3x6 für den Deckel
- 4 Einschmelzmuttern M4 (Bohrung 5,6 mm) von hinten in die Wanne
- 4 Schrauben M4x10 für die Halter
- 4 Senkkopf-Holzschrauben 4 mm, Länge passend zur Tischplatte

## Vor dem Druck nachmessen

Für diese Teile gibt es in KiCad kein 3D-Modell, die Maße sind angenommen:

- Taster: Höhe 5 mm über der Platine (Öffnungen sind offen, höhere Taster stehen einfach weiter heraus)
- Stromstecker X1/X11: 15 mm hoch, hinten sind 24 mm Platz
- WAGO 250: 13,1 mm hoch, Kabel gehen unter 45° nach oben hinten ab (Fenster laufen deshalb über die Kante)
- Abstand Platine zu Nucleo: 11,1 mm laut 3D-Modell. Davon hängt die Höhe der USB- und der Ethernet-Öffnung ab.
