// Микропроект: один дрон в полете.
// Скорость плавно меняется 0 -> 20 -> 0 м/с, модель считает
// сопротивление, наклон, тягу, поток через винт (Ньютон) и мощность.
// Клавиши: вверх/вниз - скорость, A - авто, Esc - выход.
// Запуск: micro.exe [секунд до выхода] [скриншот.png]
#include <cstdio>
#include <cstdlib>
#include "model.hpp"
#include "draw.hpp"

const double PI = 3.14159265358979;

// дрон сбоку, повернут на угол наклона
void drawDrone(sf::RenderWindow& w, float x, float y, const Power& p, double spin) {
    sf::Transform tr;
    tr.translate(x, y);
    tr.rotate(p.alpha * 180 / PI);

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
    sf::RenderWindow w(sf::VideoMode(1000, 600), "drone micro", sf::Style::Close, cs);
    w.setFramerateLimit(60);

    double Vopt = golden(energy_per_km, 0.5, 30);
    double V = 0, t = 0, ground = 0, sky = 0, spin = 0;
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
            }
        }

        double dt = 1.0 / 60;
        t += dt;
        if (autoV) V = 10 - 10 * cos(2 * PI * t / 30);
        Power p = power(V);
        ground += V * dt * 40;
        sky += V * dt * 8;
        spin += dt * 40;

        w.clear(sf::Color(200, 225, 245));

        // облака и земля едут назад со скоростью полета
        for (int i = 0; i < 4; i++) {
            float x = std::fmod(i * 300 - sky, 1200.0);
            if (x < -100) x += 1200;
            cloud(w, x, 90 + (i % 2) * 60);
        }
        sf::RectangleShape grass(sf::Vector2f(1000, 80));
        grass.setPosition(0, 520);
        grass.setFillColor(sf::Color(120, 170, 90));
        w.draw(grass);
        for (int i = 0; i < 12; i++) {
            float x = std::fmod(i * 100 - ground, 1200.0);
            if (x < -100) x += 1200;
            line(w, {x, 545}, {x + 40, 545}, sf::Color(90, 140, 70), 6);
        }

        float cx = 430, cy = 300;
        drawDrone(w, cx, cy, p, spin);

        // силы: вес, тяга, сопротивление (2.5 пикселя на ньютон)
        float k = 2.5f, W = m * g;
        arrow(w, {cx, cy}, {cx, cy + W * k}, sf::Color(90, 90, 90));
        sf::Vector2f tipT(cx + sin(p.alpha) * p.T * k, cy - cos(p.alpha) * p.T * k);
        arrow(w, {cx, cy}, tipT, sf::Color(30, 90, 200));
        arrow(w, {cx, cy}, {cx - float(p.D) * k, cy}, sf::Color(210, 60, 40));
        text(w, "mg", cx + 8, cy + W * k - 20, 20, sf::Color(90, 90, 90));
        text(w, "T", tipT.x + 8, tipT.y - 10, 20, sf::Color(30, 90, 200));
        if (p.D > 1) text(w, "D", cx - p.D * k - 22, cy + 2, 20, sf::Color(210, 60, 40));

        // подложки под текст и график
        sf::RectangleShape box(sf::Vector2f(330, 190));
        box.setPosition(8, 10);
        box.setFillColor(sf::Color(255, 255, 255, 200));
        w.draw(box);
        box.setSize(sf::Vector2f(362, 185));
        box.setPosition(630, 22);
        w.draw(box);

        char buf[200];
        float y = 15;
        snprintf(buf, sizeof buf, "V     = %5.1f м/с", V);              text(w, buf, 15, y, 20); y += 26;
        snprintf(buf, sizeof buf, "наклон= %5.1f град", p.alpha * 180 / PI); text(w, buf, 15, y, 20); y += 26;
        snprintf(buf, sizeof buf, "D     = %5.1f Н", p.D);              text(w, buf, 15, y, 20); y += 26;
        snprintf(buf, sizeof buf, "T     = %5.1f Н", p.T);              text(w, buf, 15, y, 20); y += 26;
        snprintf(buf, sizeof buf, "v_i   = %5.2f м/с (%d итер.)", p.vi, p.iters); text(w, buf, 15, y, 20); y += 26;
        snprintf(buf, sizeof buf, "P     = %5.0f Вт", p.P);             text(w, buf, 15, y, 20); y += 26;
        if (V > 1) {
            snprintf(buf, sizeof buf, "на км = %5.1f Вт*ч", p.P / V / 3.6);
            text(w, buf, 15, y, 20);
        }

        // шкала расхода на км: где мы сейчас и где оптимум
        float bx = 640, by = 30, bw = 330;
        text(w, "расход на км", bx, by - 5, 18);
        for (int i = 1; i <= 200; i++) {
            double v0 = 0.1 * (i - 1) + 0.1, v1 = 0.1 * i + 0.1;
            double e0 = energy_per_km(v0), e1 = energy_per_km(v1);
            if (e0 > 40 || e1 > 40) continue;
            line(w, {bx + float(v0 / 20) * bw, by + 140 - float(e0) * 3},
                    {bx + float(v1 / 20) * bw, by + 140 - float(e1) * 3}, sf::Color::Black, 2);
        }
        line(w, {bx, by + 140}, {bx + bw, by + 140}, sf::Color(120, 120, 120), 1);
        float ox = bx + float(Vopt / 20) * bw;
        line(w, {ox, by + 25}, {ox, by + 140}, sf::Color(0, 140, 70), 2);
        snprintf(buf, sizeof buf, "опт. %.1f м/с", Vopt);
        text(w, buf, ox + 5, by + 145, 16, sf::Color(0, 140, 70));
        if (V > 1 && energy_per_km(V) < 40)
            circle(w, bx + float(V / 20) * bw, by + 140 - float(energy_per_km(V)) * 3, 6, sf::Color(210, 60, 40));

        if (quit_after > 0 && t >= quit_after) {
            if (shot) screenshot(w, shot);
            w.close();
        }
        w.display();
    }
    return 0;
}
