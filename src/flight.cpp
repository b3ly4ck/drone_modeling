// Полет пяти дронов с разной скоростью до резерва батареи 20 %,
// потом посадка. Батарея - запас энергии: E -= P * dt.
// Каждые 5 с полета пишем кадр VTK: положения дронов и их следы.
// Запуск: flight [папка_вывода] [груз, кг] [ветер, м/с]
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "drone_model.hpp"
#include "vtk_writer.hpp"

const double E0 = 100;       // Вт*ч
const double Emin = 20;      // резерв
const double DT = 1;         // шаг, с
const double FRAME = 5;      // кадр каждые 5 с
const double ALT = 100;      // высота полета, м
const double LAND = 20;      // время посадки, с
const double LANE = 0.8;     // расстояние между дронами на картинке, км
const double ZSCALE = 10;    // высота на картинке увеличена в 10 раз

struct Drone {
    double V, P;
    double E = E0, x = 0, z = ALT;
    double t_empty = -1;     // когда дошли до резерва
    std::vector<P3> path;
};

int main(int argc, char** argv) {
    std::string out = argc > 1 ? argv[1] : "output";
    double payload = argc > 2 ? atof(argv[2]) : 0;
    double wind = argc > 3 ? atof(argv[3]) : 0;
    double mass = drone::m0 + payload;

    double Vmp = drone::golden([&](double V) { return drone::power(V, mass).P; }, 0.5, 30);
    double Vmr = drone::optimal_speed(mass, wind);
    std::vector<double> speeds = {std::max(5.0, wind + 2), Vmp, Vmr, 17, 20};

    std::vector<Drone> d;
    for (double V : speeds) {
        Drone a;
        a.V = V;
        a.P = drone::power(V, mass).P;
        d.push_back(a);
    }

    int frame = 0;
    for (double t = 0;; t += DT) {
        // кадр
        if (std::fmod(t, FRAME) < 1e-9) {
            std::vector<P3> pts, tpts;
            std::vector<std::vector<int>> lines;
            Field bat{"battery", {}}, spd{"speed", {}}, tspd{"speed", {}};
            for (size_t i = 0; i < d.size(); i++) {
                P3 p{d[i].x / 1000, i * LANE, d[i].z / 1000 * ZSCALE};
                d[i].path.push_back(p);
                pts.push_back(p);
                bat.values.push_back(100 * d[i].E / E0);
                spd.values.push_back(d[i].V);
                std::vector<int> l;
                for (const P3& q : d[i].path) {
                    l.push_back(tpts.size());
                    tpts.push_back(q);
                    tspd.values.push_back(d[i].V);
                }
                lines.push_back(l);
            }
            char name[64];
            snprintf(name, sizeof name, "/drones_%04d.vtk", frame);
            write_polydata(out + name, pts, {}, {bat, spd});
            snprintf(name, sizeof name, "/trails_%04d.vtk", frame);
            write_polydata(out + name, tpts, lines, {tspd});
            frame++;
        }

        bool all_down = true;
        for (Drone& a : d) {
            if (a.t_empty < 0) {
                double dE = a.P * DT / 3600;
                if (a.E - dE <= Emin) {          // резерв внутри шага
                    double h = (a.E - Emin) * 3600 / a.P;
                    a.x += (a.V - wind) * h;
                    a.E = Emin;
                    a.t_empty = t + h;
                } else {
                    a.E -= dE;
                    a.x += (a.V - wind) * DT;
                }
            } else {
                a.z = std::max(0.0, a.z - ALT / LAND * DT);   // посадка
            }
            if (a.z > 0) all_down = false;
        }
        if (all_down && std::fmod(t, FRAME) < 1e-9) break;
    }

    printf("payload %.1f kg, wind %.1f m/s\n", payload, wind);
    printf("%8s %8s %10s %10s\n", "V, m/s", "P, W", "time", "range, km");
    for (const Drone& a : d)
        printf("%8.2f %8.1f %7d:%02d %10.2f\n", a.V, a.P, int(a.t_empty) / 60, int(a.t_empty) % 60, a.x / 1000);
    printf("written %d frames to %s\n", frame, out.c_str());
    return 0;
}
