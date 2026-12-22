"""Baut das Gehaeuse fuer die OCSMART-Platine.

Aufruf:  FreeCAD.AppImage freecadcmd gehaeuse.py
Masse unten aendern und neu ausfuehren, dann entstehen alle Dateien neu.

Koordinaten wie im KiCad-STEP: X nach rechts, Y nach oben (Y = -Y in KiCad),
Z zeigt vorne aus der Platine heraus. Platine: Z = 0 (hinten) bis 1.5 (vorne).
"""
import math
import os
import sys

import FreeCAD as App
import Import
import MeshPart
import Part
from FreeCAD import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))

# ----------------------------------------------------------------- Masse (mm)
WINKEL = 25.0           # Neigung der Bedienflaeche gegen die Senkrechte
WAND = 2.5
RUECKWAND = 3.0
DECKEL = 2.5
ABSTAND_DECKEL = 5.0    # Platine bis Deckel = Laenge der Abstandsbolzen
TIEFE_HINTEN = 24.0     # Platine bis Rueckwand innen
TASTER_FENSTER = 11.0   # Tasterkoerper 10 x 10
LED_SCHLITZ = 4.4        # Hoehe hinten, nach vorne weiter
KABEL_VORNE = -8.0      # so weit nach vorne reichen die Kabelfenster oben
TISCH_FLANSCH = 60.0    # Tiefe der Halter unter der Tischplatte
HALTER_BREITE = 24.0

# ------------------------------------------------- Lage der Teile (aus KiCad)
PCB_X0, PCB_X1, PCB_Y0, PCB_Y1 = 67.15, 210.55, -164.50, -28.36
PCB_VORNE = 1.5
LOECHER = [(70.65, -31.86), (207.05, -31.86), (207.05, -158.10), (70.65, -158.10)]
TASTER = [(92.15, -100.35), (92.15, -88.35),
          (104.85, -94.35), (116.65, -105.75), (128.05, -94.35), (116.65, -82.95),
          (159.25, -96.35), (170.65, -107.75), (182.05, -96.35), (170.65, -84.95)]
LEDS = [(108.65 + 5 * i, -151.85) for i in range(18)]
ELKOS = (97.5, 134.4, -142.9, -126.3, 14.6)     # C2 und C12: x0 x1 y0 y1 Hoehe
WAGO = [(74.3, 104.0), (106.0, 135.7), (137.7, 167.4), (171.8, 194.5)]

# ----------------------------------------------------------------- abgeleitet
IX0, IX1 = PCB_X0 - 1.0, 215.9          # rechts steht die Ethernet-Buchse ueber
IY0, IY1 = PCB_Y0 - 1.0, PCB_Y1 + 1.0
OX0, OX1, OY0, OY1 = IX0 - WAND, IX1 + WAND, IY0 - WAND, IY1 + WAND
RAND = PCB_VORNE + ABSTAND_DECKEL       # Oberkante Wanne = Unterseite Deckel
VORNE = RAND + DECKEL
INNEN = -TIEFE_HINTEN
HINTEN = INNEN - RUECKWAND
S, C = math.sin(math.radians(WINKEL)), math.cos(math.radians(WINKEL))
TISCH = OY1 * C + VORNE * S + 1.0       # Hoehe der Tischunterseite


def box(x0, x1, y0, y1, z0, z1):
    return Part.makeBox(x1 - x0, y1 - y0, z1 - z0, V(x0, y0, z0))


def rbox(x0, x1, y0, y1, z0, z1, r):
    b = box(x0, x1, y0, y1, z0, z1)
    return b.makeFillet(r, [e for e in b.Edges if abs(e.tangentAt(e.FirstParameter).z) > 0.99])


def cyl(x, y, z0, z1, d):
    return Part.makeCylinder(d / 2, z1 - z0, V(x, y, z0))


def cone(x, y, z0, z1, d0, d1):
    return Part.makeCone(d0 / 2, d1 / 2, z1 - z0, V(x, y, z0))


