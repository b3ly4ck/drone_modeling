// Макропроект: исследование.
// Вопрос: с какой скоростью должен лететь дрон доставки, чтобы расход
// энергии на километр был минимальным?
// 1. Подбор параметров модели (CdS, eta, Pc) по реальным полетам.
// Запуск: research.exe [data/segments.csv] [папка_результатов]
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "fit.hpp"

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

    // 4. Верификация и сходимость численных методов
    printf("\n4. Verification and convergence\n");

    // висение (V = 0): ответ известен из формулы v_h = sqrt(mg / (2 rho A))
    double vh = sqrt(m * g / (2 * rho * A));
    double vi0 = power_with(0, m, f.cds, f.eta, f.pc).vi;
    printf("hover check: Newton v_i = %.12f, formula v_h = %.12f, diff = %.1e\n", vi0, vh, fabs(vi0 - vh));

    // Ньютон при V = 10 м/с: ошибка e_k = |v_k - v*|, для квадратичной
    // сходимости отношение e_{k+1} / e_k^2 должно быть примерно постоянным
    std::vector<double> h;
    double vstar = power_with(10, m, f.cds, f.eta, f.pc, &h).vi;
    FILE* nw = open_out(out + "/newton.csv");
    fprintf(nw, "k,error\n");
    printf("Newton at V = 10 m/s:\n%4s %14s %16s\n", "k", "|v_k - v*|", "e_k+1 / e_k^2");
    for (size_t k = 0; k < h.size(); k++) {
        double ek = fabs(h[k] - vstar);
        fprintf(nw, "%zu,%.3e\n", k, ek);
        if (ek == 0) break;
        double next = k + 1 < h.size() ? fabs(h[k + 1] - vstar) : 0;
        printf("%4zu %14.3e %16.3f\n", k, ek, next > 0 ? next / (ek * ek) : 0.0);
    }
    fclose(nw);

    // золотое сечение: интервал сжимается в 1.618 раза за шаг;
    // ответ сравниваем с перебором по мелкой сетке
    int evals = 0;
    auto e0 = [&](double V) { evals++; return model_P(f, V, m) / V / 3.6; };
    double Vg = golden(e0, 0.5, 30);
    double best = 1e9, Vgrid = 0;
    for (double V = 0.5; V <= 30; V += 1e-4) {
        double e = model_P(f, V, m) / V / 3.6;
        if (e < best) { best = e; Vgrid = V; }
    }
    int theory = (int)ceil(log(29.5 / 1e-7) / log((1 + sqrt(5.0)) / 2)) + 2;
    printf("golden section: V = %.5f, function calls = %d (theory %d)\n", Vg, evals, theory);
    printf("grid search (step 1e-4, 295000 calls): V = %.4f, diff = %.1e\n", Vgrid, fabs(Vg - Vgrid));
    FILE* gs = open_out(out + "/golden.csv");
    fprintf(gs, "step,width\n");
    for (int k = 0; k <= theory - 2; k++) fprintf(gs, "%d,%.4e\n", k, 29.5 * pow((sqrt(5.0) - 1) / 2, k));
    fclose(gs);

    // подобранные параметры совпадают с константами в model.hpp
    printf("fit vs model.hpp: CdS %.4f / %.4f, eta %.3f / %.3f, Pc %.1f / %.1f\n",
           f.cds, CdS, f.eta, eta, f.pc, Pc);
    return 0;
}
