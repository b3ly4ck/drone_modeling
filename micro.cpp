// Микропроект: один дрон в полете.
// Скорость плавно меняется 0 -> 20 -> 0 м/с, модель считает
// сопротивление, наклон, тягу, поток через винт (Ньютон) и мощность.
// Клавиши: вверх/вниз - скорость, W/S - груз, A - авто, Esc - выход.
// Запуск: micro.exe [секунд до выхода] [скриншот.png]
#include <cstdio>
#include <cstdlib>
#include "model.hpp"
#include "draw.hpp"

const double PI = 3.14159265358979;
const int WIN_W = 1200, WIN_H = 700;
const float GROUND_Y = 620;

// дрон сбоку, повернут на угол наклона; под ним груз
void drawDrone(sf::RenderWindow& w, float x, float y, const Power& p, double spin, double payload) {
    sf::Transform tr;
    tr.translate(x, y);
    tr.rotate(p.alpha * 180 / PI);

    // груз висит на тросе строго вниз
    if (payload > 0) {
        float side = 20 + payload * 30;
        line(w, {x, y + 14}, {x, y + 60}, sf::Color(60, 60, 60), 2);
        sf::RectangleShape box(sf::Vector2f(side, side));
        box.setOrigin(side / 2, 0);
        box.setPosition(x, y + 60);
        box.setFillColor(sf::Color(170, 120, 60));
        box.setOutlineColor(sf::Color(110, 75, 35));
        box.setOutlineThickness(2);
        w.draw(box);
    }

    sf::RectangleShape arm(sf::Vector2f(260, 8));
    arm.setOrigin(130, 4);
    arm.setFillColor(sf::Color(70, 70, 70));
    w.draw(arm, tr);

    sf::RectangleShape body(sf::Vector2f(90, 28));
    body.setOrigin(45, 14);
    body.setFillColor(sf::Color(40, 40, 40));
    w.draw(body, tr);

    for (int k = -1; k <= 1; k += 2) {
        sf::RectangleShape motor(sf::Vector2f(12, 18));
        motor.setOrigin(6, 18);
        motor.setPosition(k * 130, -2);
        motor.setFillColor(sf::Color(40, 40, 40));
        w.draw(motor, tr);

        // лопасть крутится: видимая длина меняется
        float len = 100 * std::fabs(std::cos(spin + k));
        sf::RectangleShape blade(sf::Vector2f(len, 4));
        blade.setOrigin(len / 2, 2);
        blade.setPosition(k * 130, -22);
        blade.setFillColor(sf::Color(30, 30, 30));
        w.draw(blade, tr);

        // воздух через винт, длина стрелки ~ v_i
        for (int j = -1; j <= 1; j += 2) {
            sf::Vector2f a = tr.transformPoint(k * 130 + j * 28, -10);
            sf::Vector2f b = tr.transformPoint(k * 130 + j * 28, -10 + p.vi * 10);
            arrow(w, a, b, sf::Color(70, 150, 230));
        }
    }
}

