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

double model_P(const Fit& f, double V, double mass) {
    return power_with(V, mass, f.cds, f.eta, f.pc).P;
}

// средняя относительная ошибка модели на выборке, %
double mean_error(const Fit& f, const std::vector<Segment>& d) {
    double s = 0;
    for (const Segment& x : d) s += fabs(model_P(f, x.V, m + x.payload) - x.P) / x.P;
    return 100 * s / d.size();
}

FILE* open_out(const std::string& path) {
    FILE* f = fopen(path.c_str(), "w");
    if (!f) {
        printf("cannot write %s\n", path.c_str());
        exit(1);
    }
    return f;
}

int main(int argc, char** argv) {
    std::string data_path = argc > 1 ? argv[1] : "data/segments.csv";
    std::string out = argc > 2 ? argv[2] : "results";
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

    // 2. Проверка на полетах, которых модель не видела
    printf("\n2. Validation: mean relative error of power\n");
    const char* splits[][2] = {{"train", "train (0, 500 g; 4-10 m/s)"},
                               {"test_V12", "test: 12 m/s (faster than train)"},
                               {"test_m250", "test: 250 g (between 0 and 500 g)"}};
    for (auto& s : splits) {
        std::vector<Segment> d = select(data, s[0]);
        printf("  %-36s %4zu segments  %5.1f %%\n", s[1], d.size(), mean_error(f, d));
    }
    FILE* pred = open_out(out + "/predictions.csv");
    fprintf(pred, "split,payload,V,P,P_model\n");
    for (const Segment& x : data)
        fprintf(pred, "%s,%.3f,%.4f,%.3f,%.3f\n", x.split.c_str(), x.payload, x.V, x.P, model_P(f, x.V, m + x.payload));
    fclose(pred);

    // 3. Оптимальная скорость: минимум мощности и минимум расхода на км
    printf("\n3. Optimal speed (battery 100 Wh, 20 %% reserve -> 80 Wh usable)\n");
    printf("%8s %14s %14s %12s %10s\n", "payload", "V_mp (min P)", "V_mr (min E/km)", "E/km, Wh", "range, km");
    FILE* opt = open_out(out + "/optimum.csv");
    fprintf(opt, "payload,V_mp,V_mr,e_min,range\n");
    for (double mp : {0.0, 0.25, 0.5}) {
        double mass = m + mp;
        auto e = [&](double V) { return model_P(f, V, mass) / V / 3.6; };
        double Vmp = golden([&](double V) { return model_P(f, V, mass); }, 0.5, 30);
        double Vmr = golden(e, 0.5, 30);
        double L = 80 / e(Vmr);
        printf("%6.0f g %14.2f %14.2f %12.2f %10.2f\n", mp * 1000, Vmp, Vmr, e(Vmr), L);
        fprintf(opt, "%.2f,%.4f,%.4f,%.4f,%.4f\n", mp, Vmp, Vmr, e(Vmr), L);
    }
    fclose(opt);

    FILE* cur = open_out(out + "/curves.csv");
    fprintf(cur, "V,P0,P250,P500,e0,e250,e500\n");
    for (double V = 0.5; V <= 20.001; V += 0.1) {
        double p[3];
        for (int k = 0; k < 3; k++) p[k] = model_P(f, V, m + 0.25 * k);
        fprintf(cur, "%.2f,%.3f,%.3f,%.3f,%.4f,%.4f,%.4f\n", V, p[0], p[1], p[2],
                p[0] / V / 3.6, p[1] / V / 3.6, p[2] / V / 3.6);
    }
    fclose(cur);
    return 0;
}
