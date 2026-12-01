// Простые функции рисования для обоих проектов
#pragma once
#include <SFML/Graphics.hpp>
#include <cmath>
#include <string>

sf::Font font;

void text(sf::RenderTarget& w, std::string s, float x, float y, int size,
          sf::Color c = sf::Color::Black) {
    sf::Text t(sf::String::fromUtf8(s.begin(), s.end()), font, size);
    t.setFillColor(c);
    t.setPosition(x, y);
    w.draw(t);
}

void line(sf::RenderTarget& w, sf::Vector2f a, sf::Vector2f b, sf::Color c, float th) {
    sf::Vector2f d = b - a;
    float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 0.5f) return;
    sf::RectangleShape r(sf::Vector2f(len, th));
    r.setOrigin(0, th / 2);
    r.setPosition(a);
    r.setRotation(std::atan2(d.y, d.x) * 180 / 3.14159265f);
    r.setFillColor(c);
    w.draw(r);
}

void arrow(sf::RenderTarget& w, sf::Vector2f a, sf::Vector2f b, sf::Color c) {
    sf::Vector2f d = b - a;
    float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 4) return;
    sf::Vector2f u = d / len, n(-u.y, u.x);
    line(w, a, b - u * 10.f, c, 4);
    sf::ConvexShape h(3);
    h.setPoint(0, b);
    h.setPoint(1, b - u * 14.f + n * 7.f);
    h.setPoint(2, b - u * 14.f - n * 7.f);
    h.setFillColor(c);
    w.draw(h);
}

void circle(sf::RenderTarget& w, float x, float y, float r, sf::Color c) {
    sf::CircleShape s(r);
    s.setOrigin(r, r);
    s.setPosition(x, y);
    s.setFillColor(c);
    w.draw(s);
}

void cloud(sf::RenderTarget& w, float x, float y) {
    sf::Color c(255, 255, 255, 220);
    circle(w, x, y, 22, c);
    circle(w, x + 25, y - 10, 28, c);
    circle(w, x + 52, y, 22, c);
}

// сохранить кадр окна в png (вызывать до display)
void screenshot(sf::RenderWindow& w, const char* file) {
    sf::Texture tex;
    tex.create(w.getSize().x, w.getSize().y);
    tex.update(w);
    tex.copyToImage().saveToFile(file);
}
