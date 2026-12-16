# Карты расхода энергии на км из output/maps -> картинки output/pictures
# Запуск: pvbatch paraview/render_maps.py output
import os
import sys
from paraview.simple import *

root = sys.argv[1] if len(sys.argv) > 1 else "output"
src = os.path.join(root, "maps")
dst = os.path.join(root, "pictures")
os.makedirs(dst, exist_ok=True)

maps = sorted(os.path.join(src, f) for f in os.listdir(src) if f.startswith("map_"))
opts = sorted(os.path.join(src, f) for f in os.listdir(src) if f.startswith("opt_"))
grid = LegacyVTKReader(registrationName="map", FileNames=maps)
opt = LegacyVTKReader(registrationName="opt", FileNames=opts)

view = GetActiveViewOrCreate("RenderView")
view.ViewSize = [1600, 900]
view.UseColorPaletteForBackground = 0
view.Background = [1, 1, 1]
view.OrientationAxesVisibility = 0

# карта: цвет - расход энергии на км
gd = Show(grid, view)
ColorBy(gd, ("POINTS", "cost"))
lut = GetColorTransferFunction("cost")
lut.ApplyPreset("Turbo", True)
lut.AutomaticRescaleRangeMode = "Never"
lut.RescaleTransferFunction(9.0, 30.0)
lut.NanColor = [0.8, 0.8, 0.8]
gd.SetScalarBarVisibility(view, True)
bar = GetScalarBar(lut, view)
bar.Title = "energy per km, Wh/km"
bar.ComponentTitle = ""
bar.TitleColor = bar.LabelColor = [0, 0, 0]
bar.TitleFontSize = bar.LabelFontSize = 18
bar.ScalarBarLength = 0.6
bar.WindowLocation = "Any Location"
bar.Position = [0.8, 0.2]
bar.AddRangeLabels = 0

# изолинии расхода
iso = Contour(registrationName="iso", Input=grid)
iso.ContourBy = ["POINTS", "cost"]
iso.Isosurfaces = [10, 11, 12, 14, 17, 20, 25]
lift = Transform(registrationName="lift", Input=iso)
lift.Transform.Translate = [0, 0, 0.01]
idisp = Show(lift, view)
ColorBy(idisp, None)
idisp.AmbientColor = idisp.DiffuseColor = [1, 1, 1]
idisp.LineWidth = 1.5

# линия оптимальной скорости
od = Show(opt, view)
ColorBy(od, None)
od.AmbientColor = od.DiffuseColor = [0.85, 0.0, 0.0]
od.LineWidth = 5
od.RenderLinesAsTubes = 1

ax = view.AxesGrid
ax.Visibility = 1
ax.AxesToLabel = 3   # подписи только снизу и слева
ax.XTitle = "airspeed V, m/s"
ax.YTitle = "wind, m/s (+ headwind)"
ax.XTitleColor = ax.YTitleColor = ax.XLabelColor = ax.YLabelColor = [0, 0, 0]
ax.GridColor = [0.3, 0.3, 0.3]
ax.XTitleFontSize = ax.YTitleFontSize = 20
ax.XLabelFontSize = ax.YLabelFontSize = 16

label = Text(registrationName="label")
ld = Show(label, view)
ld.WindowLocation = "Upper Left Corner"
ld.FontSize = 22
ld.Justification = "Left"
ld.Color = [0, 0, 0]

view.InteractionMode = "2D"
view.CameraPosition = [11, 0, 60]
view.CameraFocalPoint = [11, 0, 0]
view.CameraViewUp = [0, 1, 0]
view.CameraParallelScale = 10.2

times = grid.TimestepValues
for i, t in enumerate(times):
    view.ViewTime = t
    label.Text = ("payload %.1f kg\nred line: optimal speed\ngray: drone cannot fly against the wind"
                  % (0.1 * i))
    Render(view)
    SaveScreenshot(os.path.join(dst, "map_%02d.png" % i), view, ImageResolution=[1600, 900])
print("saved %d map pictures to %s" % (len(times), dst))
