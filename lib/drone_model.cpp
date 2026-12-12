#include "drone_model.hpp"

namespace drone {

Power power(double V, double mass) {
    Power r;
    r.D = 0.5 * rho * CdS * V * V;
    r.T = std::sqrt(mass * g * mass * g + r.D * r.D);
    r.alpha = std::atan2(r.D, mass * g);

    double vh2 = r.T / (2 * rho * A);   // v_h^2 (висение)
    double c = V * std::cos(r.alpha);
    double s = V * std::sin(r.alpha);

    // Ньютон для v_i * sqrt(c^2 + (s + v_i)^2) = v_h^2
    double v = std::sqrt(vh2);
    r.iters = 0;
    for (int k = 0; k < 50; k++) {
        r.iters++;
        double U = std::sqrt(c * c + (s + v) * (s + v));
        double f = v * U - vh2;
        double df = U + v * (s + v) / U;
        double dv = f / df;
        v -= dv;
        if (std::fabs(dv) < 1e-12) break;
    }
    r.vi = v;

    r.Pi = kappa * r.T * r.vi;
    r.PD = r.D * V;
    r.P = (r.Pi + r.PD) / eta + Pc;
    return r;
}

double cost_per_km(double V, double mass, double wind) {
    double Vg = V - wind;
    if (Vg < 0.1) return NAN;
    return power(V, mass).P / Vg / 3.6;
}

double optimal_speed(double mass, double wind) {
    double lo = std::max(0.5, wind + 0.5);   // медленнее ветра лететь нельзя
    return golden([&](double V) { return cost_per_km(V, mass, wind); }, lo, 30);
}

}  // namespace drone
