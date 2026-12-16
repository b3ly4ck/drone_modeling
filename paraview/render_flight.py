# Анимация полета из output/flight -> кадры output/pictures/flight_XXXX.png
# Запуск: pvbatch paraview/render_flight.py output
import os
import sys
from paraview.simple import *

root = sys.argv[1] if len(sys.argv) > 1 else "output"
src = os.path.join(root, "flight")
dst = os.path.join(root, "pictures")
os.makedirs(dst, exist_ok=True)

drones = LegacyVTKReader(registrationName="drones",
                         FileNames=sorted(os.path.join(src, f) for f in os.listdir(src) if f.startswith("drones_")))
trails = LegacyVTKReader(registrationName="trails",
                         FileNames=sorted(os.path.join(src, f) for f in os.listdir(src) if f.startswith("trails_")))

view = GetActiveViewOrCreate("RenderView")
view.ViewSize = [1600, 900]
view.UseColorPaletteForBackground = 0
view.Background = [0.82, 0.9, 0.97]
view.OrientationAxesVisibility = 0

# земля
ground = Plane(registrationName="ground")
ground.Origin = [-0.3, -0.5, 0]
ground.Point1 = [8.5, -0.5, 0]
ground.Point2 = [-0.3, 3.7, 0]
gd = Show(ground, view)
gd.AmbientColor = gd.DiffuseColor = [0.47, 0.67, 0.35]

# следы: цвет - скорость дрона
tube = Tube(registrationName="tube", Input=trails)
tube.Radius = 0.025
td = Show(tube, view)
ColorBy(td, ("POINTS", "speed"))
slut = GetColorTransferFunction("speed")
slut.ApplyPreset("Jet", True)
slut.AutomaticRescaleRangeMode = "Never"
slut.RescaleTransferFunction(5.0, 20.0)
td.SetScalarBarVisibility(view, True)
sbar = GetScalarBar(slut, view)
sbar.Title = "speed, m/s"
sbar.ComponentTitle = ""
sbar.TitleColor = sbar.LabelColor = [0, 0, 0]
sbar.WindowLocation = "Any Location"
sbar.Position = [0.9, 0.08]
sbar.ScalarBarLength = 0.35

# дроны: шарики, цвет - заряд батареи
glyph = Glyph(registrationName="glyph", Input=drones, GlyphType="Sphere")
glyph.ScaleArray = ["POINTS", "No scale array"]
glyph.ScaleFactor = 0.22
glyph.GlyphMode = "All Points"
dd = Show(glyph, view)
ColorBy(dd, ("POINTS", "battery"))
blut = GetColorTransferFunction("battery")
blut.AutomaticRescaleRangeMode = "Never"
blut.RGBPoints = [20, 0.9, 0.1, 0.1, 55, 1.0, 0.8, 0.0, 100, 0.1, 0.7, 0.2]
dd.SetScalarBarVisibility(view, True)
bbar = GetScalarBar(blut, view)
bbar.Title = "battery, %"
bbar.ComponentTitle = ""
bbar.TitleColor = bbar.LabelColor = [0, 0, 0]
bbar.WindowLocation = "Any Location"
bbar.Position = [0.9, 0.55]
bbar.ScalarBarLength = 0.35

for b in (sbar, bbar):
    b.AddRangeLabels = 0

ax = view.AxesGrid
ax.Visibility = 1
ax.XTitle = "distance, km"
ax.YTitle = ""
ax.ZTitle = ""
ax.ShowEdges = 0
ax.XTitleColor = ax.XLabelColor = [0, 0, 0]
ax.YLabelColor = ax.ZLabelColor = [0.82, 0.9, 0.97]   # подписи y и z не нужны
ax.XTitleFontSize = 20
ax.XLabelFontSize = 16

label = Text(registrationName="label")
ld = Show(label, view)
ld.WindowLocation = "Upper Left Corner"
ld.FontSize = 24
ld.Color = [0, 0, 0]

# камера: направление взгляда задаем сами, расстояние подбирает ResetCamera
Render(view)
view.CameraPosition = [4.1, -5.0, 4.0]
view.CameraFocalPoint = [4.1, 1.6, 0.0]
view.CameraViewUp = [0, 0, 1]
view.ResetCamera(False)
GetActiveCamera().Dolly(1.25)

times = drones.TimestepValues
for i, t in enumerate(times):
    view.ViewTime = t
    sec = int(i * 5)
    label.Text = "flight time %d:%02d   five drones, same battery, different speeds" % (sec // 60, sec % 60)
    Render(view)
    SaveScreenshot(os.path.join(dst, "flight_%04d.png" % i), view, ImageResolution=[1600, 900])
print("saved %d flight frames to %s" % (len(times), dst))
