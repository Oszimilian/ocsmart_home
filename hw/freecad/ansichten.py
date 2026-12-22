"""Faerbt die Baugruppe ein und erzeugt die Bilder.

Aufruf (nach gehaeuse.py):  FreeCAD.AppImage ansichten.py
"""
import os

import FreeCAD as App
import FreeCADGui as Gui
from pivy import coin  # noqa: F401  (noetig fuer getCameraNode)

HERE = os.path.dirname(os.path.abspath(__file__))
FARBEN = {
    "Wanne": (0.35, 0.39, 0.45), "Deckel": (0.86, 0.88, 0.90),
    "Halter_links": (0.92, 0.52, 0.14), "Halter_rechts": (0.92, 0.52, 0.14),
    "WAGO_Klemmen": (0.62, 0.62, 0.62), "Stromstecker": (0.20, 0.60, 0.30),
    "Taster": (0.12, 0.12, 0.12), "LEDs": (0.35, 0.90, 0.35),
    "Abstandsbolzen": (0.80, 0.70, 0.30), "Platine_mit_Nucleo": (0.10, 0.42, 0.24),
    "Tisch": (0.76, 0.60, 0.42),
}

doc = App.openDocument(os.path.join(HERE, "ocsmart_gehaeuse.FCStd"))
for name, farbe in FARBEN.items():
    vo = doc.getObject(name).ViewObject
    vo.ShapeColor = farbe
    vo.LineWidth = 1
doc.getObject("Tisch").ViewObject.Transparency = 55
doc.getObject("Bedienpult").ViewObject.Visibility = True
Gui.updateGui()
v = Gui.ActiveDocument.ActiveView
v.setAxisCross(False)
v.setCameraType("Orthographic")


def bild(name, von, oben=(0, 0, 1), ohne=(), fokus=False, breite=1600, hoehe=1100):
    """von: Richtung, aus der geschaut wird (vorne ist -Y)."""
    for n in FARBEN:
        doc.getObject(n).ViewObject.Visibility = n not in ohne
    z = App.Vector(*von).normalize()
    x = App.Vector(*oben).cross(z).normalize()
    y = z.cross(x)
    # Kamera direkt setzen, denn die Befehle der Oberflaeche sind animiert
    punkte = []
    for n in FARBEN:
        if n not in ohne:
            o = doc.getObject(n)
            lage = o.getGlobalPlacement()
            bb = o.Shape.copy()
            bb.Placement = App.Placement()
            punkte += [lage.multVec(bb.BoundBox.getPoint(i)) for i in range(8)]
    if fokus:
        punkte = [p for p in punkte if p.y < 150]
    mitte = App.Vector()
    halb = []
    for achse in (x, y):
        w = [p.dot(achse) for p in punkte]
        mitte += achse * ((max(w) + min(w)) / 2)
        halb.append(max(w) - min(w))
    p = mitte + z * 1000
    kamera = v.getCameraNode()
    kamera.orientation.setValue(*App.Rotation(x, y, z, "ZXY").Q)
    kamera.position.setValue(p.x, p.y, p.z)
    kamera.focalDistance = 1000
    kamera.height = 1.06 * max(halb[1], halb[0] * hoehe / breite)
    Gui.updateGui()
    v.saveImage(os.path.join(HERE, name), breite, hoehe, "White")


# Das erste Bild bleibt nach dem Start leer, daher zweimal
for _ in range(2):
    bild("ansicht_1_unter_dem_tisch.png", (-0.55, -1, 0.45), fokus=True)
bild("ansicht_2_bedienseite.png", (0, -0.906, 0.423), ohne=("Tisch",))
bild("ansicht_3_von_hinten.png", (-0.6, 1, -0.35), ohne=("Tisch",))
bild("ansicht_4_seite_usb.png", (-1, 0, 0), fokus=True)
bild("ansicht_5_seite_ethernet.png", (1, -0.5, 0.15), ohne=("Tisch",))
bild("ansicht_6_ohne_deckel.png", (-0.4, -1, 0.6), ohne=("Tisch", "Deckel"))
for n in FARBEN:
    doc.getObject(n).ViewObject.Visibility = True
doc.save()
print("Bilder fertig", flush=True)
os._exit(0)
