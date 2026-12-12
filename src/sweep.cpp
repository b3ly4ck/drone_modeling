// Карты расхода энергии на км: скорость x ветер, для груза 0 ... 1 кг.
// Расчет раскидан по потокам (std::thread). Для проверки считаем
// в 1, 2, 4, ... потоках, сравниваем время и результаты.
// Результат - файлы VTK для ParaView.
// Запуск: sweep [папка_вывода]
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>
#include "drone_model.hpp"
#include "vtk_writer.hpp"

// сетка: V от 2 до 20 м/с, ветер от -8 до 8 м/с, груз от 0 до 1 кг
const int NV = 361, NW = 321, NM = 11;
const double V0 = 2, DV = 0.05;
const double W0 = -8, DW = 0.05;
const double DM = 0.1;

struct Maps {
    std::vector<double> cost, power;   // NM * NW * NV
    std::vector<double> vopt;          // NM * NW
};

// одна строка сетки: груз im, ветер iw, все скорости
void compute_row(Maps& r, int im, int iw) {
    double mass = drone::m0 + im * DM;
    double wind = W0 + iw * DW;
    for (int iv = 0; iv < NV; iv++) {
        double V = V0 + iv * DV;
        int idx = (im * NW + iw) * NV + iv;
        r.power[idx] = drone::power(V, mass).P;
        r.cost[idx] = drone::cost_per_km(V, mass, wind);
    }
    r.vopt[im * NW + iw] = drone::optimal_speed(mass, wind);
}

// строки раздаются потокам через одну: поток k берет k, k + n, k + 2n, ...
Maps compute(int nthreads) {
    Maps r;
    r.cost.resize(NM * NW * NV);
    r.power.resize(NM * NW * NV);
    r.vopt.resize(NM * NW);
    int rows = NM * NW;
    std::vector<std::thread> threads;
    for (int k = 0; k < nthreads; k++)
        threads.emplace_back([&r, k, nthreads, rows] {
            for (int row = k; row < rows; row += nthreads) compute_row(r, row / NW, row % NW);
        });
    for (auto& t : threads) t.join();
    return r;
}

double max_diff(const std::vector<double>& a, const std::vector<double>& b) {
    double d = 0;
    for (size_t i = 0; i < a.size(); i++) {
        if (std::isnan(a[i]) && std::isnan(b[i])) continue;
        if (std::isnan(a[i]) != std::isnan(b[i])) return INFINITY;
        d = std::max(d, std::fabs(a[i] - b[i]));
    }
    return d;
}

int main(int argc, char** argv) {
    std::string out = argc > 1 ? argv[1] : "output";
    int hw = std::max(1u, std::thread::hardware_concurrency());

    printf("grid: %d speeds x %d winds x %d payloads = %d points\n", NV, NW, NM, NV * NW * NM);
    printf("%8s %10s %8s %12s\n", "threads", "time, s", "speedup", "max diff");
    std::vector<int> counts = {1, 2, 4, 8};
    if (hw > 8) counts.push_back(hw);

    Maps base, r;
    double t1 = 0;
    FILE* csv = fopen((out + "/speedup.csv").c_str(), "w");
    if (!csv) { printf("cannot write to %s\n", out.c_str()); return 1; }
    fprintf(csv, "threads,time,speedup\n");
    for (int n : counts) {
        auto a = std::chrono::steady_clock::now();
        r = compute(n);
        double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count();
        if (n == 1) { base = r; t1 = sec; }
        double diff = std::max(max_diff(base.cost, r.cost), max_diff(base.vopt, r.vopt));
        printf("%8d %10.3f %8.2f %12.1e\n", n, sec, t1 / sec, diff);
        fprintf(csv, "%d,%.4f,%.3f\n", n, sec, t1 / sec);
        if (diff != 0) { printf("results differ between 1 and %d threads\n", n); return 1; }
    }
    fclose(csv);

    // файлы для ParaView: карта на каждый груз и линия оптимальной скорости
    for (int im = 0; im < NM; im++) {
        auto begin = r.cost.begin() + im * NW * NV;
        Field cost{"cost", std::vector<double>(begin, begin + NW * NV)};
        auto pb = r.power.begin() + im * NW * NV;
        Field power{"power", std::vector<double>(pb, pb + NW * NV)};
        char name[64];
        snprintf(name, sizeof name, "/map_%02d.vtk", im);
        write_grid(out + name, NV, NW, V0, W0, DV, DW, {cost, power});

        std::vector<P3> pts;
        std::vector<int> line;
        Field vopt{"vopt", {}};
        for (int iw = 0; iw < NW; iw++) {
            double v = r.vopt[im * NW + iw];
            pts.push_back({v, W0 + iw * DW, 0.02});
            line.push_back(iw);
            vopt.values.push_back(v);
        }
        snprintf(name, sizeof name, "/opt_%02d.vtk", im);
        write_polydata(out + name, pts, {line}, {vopt});
    }
    printf("optimal speed, no wind: %.2f m/s (0 kg), %.2f m/s (1 kg)\n",
           drone::optimal_speed(drone::m0, 0), drone::optimal_speed(drone::m0 + 1, 0));
    printf("written %d maps to %s\n", NM, out.c_str());
    return 0;
}
