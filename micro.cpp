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

        char buf[64];
        snprintf(buf, sizeof buf, "V = %.1f м/с", V);
        text(w, buf, 15, 15, 20);

        if (quit_after > 0 && t >= quit_after) {
            if (shot) screenshot(w, shot);
            w.close();
        }
        w.display();
    }
    return 0;
}
