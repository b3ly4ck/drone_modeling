// Макропроект: исследование.
// Вопрос: с какой скоростью должен лететь дрон доставки, чтобы расход
// энергии на километр был минимальным?
// 1. Подбор параметров модели (CdS, eta, Pc) по реальным полетам.
// Запуск: research.exe [data/segments.csv] [папка_результатов]
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "model.hpp"

// участок крейсерского полета из данных
struct Segment {
    int flight;
    double speed;     // заданная скорость, м/с
    double payload;   // груз, кг
    double V;         // скорость относительно воздуха, м/с
    double P;         // измеренная средняя мощность, Вт
    std::string split;
};

std::vector<Segment> load(const std::string& path) {
    std::ifstream f(path);
    if (!f) {
        printf("cannot open %s\n", path.c_str());
        exit(1);
    }
    // flight,speed,payload,route,seg,t0,t1,dur,V_air,V_ground,vz,P,n,e_Wh_per_km,split
    std::vector<Segment> data;
    std::string line;
    std::getline(f, line);
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::stringstream ss(line);
        std::vector<std::string> col;
        std::string c;
        while (std::getline(ss, c, ',')) col.push_back(c);
        if (col.size() != 15) continue;
        data.push_back({std::stoi(col[0]), std::stod(col[1]), std::stod(col[2]) / 1000,
                        std::stod(col[8]), std::stod(col[11]), col[14]});
    }
    return data;
}

std::vector<Segment> select(const std::vector<Segment>& d, const std::string& split) {
    std::vector<Segment> r;
    for (const Segment& s : d)
        if (s.split == split) r.push_back(s);
    return r;
}

struct Fit {
    double cds, eta, pc;
    double rmse;   // среднеквадратичная ошибка, Вт
};

// При заданном CdS модель линейна по a = 1/eta и Pc:
//   P = a * X + Pc,  где X = kappa*T*v_i + D*V.
// Прямую находим обычным МНК.
Fit fit_line(const std::vector<Segment>& tr, double cds) {
    std::vector<double> X(tr.size());
    double n = tr.size(), sx = 0, sy = 0, sxx = 0, sxy = 0;
    for (size_t i = 0; i < tr.size(); i++) {
        Power p = power_with(tr[i].V, m + tr[i].payload, cds, 1, 0);
        X[i] = p.Pi + p.PD;
        sx += X[i]; sy += tr[i].P; sxx += X[i] * X[i]; sxy += X[i] * tr[i].P;
    }
    double a = (n * sxy - sx * sy) / (n * sxx - sx * sx);
    double b = (sy - a * sx) / n;
    double sse = 0;
    for (size_t i = 0; i < tr.size(); i++) sse += (a * X[i] + b - tr[i].P) * (a * X[i] + b - tr[i].P);
    return {cds, 1 / a, b, sqrt(sse / n)};
}

// CdS ищем золотым сечением: минимум ошибки на [0, 0.3]
Fit fit(const std::vector<Segment>& tr) {
    double cds = golden([&](double c) { return fit_line(tr, c).rmse; }, 0.0, 0.3);
    return fit_line(tr, cds);
}

int main(int argc, char** argv) {
    std::string data_path = argc > 1 ? argv[1] : "data/segments.csv";
    std::vector<Segment> data = load(data_path);
    std::vector<Segment> train = select(data, "train");
    printf("segments: %zu, train: %zu\n", data.size(), train.size());

    printf("\n1. Fit on train flights (0 and 500 g, 4-10 m/s)\n");
    printf("%8s %10s %8s %10s\n", "CdS", "eta", "Pc", "RMSE, W");
    for (double c = 0; c <= 0.3001; c += 0.05) {
        Fit f = fit_line(train, c);
        printf("%8.3f %10.3f %8.1f %10.2f\n", f.cds, f.eta, f.pc, f.rmse);
    }
    Fit f = fit(train);
    printf("best: CdS = %.4f m^2, eta = %.3f, Pc = %.1f W, RMSE = %.2f W\n", f.cds, f.eta, f.pc, f.rmse);
    return 0;
}