def taper(x0, x1, y0, y1, z0, z1, grow):
    """Rechteck, das von z0 nach z1 auf jeder Seite um grow waechst."""
    def wire(g, z):
        return Part.makePolygon([V(x0 - g, y0 - g, z), V(x1 + g, y0 - g, z), V(x1 + g, y1 + g, z),
                                 V(x0 - g, y1 + g, z), V(x0 - g, y0 - g, z)])
    return Part.makeLoft([wire(0, z0), wire(grow, z1)], True, True)


def wanne():
    body = rbox(OX0, OX1, OY0, OY1, HINTEN, RAND, 4)
    body = body.cut(rbox(IX0, IX1, IY0, IY1, INNEN, RAND + 1, 1.5))

    add, cut = [], []
    for x, y in LOECHER:                            # Saeulen tragen die Platine
        add.append(cyl(x, y, INNEN - 0.5, 0, 6.6))
        add.append(cone(x, y, INNEN - 0.5, INNEN + 3, 10, 6.6))
        cut.append(cyl(x, y, -7, 1, 4.0))           # Einschmelzmutter M3
    for x, y in HALTER_SCHRAUBEN:
        add.append(cyl(x, y, INNEN - 0.5, INNEN + 4, 10))
        cut.append(cyl(x, y, HINTEN - 1, INNEN + 3, 5.6))    # Einschmelzmutter M4

    # Von der Seite: USB (ST-Link) links, Ethernet rechts
    cut.append(box(OX0 - 1, IX0 + 1, -88.6, -72.5, -15.6, -3.6))
    cut.append(box(IX1 - 1, OX1 + 1, -94.5, -75.5, -13.5, 4.0))

    # Von hinten: Stromversorgung X1 (24 V) und X11 (5 V)
    cut.append(rbox(76.5, 108, -156, -130, HINTEN - 1, INNEN + 1, 3))
    # Kabel der Ausgaenge: sie gehen unter 45 Grad nach oben hinten aus den
    # WAGO-Klemmen, daher laufen die Fenster ueber die obere hintere Kante
    for x0, x1 in WAGO:
        cut.append(box(x0, x1 - 1.4, -47, OY1 + 1, HINTEN - 1, INNEN + 1))
        cut.append(box(x0, x1 - 1.4, IY1 - 1, OY1 + 1, HINTEN - 1, KABEL_VORNE))
    # Schlitze fuer Kabelbinder
    for x in (112, 118):
        cut.append(box(x, x + 2, -148, -143, HINTEN - 1, INNEN + 1))
    for x in (88, 120, 152, 182):
        for dx in (0, 6):
            cut.append(box(x + dx, x + dx + 2, -56, -51, HINTEN - 1, INNEN + 1))

    # Lueftung: Spannungsregler, Motorbruecke, Unterseite
    for i in range(12):
        cut.append(box(128 + 5 * i, 130 + 5 * i, -160, -136, HINTEN - 1, INNEN + 1))
    for i in range(20):
        cut.append(box(92 + 5 * i, 94 + 5 * i, OY0 - 1, IY0 + 1, -20, -6))

    for s in add:
        body = body.fuse(s)
    return body.cut(cut).removeSplitter()


def deckel():
    x0, x1, y0, y1, h = ELKOS
    body = rbox(OX0, OX1, OY0, OY1, RAND, VORNE, 4)
    body = body.makeChamfer(0.8, [e for e in body.Edges if abs(e.CenterOfMass.z - VORNE) < 1e-6])

    # Haube ueber den zwei hohen Elkos
    g, t = 0.5, 1.2
    body = body.fuse(rbox(x0 - g - t, x1 + g + t, y0 - g - t, y1 + g + t, RAND, h + 0.5 + t, 4))
    body = body.cut(rbox(x0 - g, x1 + g, y0 - g, y1 + g, RAND - 1, h + 0.5, 2))

    cut = []
    w = TASTER_FENSTER / 2
    fenster = [(x - w, x + w, y - w, y + w) for x, y in TASTER]
    # Zwischen den Tastern waeren die Stege unter 1 mm breit, daher je Kreuz und
    # fuer die beiden Einzeltaster eine gemeinsame Oeffnung
    for g in (TASTER[2:6], TASTER[6:10]):
        mx, my = sum(p[0] for p in g) / 4, sum(p[1] for p in g) / 4
        fenster.append((mx - w - 1, mx + w + 1, my - w - 1, my + w + 1))
    fenster.append((TASTER[0][0] - w, TASTER[0][0] + w, TASTER[0][1], TASTER[1][1]))
    for f in fenster:
        cut.append(box(*f, RAND - 1, VORNE + 1))
        cut.append(taper(*f, VORNE - 0.4, VORNE + 0.01, 0.41))
    # Ein Schlitz statt Einzelloechern: so sieht man die LEDs auch schraeg von oben
    l0, l1, ly, h2 = LEDS[0][0] - 2.2, LEDS[-1][0] + 2.2, LEDS[0][1], LED_SCHLITZ / 2
    cut.append(box(l0, l1, ly - h2, ly + h2, RAND - 1, VORNE + 1))
    cut.append(taper(l0, l1, ly - h2, ly + h2, RAND, VORNE + 0.01, 2.0))
    for x, y in LOECHER:
        cut.append(cyl(x, y, RAND - 1, VORNE + 1, 3.4))
    for s in cut:
        body = body.cut(s)
    return body.removeSplitter()


