// Макропроект: пять одинаковых дронов летят с разной скоростью,
// пока в батарее не останется 20 %. Потом садятся.
// Мощность - из модели (model.hpp), батарея: E -= P*dt.
// Время ускорено в 25 раз. Пробел - пауза, R - заново, Esc - выход.
// Запуск: macro.exe [секунд до выхода] [скриншот.png]
#include <cstdio>
#include <cstdlib>
#include "model.hpp"
#include "draw.hpp"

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

void drawDrone(sf::RenderWindow& w, float x, float y, double spin, bool flying, sf::Color c) {
    sf::RectangleShape body(sf::Vector2f(40, 8));
    body.setOrigin(20, 4);
    body.setPosition(x, y);
    body.setFillColor(c);
    w.draw(body);
    for (int k = -1; k <= 1; k += 2) {
        float len = flying ? 26 * std::fabs(std::cos(spin + k)) : 26;
        line(w, {x + k * 18 - len / 2, y - 9}, {x + k * 18 + len / 2, y - 9}, sf::Color(30, 30, 30), 3);
        line(w, {x + k * 18, y - 4}, {x + k * 18, y - 9}, sf::Color(30, 30, 30), 2);
        line(w, {x + k * 10, y + 4}, {x + k * 13, y + 12}, sf::Color(30, 30, 30), 2);
    }
}

int main(int argc, char** argv) {
    double quit_after = argc > 1 ? atof(argv[1]) : 0;
    const char* shot = argc > 2 ? argv[2] : nullptr;
    if (!font.loadFromFile("C:/Windows/Fonts/consola.ttf")) {
        printf("font not found\n");
        return 1;
    }

    double Vmp = golden([](double V) { return power(V).P; }, 0.5, 30);
    double Vmr = golden(energy_per_km, 0.5, 30);
    double speeds[5] = {5, Vmp, Vmr, 17, 20};
    sf::Color colors[5] = {sf::Color(150, 60, 160), sf::Color(30, 90, 200), sf::Color(0, 140, 70),
                           sf::Color(220, 140, 0), sf::Color(210, 60, 40)};
    Drone d[5];
    start(d, 5, speeds);

    sf::ContextSettings cs;
    cs.antialiasingLevel = 4;
    sf::RenderWindow w(sf::VideoMode(1000, 600), "drone macro", sf::Style::Close, cs);
    w.setFramerateLimit(60);

    double real_t = 0, spin = 0;
    bool pause = false;
    float x0 = 120, x1 = 970;

    while (w.isOpen()) {
        sf::Event e;
        while (w.pollEvent(e)) {
            if (e.type == sf::Event::Closed) w.close();
            if (e.type == sf::Event::KeyPressed) {
                if (e.key.code == sf::Keyboard::Escape) w.close();
                if (e.key.code == sf::Keyboard::Space) pause = !pause;
                if (e.key.code == sf::Keyboard::R) start(d, 5, speeds);
            }
        }

        double dt = 1.0 / 60;
        real_t += dt;
        if (!pause) {
            spin += dt * 40;
            for (int i = 0; i < 5; i++) {
                step(d[i], dt * SPEEDUP);
                if (d[i].done && d[i].h > 0) d[i].h = std::max(0.0, d[i].h - dt / 1.5);  // посадка
            }
        }

        w.clear(sf::Color(200, 225, 245));
        double tmax = 0;
        for (int i = 0; i < 5; i++) tmax = std::max(tmax, d[i].t);
        char buf[200];
        snprintf(buf, sizeof buf, "время полета %d:%02d   (ускорено x25)", int(tmax) / 60, int(tmax) % 60);
        text(w, buf, 15, 10, 20);

        for (int km = 0; km <= MAX_KM; km++) {
            float x = x0 + km * (x1 - x0) / MAX_KM;
            snprintf(buf, sizeof buf, "%d км", km);
            text(w, buf, x - 15, 42, 15, sf::Color(80, 80, 80));
        }

        for (int i = 0; i < 5; i++) {
            float top = 70 + i * 104;
            float gy = top + 92;   // земля
            sf::RectangleShape grass(sf::Vector2f(1000, 10));
            grass.setPosition(0, gy);
            grass.setFillColor(sf::Color(120, 170, 90));
            w.draw(grass);

            // скорость и батарея
            snprintf(buf, sizeof buf, "%.1f м/с", d[i].V);
            text(w, buf, 10, top + 12, 18, colors[i]);
            sf::RectangleShape bat(sf::Vector2f(80, 14));
            bat.setPosition(10, top + 40);
            bat.setFillColor(sf::Color::White);
            bat.setOutlineColor(sf::Color(60, 60, 60));
            bat.setOutlineThickness(1);
            w.draw(bat);
            double frac = d[i].E / E0;
            sf::RectangleShape lvl(sf::Vector2f(80 * frac, 14));
            lvl.setPosition(10, top + 40);
            lvl.setFillColor(frac > 0.3 ? sf::Color(80, 180, 80) : sf::Color(220, 60, 40));
            w.draw(lvl);
            snprintf(buf, sizeof buf, "%3.0f%%", 100 * frac);
            text(w, buf, 30, top + 56, 14);

            float x = x0 + float(d[i].x / 1000 / MAX_KM) * (x1 - x0);
            float y = gy - 14 - float(d[i].h) * 50;
            line(w, {x0, gy - 64}, {x, gy - 64}, sf::Color(colors[i].r, colors[i].g, colors[i].b, 90), 2);
            drawDrone(w, x, y, spin, d[i].h > 0, colors[i]);
            snprintf(buf, sizeof buf, "%.2f км", d[i].x / 1000);
            text(w, buf, x - 30, y - 38, 16, d[i].done ? colors[i] : sf::Color::Black);
        }

        if (quit_after > 0 && real_t >= quit_after) {
            if (shot) screenshot(w, shot);
            w.close();
        }
        w.display();
    }
    return 0;
}
