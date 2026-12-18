// Модель мощности квадрокоптера (общая для micro и macro)
#pragma once
#include <cmath>
#include <vector>

const double g = 9.81;
const double rho = 1.225;   // плотность воздуха
const double A = 0.342;     // площадь винтов
const double kappa = 1.15;
const double m = 3.68;      // масса дрона

// подобраны по данным полетов
const double CdS = 0.0945;
const double eta = 0.611;
const double Pc = 84.6;

struct Power {
    double D, T, alpha, vi, Pi, PD, P;
    int iters;
};

// Мощность с явно заданными параметрами (нужно для подбора по данным).
// V - скорость относительно воздуха, mass - масса вместе с грузом.
// Если hist != nullptr, туда пишутся приближения метода Ньютона.
Power power_with(double V, double mass, double cds, double eff, double pc,
                 std::vector<double>* hist = nullptr) {
    Power r;
    r.D = 0.5 * rho * cds * V * V;
    r.T = sqrt(mass * g * mass * g + r.D * r.D);
    r.alpha = atan2(r.D, mass * g);

    double vh2 = r.T / (2 * rho * A);   // v_h^2 (висение)
    double c = V * cos(r.alpha);
    double s = V * sin(r.alpha);

    // Ньютон для v_i * sqrt(c^2 + (s + v_i)^2) = v_h^2
    double v = sqrt(vh2);
    if (hist) hist->push_back(v);
    r.iters = 0;
    for (int k = 0; k < 50; k++) {
        r.iters++;
        double U = sqrt(c * c + (s + v) * (s + v));
        double f = v * U - vh2;
        double df = U + v * (s + v) / U;
        double dv = f / df;
        v -= dv;
        if (hist) hist->push_back(v);
        if (fabs(dv) < 1e-12) break;
    }
    r.vi = v;

    r.Pi = kappa * r.T * r.vi;
    r.PD = r.D * V;
    r.P = (r.Pi + r.PD) / eff + pc;
    return r;
}

// Мощность с параметрами, подобранными по полетам
Power power(double V, double mass = m) {
    return power_with(V, mass, CdS, eta, Pc);
}

// расход энергии на км, Вт*ч/км
double energy_per_km(double V) {
    return power(V).P / V / 3.6;
}

// то же с грузом и ветром: путь считается над землей, Vg = V - wind
// (wind > 0 - встречный ветер)
double cost_per_km(double V, double mass, double wind) {
    double Vg = V - wind;
    if (Vg < 0.1) return 1e9;   // против ветра не летим
    return power(V, mass).P / Vg / 3.6;
}

// золотое сечение, минимум f на [a, b].
// Если hist != nullptr, на каждом шаге туда пишутся a, b, x1, x2.
template <class F>
double golden(F f, double a, double b, std::vector<double>* hist = nullptr) {
    double r = (sqrt(5.0) - 1) / 2;
    double x1 = b - r * (b - a), x2 = a + r * (b - a);
    double f1 = f(x1), f2 = f(x2);
    while (b - a > 1e-7) {
        if (hist) hist->insert(hist->end(), {a, b, x1, x2});
        if (f1 < f2) {
            b = x2; x2 = x1; f2 = f1;
            x1 = b - r * (b - a); f1 = f(x1);
        } else {
            a = x1; x1 = x2; f1 = f2;
            x2 = a + r * (b - a); f2 = f(x2);
        }
    }
    return (a + b) / 2;
}