def halter(links):
    """Winkel zwischen Rueckwand und Tischplatte."""
    x0 = OX0 if links else OX1 - HALTER_BREITE
    x1 = x0 + HALTER_BREITE
    steg = x0 if links else x1 - 5

    oben = (TISCH - HINTEN * S) / C                 # Rueckwand trifft den Tisch
    back = V(0, S, -C)                              # am Tisch entlang nach hinten
    down = V(0, -C, -S)
    a = V(0, oben, HINTEN)
    b = a + back * TISCH_FLANSCH
    u = V(0, -104, HINTEN)

    def prism(points, x, width):
        p = [V(x, q.y, q.z) for q in points]
        return Part.Face(Part.makePolygon(p + [p[0]])).extrude(V(width, 0, 0))

    t = 5.0
    body = prism([a, b, b + down * t, u + V(0, 0, -t), u], steg, 5)
    body = body.fuse(prism([V(0, -50, HINTEN), V(0, -50, HINTEN - t), u + V(0, 0, -t), u], x0, HALTER_BREITE))
    body = body.fuse(prism([a, b, b + down * t, a + down * t], x0, HALTER_BREITE))
    body = body.cut(box(x0 - 1, x1 + 1, -200, 50, HINTEN, 100))

    cut = []
    for x, y in HALTER_SCHRAUBEN:
        if x0 < x < x1:
            cut.append(cyl(x, y, HINTEN - 20, HINTEN + 1, 4.5))
    mitte = (steg + 5 + x1) / 2 if links else (x0 + steg) / 2
    for d in (22, 48):                              # Holzschrauben 4 mm in den Tisch
        p = a + back * d + V(mitte, 0, 0)
        cut.append(Part.makeCylinder(2.25, 20, p - down * 5, down))
        cut.append(Part.makeCone(2.25, 4.5, 2.3, p + down * (t - 2.3), down))
        cut.append(Part.makeCylinder(4.5, 10, p + down * t, down))
    for s in cut:
        body = body.cut(s)
    return body.removeSplitter()


HALTER_SCHRAUBEN = [(x, y) for x in (OX0 + 11.5, OX1 - 11.5) for y in (-64, -94)]


def platzhalter():
    """Teile ohne 3D-Modell in KiCad, Hoehen aus Datenblatt oder geschaetzt."""
    parts = {}
    parts["WAGO_Klemmen"] = Part.makeCompound([box(a, b, -43.9, -31.5, -13.1, 0) for a, b in WAGO])
    parts["Stromstecker"] = Part.makeCompound([box(67.6, 89.4, -142, -132, -15, 0),
                                               box(67.75, 89.55, -154, -144, -15, 0)])
    parts["Taster"] = Part.makeCompound([
        box(x - 5, x + 5, y - 5, y + 5, PCB_VORNE, PCB_VORNE + 4).fuse(
            cyl(x, y, PCB_VORNE + 4, PCB_VORNE + 5, 6.6)) for x, y in TASTER])
    parts["LEDs"] = Part.makeCompound([box(x - 1.5, x + 1.5, y - 1.7, y + 1.7, PCB_VORNE, PCB_VORNE + 2)
                                       for x, y in LEDS])
    parts["Abstandsbolzen"] = Part.makeCompound([cyl(x, y, PCB_VORNE, RAND, 6.35).cut(
        cyl(x, y, PCB_VORNE, RAND, 2.5)) for x, y in LOECHER])
    return parts


