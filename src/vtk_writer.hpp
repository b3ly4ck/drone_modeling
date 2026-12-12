// Запись файлов VTK (legacy ASCII) для ParaView
#pragma once
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

struct Field {
    std::string name;
    std::vector<double> values;
};

inline FILE* vtk_open(const std::string& path, const char* title) {
    FILE* f = std::fopen(path.c_str(), "w");
    if (!f) throw std::runtime_error("cannot write " + path);
    std::fprintf(f, "# vtk DataFile Version 3.0\n%s\nASCII\n", title);
    return f;
}

inline void vtk_fields(FILE* f, const std::vector<Field>& fields) {
    for (const Field& fd : fields) {
        std::fprintf(f, "SCALARS %s double 1\nLOOKUP_TABLE default\n", fd.name.c_str());
        for (double v : fd.values) std::fprintf(f, "%.6g\n", v);
    }
}

// Регулярная 2D сетка nx * ny с началом (x0, y0) и шагами (dx, dy)
inline void write_grid(const std::string& path, int nx, int ny, double x0, double y0,
                       double dx, double dy, const std::vector<Field>& fields) {
    FILE* f = vtk_open(path, "drone energy map");
    std::fprintf(f, "DATASET STRUCTURED_POINTS\nDIMENSIONS %d %d 1\n", nx, ny);
    std::fprintf(f, "ORIGIN %g %g 0\nSPACING %g %g 1\n", x0, y0, dx, dy);
    std::fprintf(f, "POINT_DATA %d\n", nx * ny);
    vtk_fields(f, fields);
    std::fclose(f);
}

struct P3 { double x, y, z; };

// Точки и ломаные: lines[i] - номера точек i-й линии
inline void write_polydata(const std::string& path, const std::vector<P3>& pts,
                           const std::vector<std::vector<int>>& lines,
                           const std::vector<Field>& fields) {
    FILE* f = vtk_open(path, "drone polydata");
    std::fprintf(f, "DATASET POLYDATA\nPOINTS %zu double\n", pts.size());
    for (const P3& p : pts) std::fprintf(f, "%g %g %g\n", p.x, p.y, p.z);
    if (lines.empty()) {
        std::fprintf(f, "VERTICES %zu %zu\n", pts.size(), 2 * pts.size());
        for (size_t i = 0; i < pts.size(); i++) std::fprintf(f, "1 %zu\n", i);
    } else {
        size_t n = 0;
        for (auto& l : lines) n += l.size() + 1;
        std::fprintf(f, "LINES %zu %zu\n", lines.size(), n);
        for (auto& l : lines) {
            std::fprintf(f, "%zu", l.size());
            for (int i : l) std::fprintf(f, " %d", i);
            std::fprintf(f, "\n");
        }
    }
    std::fprintf(f, "POINT_DATA %zu\n", pts.size());
    vtk_fields(f, fields);
    std::fclose(f);
}
