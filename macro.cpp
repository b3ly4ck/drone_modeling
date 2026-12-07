// Макропроект: пять одинаковых дронов летят с разной скоростью,
// пока в батарее не останется 20 %. Потом садятся.
// Мощность - из модели (model.hpp), батарея: E -= P*dt.
// Время ускорено в 25 раз. Пробел - пауза, R - заново, Esc - выход.
// Запуск: macro.exe [секунд до выхода] [скриншот.png]
#include <cstdio>
#include <cstdlib>
#include "model.hpp"

const double E0 = 100.0;     // Вт*ч
const double Emin = 20.0;    // резерв
const double SPEEDUP = 25;
const double MAX_KM = 8;

struct Drone {
    double V, P;
    double E, t, x;
    double h;        // высота на экране, 1 = летит, 0 = сел
    bool done;
};

void start(Drone* d, int n, double* speeds) {
    for (int i = 0; i < n; i++) {
        d[i].V = speeds[i];
        d[i].P = power(speeds[i]).P;
        d[i].E = E0; d[i].t = 0; d[i].x = 0;
        d[i].h = 1; d[i].done = false;
    }
}

void step(Drone& d, double dt) {
    if (d.done) return;
    double dE = d.P * dt / 3600;
    if (d.E - dE <= Emin) {
        double last = (d.E - Emin) * 3600 / d.P;
        d.t += last; d.x += d.V * last; d.E = Emin;
        d.done = true;
        return;
    }
    d.E -= dE; d.t += dt; d.x += d.V * dt;
}

int main() {
    double Vmp = golden([](double V) { return power(V).P; }, 0.5, 30);
    double Vmr = golden(energy_per_km, 0.5, 30);
    double speeds[5] = {5, Vmp, Vmr, 17, 20};
    Drone d[5];
    start(d, 5, speeds);
    for (int i = 0; i < 5; i++) {
        while (!d[i].done) step(d[i], 1.0);
        printf("V = %5.2f m/s  P = %6.1f W  t = %d:%02d  L = %.2f km\n",
               d[i].V, d[i].P, int(d[i].t) / 60, int(d[i].t) % 60, d[i].x / 1000);
    }
    return 0;
}