FARBEN = {"Wanne": (0.22, 0.25, 0.29), "Deckel": (0.85, 0.87, 0.89), "Halter_links": (0.90, 0.50, 0.13),
          "Halter_rechts": (0.90, 0.50, 0.13), "WAGO_Klemmen": (0.6, 0.6, 0.6), "Stromstecker": (0.2, 0.6, 0.3),
          "Taster": (0.1, 0.1, 0.1), "LEDs": (0.4, 0.9, 0.4), "Abstandsbolzen": (0.8, 0.7, 0.3),
          "Tisch": (0.76, 0.6, 0.42)}


def main():
    teile = {"Wanne": wanne(), "Deckel": deckel(), "Halter_links": halter(True), "Halter_rechts": halter(False)}
    for name, s in teile.items():
        b = s.BoundBox
        print("%-14s gueltig=%s Koerper=%d  %.1f x %.1f x %.1f mm  %.0f cm3" % (
            name, s.isValid(), len(s.Solids), b.XLength, b.YLength, b.ZLength, s.Volume / 1000), flush=True)

    doc = App.newDocument("ocsmart_gehaeuse")
    asm = doc.addObject("App::Part", "Bedienpult")
    # Aufrichten: die Tischplatte liegt danach waagrecht, vorne ist -Y
    asm.Placement = App.Placement(V(0, 0, -TISCH), App.Rotation(V(1, 0, 0), 90 - WINKEL))

    def add(name, shape):
        o = doc.addObject("Part::Feature", name)
        o.Shape = shape
        asm.addObject(o)
        if o.ViewObject:
            o.ViewObject.ShapeColor = FARBEN.get(name, (0.1, 0.4, 0.2))
        return o

    for name, s in teile.items():
        add(name, s)
    for name, s in platzhalter().items():
        add(name, s)

    pcb = App.newDocument("pcb")
    Import.insert(os.path.join(HERE, "ocsmart_platine.step"), "pcb")
    shapes = []
    for o in pcb.Objects:
        if o.TypeId == "Part::Feature" and o.Shape.Faces and o.Shape.BoundBox.DiagonalLength < 1e4:
            s = o.Shape.copy()
            s.Placement = o.getGlobalPlacement()
            shapes.append(s)
    App.closeDocument("pcb")
    App.setActiveDocument(doc.Name)
    add("Platine_mit_Nucleo", Part.makeCompound(shapes))

    tisch = doc.addObject("Part::Feature", "Tisch")
    kante = VORNE * -C + OY1 * S                    # Tischkante ueber der Deckelkante
    tisch.Shape = Part.makeBox(OX1 - OX0 + 160, 300, 25, V(OX0 - 80, kante, 0))
    if tisch.ViewObject:
        tisch.ViewObject.ShapeColor = FARBEN["Tisch"]
    doc.recompute()
    ziel = os.path.join(HERE, "ocsmart_gehaeuse.FCStd")
    if os.path.exists(ziel):
        os.remove(ziel)                             # sonst legt FreeCAD eine .FCBak an
    doc.saveAs(ziel)

    # Druckdateien, schon in Drucklage
    lage = {"Wanne": App.Rotation(), "Deckel": App.Rotation(),
            "Halter_links": App.Rotation(V(0, 1, 0), -90), "Halter_rechts": App.Rotation(V(0, 1, 0), 90)}
    for name, s in teile.items():
        p = s.copy()
        p.Placement = App.Placement(V(), lage[name])
        b = p.BoundBox
        p.translate(V(-b.XMin, -b.YMin, -b.ZMin))
        p.exportStep(os.path.join(HERE, "druck", name.lower() + ".step"))
        MeshPart.meshFromShape(Shape=p, LinearDeflection=0.05, AngularDeflection=0.3).write(
            os.path.join(HERE, "druck", name.lower() + ".stl"))
    print("fertig", flush=True)
    return teile, shapes


if __name__ in ("__main__", "gehaeuse"):
    main()
    sys.stdout.flush()
    os._exit(0)