int main(int argc, char** argv) {
    double quit_after = argc > 1 ? atof(argv[1]) : 0;
    const char* shot = argc > 2 ? argv[2] : nullptr;
    if (!font.loadFromFile("C:/Windows/Fonts/consola.ttf")) {
        printf("font not found\n");
        return 1;
    }

    sf::ContextSettings cs;
    cs.antialiasingLevel = 4;
    sf::RenderWindow w(sf::VideoMode(WIN_W, WIN_H), "drone micro", sf::Style::Close, cs);
    w.setFramerateLimit(60);

    double V = 0, t = 0, ground = 0, sky = 0, spin = 0;
    double payload = 0;   // кг
    bool autoV = true;

    while (w.isOpen()) {
        sf::Event e;
        while (w.pollEvent(e)) {
            if (e.type == sf::Event::Closed) w.close();
            if (e.type == sf::Event::KeyPressed) {
                if (e.key.code == sf::Keyboard::Escape) w.close();
                if (e.key.code == sf::Keyboard::A) autoV = !autoV;
                if (e.key.code == sf::Keyboard::Up) { autoV = false; V = std::min(20.0, V + 1); }
                if (e.key.code == sf::Keyboard::Down) { autoV = false; V = std::max(0.0, V - 1); }
                if (e.key.code == sf::Keyboard::W) payload = std::min(1.0, payload + 0.1);
                if (e.key.code == sf::Keyboard::S) payload = std::max(0.0, payload - 0.1);
            }
        }

        double dt = 1.0 / 60;
        t += dt;
        if (autoV) V = 10 - 10 * cos(2 * PI * t / 30);
        double mass = m + payload;
        Power p = power(V, mass);
        double Vopt = golden([&](double v) { return cost_per_km(v, mass, 0); }, 0.5, 30);
        ground += V * dt * 40;
        sky += V * dt * 8;
        spin += dt * 40;

        w.clear(sf::Color(200, 225, 245));

        // облака и земля едут назад со скоростью полета
        for (int i = 0; i < 5; i++) {
            float x = std::fmod(i * 300 - sky, 1500.0);
            if (x < -100) x += 1500;
            cloud(w, x, 90 + (i % 2) * 60);
        }
        sf::RectangleShape grass(sf::Vector2f(WIN_W, WIN_H - GROUND_Y));
        grass.setPosition(0, GROUND_Y);
        grass.setFillColor(sf::Color(120, 170, 90));
        w.draw(grass);
        for (int i = 0; i < 14; i++) {
            float x = std::fmod(i * 100 - ground, 1400.0);
            if (x < -100) x += 1400;
            line(w, {x, GROUND_Y + 25}, {x + 40, GROUND_Y + 25}, sf::Color(90, 140, 70), 6);
        }

        float cx = 480, cy = 330;
        drawDrone(w, cx, cy, p, spin, payload);

        // силы: вес, тяга, сопротивление (2.5 пикселя на ньютон)
        float k = 2.5f, W = mass * g;
        arrow(w, {cx, cy}, {cx, cy + W * k}, sf::Color(90, 90, 90));
        sf::Vector2f tipT(cx + sin(p.alpha) * p.T * k, cy - cos(p.alpha) * p.T * k);
        arrow(w, {cx, cy}, tipT, sf::Color(30, 90, 200));
        arrow(w, {cx, cy}, {cx - float(p.D) * k, cy}, sf::Color(210, 60, 40));
        text(w, "mg", cx + 8, cy + W * k - 20, 20, sf::Color(90, 90, 90));
        text(w, "T", tipT.x + 8, tipT.y - 10, 20, sf::Color(30, 90, 200));
        if (p.D > 1) text(w, "D", cx - p.D * k - 22, cy + 2, 20, sf::Color(210, 60, 40));

        // подложки под текст и график
        sf::RectangleShape box(sf::Vector2f(360, 220));
        box.setPosition(8, 10);
        box.setFillColor(sf::Color(255, 255, 255, 200));
        w.draw(box);
        box.setSize(sf::Vector2f(362, 185));
        box.setPosition(828, 22);
        w.draw(box);

        char buf[200];
        float y = 15;
        snprintf(buf, sizeof buf, "V     = %5.1f м/с", V);              text(w, buf, 15, y, 20); y += 26;
        snprintf(buf, sizeof buf, "масса = %5.2f кг (груз %.1f)", mass, payload); text(w, buf, 15, y, 20); y += 26;
        snprintf(buf, sizeof buf, "наклон= %5.1f град", p.alpha * 180 / PI); text(w, buf, 15, y, 20); y += 26;
        snprintf(buf, sizeof buf, "D     = %5.1f Н", p.D);              text(w, buf, 15, y, 20); y += 26;
        snprintf(buf, sizeof buf, "T     = %5.1f Н", p.T);              text(w, buf, 15, y, 20); y += 26;
        snprintf(buf, sizeof buf, "v_i   = %5.2f м/с (%d итер.)", p.vi, p.iters); text(w, buf, 15, y, 20); y += 26;
        snprintf(buf, sizeof buf, "P     = %5.0f Вт", p.P);             text(w, buf, 15, y, 20); y += 26;
        if (V > 1) {
            snprintf(buf, sizeof buf, "на км = %5.1f Вт*ч", cost_per_km(V, mass, 0));
            text(w, buf, 15, y, 20);
        }

        // шкала расхода на км: где мы сейчас и где оптимум
        float bx = 838, by = 30, bw = 330;
        text(w, "расход на км", bx, by - 5, 18);
        for (int i = 1; i <= 200; i++) {
            double v0 = 0.1 * (i - 1) + 0.1, v1 = 0.1 * i + 0.1;
            double e0 = cost_per_km(v0, mass, 0), e1 = cost_per_km(v1, mass, 0);
            if (e0 > 40 || e1 > 40) continue;
            line(w, {bx + float(v0 / 20) * bw, by + 140 - float(e0) * 3},
                    {bx + float(v1 / 20) * bw, by + 140 - float(e1) * 3}, sf::Color::Black, 2);
        }
        line(w, {bx, by + 140}, {bx + bw, by + 140}, sf::Color(120, 120, 120), 1);
        float ox = bx + float(Vopt / 20) * bw;
        line(w, {ox, by + 25}, {ox, by + 140}, sf::Color(0, 140, 70), 2);
        snprintf(buf, sizeof buf, "опт. %.1f м/с", Vopt);
        text(w, buf, ox + 5, by + 145, 16, sf::Color(0, 140, 70));
        double eV = cost_per_km(V, mass, 0);
        if (V > 1 && eV < 40)
            circle(w, bx + float(V / 20) * bw, by + 140 - float(eV) * 3, 6, sf::Color(210, 60, 40));

        if (quit_after > 0 && t >= quit_after) {
            if (shot) screenshot(w, shot);
            w.close();
        }
        w.display();
    }
    return 0;
}
