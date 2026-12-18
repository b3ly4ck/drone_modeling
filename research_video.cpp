// Макропроект: анимация исследования по шагам.
// 1. данные полетов  2. подбор CdS золотым сечением, eta и Pc - МНК
// 3. проверка на полетах вне обучения  4. расход на км и оптимальная скорость
// Пробел - пауза, R - сначала, Esc - выход.
// Запуск: research_video.exe            - окно
//         research_video.exe <папка>    - записать кадры png (30 в секунду)
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "fit.hpp"
#include "draw.hpp"

const int W = 1280, H = 720;
const double FPS = 30;

// время начала этапов, с
const double T_DATA = 0, T_FIT = 6, T_TEST = 25, T_OPT = 34, T_END = 56;

const sf::Color GRAY(120, 120, 120), LIGHT(225, 225, 225), ORANGE(230, 120, 20);
const double PAYLOADS[3] = {0, 0.25, 0.5};
const sf::Color COLORS[3] = {sf::Color(31, 119, 180), sf::Color(44, 160, 44), sf::Color(214, 39, 40)};

int payload_index(double mp) { return mp < 0.1 ? 0 : (mp < 0.4 ? 1 : 2); }

sf::Color alpha(sf::Color c, double a) { return sf::Color(c.r, c.g, c.b, sf::Uint8(255 * std::min(1.0, std::max(0.0, a)))); }

// прямоугольник графика на экране и диапазоны осей
struct Plot {
    float x0, y0, x1, y1;
    double xmin, xmax, ymin, ymax;
    sf::Vector2f at(double x, double y) const {
        return {x0 + float((x - xmin) / (xmax - xmin)) * (x1 - x0),
                y1 - float((y - ymin) / (ymax - ymin)) * (y1 - y0)};
    }
};

void axes(sf::RenderTarget& w, const Plot& p, double xstep, double ystep,
          const std::string& xlabel, const std::string& ylabel, int fs = 16) {
    char buf[32];
    for (double x = p.xmin; x <= p.xmax + 1e-9; x += xstep) {
        sf::Vector2f a = p.at(x, p.ymin);
        line(w, {a.x, p.y0}, {a.x, p.y1}, LIGHT, 1);
        snprintf(buf, sizeof buf, xstep < 0.1 ? "%.2f" : "%g", x);
        text(w, buf, a.x - 4 * strlen(buf), p.y1 + 6, fs, GRAY);
    }
    for (double y = p.ymin; y <= p.ymax + 1e-9; y += ystep) {
        sf::Vector2f a = p.at(p.xmin, y);
        line(w, {p.x0, a.y}, {p.x1, a.y}, LIGHT, 1);
        snprintf(buf, sizeof buf, "%g", y);
        text(w, buf, p.x0 - 10 - 9 * strlen(buf), a.y - 10, fs, GRAY);
    }
    line(w, {p.x0, p.y1}, {p.x1, p.y1}, sf::Color::Black, 2);
    line(w, {p.x0, p.y0}, {p.x0, p.y1}, sf::Color::Black, 2);
    text(w, xlabel, (p.x0 + p.x1) / 2 - 5 * xlabel.size() / 2, p.y1 + 30, fs + 2);
    text(w, ylabel, p.x0, p.y0 - 32, fs + 2);
}

// кривая y(x) на [xa, xb], до доли frac; точки вне графика пропускаются
template <class F>
void curve(sf::RenderTarget& w, const Plot& p, F f, double xa, double xb, sf::Color c,
           float th = 3, double frac = 1) {
    int n = 200;
    sf::Vector2f prev;
    bool have = false;
    for (int i = 0; i <= n * frac; i++) {
        double x = xa + (xb - xa) * i / n;
        double y = f(x);
        if (y < p.ymin || y > p.ymax) { have = false; continue; }
        sf::Vector2f q = p.at(x, y);
        if (have) line(w, prev, q, c, th);
        prev = q;
        have = true;
    }
}

void dot(sf::RenderTarget& w, sf::Vector2f q, float r, sf::Color fill, sf::Color outline = sf::Color::Transparent) {
    sf::CircleShape s(r);
    s.setOrigin(r, r);
    s.setPosition(q);
    s.setFillColor(fill);
    s.setOutlineColor(outline);
    s.setOutlineThickness(outline.a ? 1.5f : 0);
    w.draw(s);
}

void legend(sf::RenderTarget& w, float x, float y, bool with250) {
    for (int k = 0; k < 3; k++) {
        if (k == 1 && !with250) continue;
        dot(w, {x + 8, y + 12}, 6, COLORS[k]);
        char buf[32];
        snprintf(buf, sizeof buf, "груз %d г", int(PAYLOADS[k] * 1000));
        text(w, buf, x + 22, y, 17);
        y += 26;
    }
}

