// Модель мощности квадрокоптера - статическая библиотека drone_model
#pragma once
#include <cmath>

namespace drone {

const double g = 9.81;
const double rho = 1.225;   // плотность воздуха
const double A = 0.342;     // площадь винтов
const double kappa = 1.15;
const double m0 = 3.68;     // масса дрона без груза

// подобраны по данным полетов
const double CdS = 0.0945;
const double eta = 0.611;
const double Pc = 84.6;

struct Power {
    double D, T, alpha, vi, Pi, PD, P;
    int iters;
};

// V - скорость относительно воздуха, mass - масса вместе с грузом
Power power(double V, double mass = m0);

// расход энергии на км пути над землей, Вт*ч/км; Vg = V - wind
// (wind > 0 - встречный ветер). Если дрон не движется вперед - NAN
double cost_per_km(double V, double mass, double wind);

// оптимальная скорость при данном грузе и ветре (золотое сечение)
double optimal_speed(double mass, double wind);

// золотое сечение, минимум f на [a, b]
template <class F>
double golden(F f, double a, double b) {
    double r = (std::sqrt(5.0) - 1) / 2;
    double x1 = b - r * (b - a), x2 = a + r * (b - a);
    double f1 = f(x1), f2 = f(x2);
    while (b - a > 1e-7) {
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

}  // namespace drone
