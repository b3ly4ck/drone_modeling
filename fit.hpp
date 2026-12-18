// Данные полетов и подбор параметров модели (общее для research и research_video)
#pragma once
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

double model_P(const Fit& f, double V, double mass) {
    return power_with(V, mass, f.cds, f.eta, f.pc).P;
}

// средняя относительная ошибка модели на выборке, %
double mean_error(const Fit& f, const std::vector<Segment>& d) {
    double s = 0;
    for (const Segment& x : d) s += fabs(model_P(f, x.V, m + x.payload) - x.P) / x.P;
    return 100 * s / d.size();
}
