// Модель мощности квадрокоптера (общая для micro и macro)
#pragma once
#include <cmath>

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

Power power(double V) {
    Power r;
    r.D = 0.5 * rho * CdS * V * V;
    r.T = sqrt(m * g * m * g + r.D * r.D);
    r.alpha = atan2(r.D, m * g);

    double vh2 = r.T / (2 * rho * A);   // v_h^2 (висение)
    double c = V * cos(r.alpha);
    double s = V * sin(r.alpha);

    // Ньютон для v_i * sqrt(c^2 + (s + v_i)^2) = v_h^2
    double v = sqrt(vh2);
    r.iters = 0;
    for (int k = 0; k < 50; k++) {
        r.iters++;
        double U = sqrt(c * c + (s + v) * (s + v));
        double f = v * U - vh2;
        double df = U + v * (s + v) / U;
        double dv = f / df;
        v -= dv;
        if (fabs(dv) < 1e-12) break;
    }
    r.vi = v;

    r.Pi = kappa * r.T * r.vi;
    r.PD = r.D * V;
    r.P = (r.Pi + r.PD) / eta + Pc;
    return r;
}