struct Study {
    std::vector<Segment> data, train;
    std::vector<double> gfit;   // шаги золотого сечения по CdS: a, b, x1, x2
    std::vector<double> gopt;   // шаги золотого сечения по скорости (груз 0)
    Fit best;
    double err[3];              // ошибки: train, test_V12, test_m250
    double vopt[3], emin[3];
    std::vector<double> rmse;   // ошибка модели при CdS = 0 ... 0.3 (201 точка)
};

// номер шага анимации: первые slow шагов по dt_slow, остальные быстро за t_fast
int step_at(double u, int n, int slow, double dt_slow, double t_fast) {
    if (u < 0) return 0;
    if (u < slow * dt_slow) return std::min(n - 1, int(u / dt_slow));
    return std::min(n - 1, slow + int((u - slow * dt_slow) / t_fast * (n - slow)));
}

void frame(sf::RenderTarget& w, const Study& s, double t) {
    w.clear(sf::Color(252, 252, 250));
    char buf[160];
    Plot pp{110, 110, 760, 620, 0, 18, 300, 800};       // мощность от скорости
    Plot pe{110, 110, 760, 620, 2, 20, 8, 30};          // расход на км
    Plot pr{870, 120, 1230, 360, 0, 0.3, 25, 55};       // ошибка от CdS

    // ----- этапы 1-3: мощность от скорости -----
    if (t < T_OPT) {
        const char* title = t < T_FIT ? "1. Данные: реальные полеты квадрокоптера (CMU, 2021)"
                          : t < T_TEST ? "2. Подбор параметров модели по данным"
                                       : "3. Проверка на полетах, которых модель не видела";
        text(w, title, 40, 22, 28);
        axes(w, pp, 2, 100, "скорость V, м/с", "мощность P, Вт");

        // точки обучения появляются за первые 4 с
        int shown = int(s.train.size() * std::min(1.0, (t - T_DATA) / 4));
        for (int i = 0; i < shown; i++) {
            const Segment& x = s.train[i];
            dot(w, pp.at(x.V, x.P), 4, alpha(COLORS[payload_index(x.payload)], 0.45));
        }
        // проверочные точки - кружки без заливки
        if (t >= T_TEST) {
            double a = std::min(1.0, (t - T_TEST) / 1.5);
            for (const Segment& x : s.data)
                if (x.split != "train")
                    dot(w, pp.at(x.V, x.P), 4.5, sf::Color::Transparent, alpha(COLORS[payload_index(x.payload)], a));
        }
        legend(w, 590, 540, t >= T_TEST);

        if (t < T_FIT) {
            snprintf(buf, sizeof buf, "%zu участков крейсерского полета", s.data.size());
            text(w, buf, 840, 140, 20);
            snprintf(buf, sizeof buf, "для обучения: %zu", s.train.size());
            text(w, buf, 840, 180, 20);
            text(w, "груз 0 и 500 г, скорость 4-10 м/с", 840, 210, 18, GRAY);
            text(w, "точка = средняя мощность", 840, 260, 18, GRAY);
            text(w, "на одном участке полета", 840, 285, 18, GRAY);
            text(w, "Модель:", 840, 350, 20);
            text(w, "P = (k T v_i + D V) / eta + Pc", 840, 382, 18);
            text(w, "v_i - метод Ньютона", 840, 410, 18, GRAY);
            text(w, "неизвестны: CdS, eta, Pc", 840, 450, 20);
            return;
        }

        // текущий шаг золотого сечения по CdS
        int n = s.gfit.size() / 4;
        int k = t < T_TEST ? step_at(t - T_FIT, n + 1, 10, 1.3, 4.5) : n;
        double a, b, x1 = 0, x2 = 0;
        if (k < n) { a = s.gfit[4 * k]; b = s.gfit[4 * k + 1]; x1 = s.gfit[4 * k + 2]; x2 = s.gfit[4 * k + 3]; }
        else { a = b = s.best.cds; }
        Fit f = k < n ? fit_line(s.train, (a + b) / 2) : s.best;

        for (int j = 0; j < 3; j++) {
            if (j == 1 && t < T_TEST) continue;
            double frac = j == 1 ? std::min(1.0, (t - T_TEST - 1.5) / 1.5) : 1;
            if (frac > 0)
                curve(w, pp, [&](double V) { return model_P(f, V, m + PAYLOADS[j]); }, 0.5, 18, COLORS[j], 3.5, frac);
        }

        // справа: ошибка модели от CdS и интервал золотого сечения
        axes(w, pr, 0.1, 10, "CdS, м^2", "ошибка (RMSE), Вт", 15);
        sf::Vector2f pa = pr.at(a, pr.ymin), pb = pr.at(b, pr.ymax);
        if (k < n) {
            sf::RectangleShape band({std::max(2.f, pb.x - pa.x), pr.y1 - pr.y0});
            band.setPosition(pa.x, pr.y0);
            band.setFillColor(sf::Color(230, 120, 20, 45));
            w.draw(band);
        }
        curve(w, pr, [&](double c) { return s.rmse[int(c / 0.3 * 200 + 0.5)]; }, 0, 0.3, sf::Color(60, 60, 60), 2);
        if (k < n)
            for (double x : {x1, x2}) dot(w, pr.at(x, fit_line(s.train, x).rmse), 5, ORANGE);
        else
            dot(w, pr.at(s.best.cds, s.best.rmse), 6, ORANGE);

        if (t < T_TEST) {
            snprintf(buf, sizeof buf, "золотое сечение, шаг %d из %d", std::min(k + 1, n), n);
            text(w, buf, 840, 420, 19);
            snprintf(buf, sizeof buf, "CdS в [%.4f; %.4f]", a, b);
            text(w, buf, 840, 450, 19, ORANGE);
            text(w, "при каждом CdS: eta и Pc - МНК", 840, 485, 17, GRAY);
        } else {
            text(w, "ошибка на полетах вне обучения:", 840, 420, 19);
            snprintf(buf, sizeof buf, "обучение       %.1f %%", s.err[0]);
            text(w, buf, 840, 452, 19);
            snprintf(buf, sizeof buf, "12 м/с         %.1f %%", s.err[1]);
            text(w, buf, 840, 480, 19, t > T_TEST + 2 ? sf::Color::Black : LIGHT);
            snprintf(buf, sizeof buf, "груз 250 г     %.1f %%", s.err[2]);
            text(w, buf, 840, 508, 19, t > T_TEST + 3.5 ? sf::Color::Black : LIGHT);
            text(w, "кружки - полеты вне обучения", 840, 545, 17, GRAY);
        }
        snprintf(buf, sizeof buf, "CdS = %.4f  eta = %.3f", f.cds, f.eta);
        text(w, buf, 840, 590, 19);
        snprintf(buf, sizeof buf, "Pc = %.1f Вт  RMSE = %.1f Вт", f.pc, f.rmse);
        text(w, buf, 840, 618, 19);
        return;
    }

    // ----- этап 4: расход на км и оптимальная скорость -----
    text(w, "4. Расход энергии на 1 км и оптимальная скорость", 40, 22, 28);
    axes(w, pe, 2, 2, "скорость V, м/с", "расход e = P / V, Вт*ч/км");
    double u = t - T_OPT;
    auto e = [&](double V, int j) { return model_P(s.best, V, m + PAYLOADS[j]) / V / 3.6; };
    for (int j = 0; j < 3; j++)
        curve(w, pe, [&](double V) { return e(V, j); }, 2, 20, alpha(COLORS[j], j == 0 || u > 14 ? 1 : 0.25),
              3.5, std::min(1.0, u / 2));
    legend(w, 600, 130, true);

    text(w, "медленно: долго висит в воздухе", 840, 120, 18, GRAY);
    text(w, "быстро: растет сопротивление", 840, 146, 18, GRAY);

    // золотое сечение по скорости для груза 0
    int n = s.gopt.size() / 4;
    int k = step_at(u - 3, n + 1, 8, 1.0, 3);
    if (u > 3) {
        if (k < n) {
            double a = s.gopt[4 * k], b = s.gopt[4 * k + 1];
            sf::Vector2f pa = pe.at(std::max(a, pe.xmin), pe.ymin), pb = pe.at(std::min(b, pe.xmax), pe.ymin);
            line(w, {pa.x, pa.y - 6}, {pb.x, pb.y - 6}, ORANGE, 8);
            for (int q = 2; q < 4; q++) {
                double x = s.gopt[4 * k + q];
                if (x >= pe.xmin && x <= pe.xmax) dot(w, pe.at(x, e(x, 0)), 6, ORANGE);
            }
            text(w, "золотое сечение (груз 0 г):", 840, 210, 19);
            snprintf(buf, sizeof buf, "шаг %d, V в [%.2f; %.2f]", k + 1, a, b);
            text(w, buf, 840, 240, 19, ORANGE);
            text(w, "полоса внизу - где ищем минимум", 840, 270, 17, GRAY);
        } else {
            text(w, "золотое сечение (груз 0 г):", 840, 210, 19);
            snprintf(buf, sizeof buf, "%d шагов, V = %.2f м/с", n, s.vopt[0]);
            text(w, buf, 840, 240, 19, ORANGE);
        }
    }
    // минимумы и ответ
    if (u > 14) {
        text(w, "груз   скорость   расход   дальность", 840, 310, 17, GRAY);
        for (int j = 0; j < 3; j++) {
            if (u < 14 + j * 0.8) continue;
            sf::Vector2f q = pe.at(s.vopt[j], s.emin[j]);
            dot(w, q, 7, COLORS[j]);
            snprintf(buf, sizeof buf, "%3d г  %5.1f м/с  %5.1f   %4.1f км", int(PAYLOADS[j] * 1000), s.vopt[j],
                     s.emin[j], 80 / s.emin[j]);
            text(w, buf, 840, 338 + j * 28, 18, COLORS[j]);
        }
        text(w, "дальность: 80 Вт*ч (батарея 100,", 840, 430, 16, GRAY);
        text(w, "20 % в резерве)", 840, 450, 16, GRAY);
    }
    if (u > 17) {
        text(w, "Ответ:", 840, 510, 24);
        snprintf(buf, sizeof buf, "лететь %.1f-%.1f м/с,", s.vopt[0], s.vopt[2]);
        text(w, buf, 840, 545, 22);
        text(w, "с грузом - быстрее", 840, 575, 22);
    }
}

int main(int argc, char** argv) {
    if (!font.loadFromFile("C:/Windows/Fonts/consola.ttf")) {
        printf("font not found\n");
        return 1;
    }
    Study s;
    s.data = load("data/segments.csv");
    s.train = select(s.data, "train");
    // перемешаем точки, чтобы они появлялись вразброс
    for (size_t i = 0; i < s.train.size(); i++) std::swap(s.train[i], s.train[(i * 7919) % s.train.size()]);

    double cds = golden([&](double c) { return fit_line(s.train, c).rmse; }, 0.0, 0.3, &s.gfit);
    s.best = fit_line(s.train, cds);
    for (int i = 0; i <= 200; i++) s.rmse.push_back(fit_line(s.train, 0.3 * i / 200).rmse);
    s.err[0] = mean_error(s.best, s.train);
    s.err[1] = mean_error(s.best, select(s.data, "test_V12"));
    s.err[2] = mean_error(s.best, select(s.data, "test_m250"));
    for (int j = 0; j < 3; j++) {
        auto e = [&](double V) { return model_P(s.best, V, m + PAYLOADS[j]) / V / 3.6; };
        s.vopt[j] = golden(e, 0.5, 30, j == 0 ? &s.gopt : nullptr);
        s.emin[j] = e(s.vopt[j]);
    }
    printf("CdS = %.4f, eta = %.3f, Pc = %.1f; V_opt = %.2f / %.2f / %.2f m/s\n", s.best.cds, s.best.eta,
           s.best.pc, s.vopt[0], s.vopt[1], s.vopt[2]);

    sf::ContextSettings cs;
    cs.antialiasingLevel = 4;
    sf::RenderTexture rt;
    rt.create(W, H, cs);

    if (argc > 1) {   // запись кадров
        int frames = int(T_END * FPS);
        for (int i = 0; i < frames; i++) {
            frame(rt, s, i / FPS);
            rt.display();
            char name[512];
            snprintf(name, sizeof name, "%s/frame_%04d.png", argv[1], i);
            if (!rt.getTexture().copyToImage().saveToFile(name)) {
                printf("cannot write %s\n", name);
                return 1;
            }
        }
        printf("written %d frames to %s\n", frames, argv[1]);
        return 0;
    }

    sf::RenderWindow w(sf::VideoMode(W, H), "drone research", sf::Style::Close, cs);
    w.setFramerateLimit(60);
    double t = 0;
    bool pause = false;
    sf::Clock clock;
    while (w.isOpen()) {
        sf::Event ev;
        while (w.pollEvent(ev)) {
            if (ev.type == sf::Event::Closed) w.close();
            if (ev.type == sf::Event::KeyPressed) {
                if (ev.key.code == sf::Keyboard::Escape) w.close();
                if (ev.key.code == sf::Keyboard::Space) pause = !pause;
                if (ev.key.code == sf::Keyboard::R) t = 0;
            }
        }
        double dt = clock.restart().asSeconds();
        if (!pause) t = std::min(t + dt, T_END);
        frame(rt, s, t);
        rt.display();
        w.clear();
        w.draw(sf::Sprite(rt.getTexture()));
        w.display();
    }
    return 0;
}
