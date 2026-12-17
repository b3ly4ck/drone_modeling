# Графики по результатам research.exe (папка results)
import numpy as np
import matplotlib.pyplot as plt

R = "results/"
pred = np.genfromtxt(R + "predictions.csv", delimiter=",", names=True, dtype=None, encoding="utf-8")
cur = np.genfromtxt(R + "curves.csv", delimiter=",", names=True)
opt = np.genfromtxt(R + "optimum.csv", delimiter=",", names=True)
nw = np.genfromtxt(R + "newton.csv", delimiter=",", names=True)
gs = np.genfromtxt(R + "golden.csv", delimiter=",", names=True)

colors = {0.0: "tab:blue", 0.25: "tab:green", 0.5: "tab:red"}

# 1. данные и модель
plt.figure(figsize=(8, 5))
for split, marker, label in [("train", "o", "обучение"), ("test_V12", "^", "тест 12 м/с"),
                             ("test_m250", "s", "тест 250 г")]:
    for mp, c in colors.items():
        s = pred[(pred["split"] == split) & np.isclose(pred["payload"], mp)]
        if len(s):
            plt.scatter(s["V"], s["P"], s=14, marker=marker, color=c, alpha=0.45,
                        label=f"{label}, {int(mp * 1000)} г")
for k, (mp, c) in enumerate(colors.items()):
    plt.plot(cur["V"], cur[f"P{int(mp * 1000)}"], color=c, lw=2.5)
plt.xlim(0, 18)
plt.ylim(300, 800)
plt.xlabel("скорость относительно воздуха V, м/с")
plt.ylabel("мощность P, Вт")
plt.title("Реальные полеты (точки) и модель (линии)")
plt.grid(alpha=0.3)
plt.legend(fontsize=8, ncol=2)
plt.tight_layout()
plt.savefig(R + "fig1_data_model.png", dpi=150)

# 2. расход на км и оптимум
plt.figure(figsize=(8, 5))
for row in opt:
    mp = round(float(row["payload"]), 2)
    plt.plot(cur["V"], cur[f"e{int(mp * 1000)}"], color=colors[mp], lw=2.5,
             label=f"груз {int(mp * 1000)} г: оптимум {row['V_mr']:.1f} м/с")
    plt.plot(row["V_mr"], row["e_min"], "o", color=colors[mp], ms=8)
plt.ylim(8, 30)
plt.xlim(2, 20)
plt.xlabel("скорость V, м/с")
plt.ylabel("расход энергии, Вт·ч/км")
plt.title("Расход энергии на 1 км: минимум при 13-14 м/с")
plt.grid(alpha=0.3)
plt.legend()
plt.tight_layout()
plt.savefig(R + "fig2_optimum.png", dpi=150)

# 3. сходимость
fig, ax = plt.subplots(1, 2, figsize=(11, 4.5))
e = nw["error"][nw["error"] > 0]
ax[0].semilogy(np.arange(len(e)), e, "o-")
ax[0].set_xticks(range(len(e)))
ax[0].set_xlabel("итерация k")
ax[0].set_ylabel("|v_k - v*|, м/с")
ax[0].set_title("Метод Ньютона: квадратичная сходимость")
ax[0].grid(alpha=0.3)
ax[1].semilogy(gs["step"], gs["width"], "-")
ax[1].set_xlabel("шаг")
ax[1].set_ylabel("длина интервала, м/с")
ax[1].set_title("Золотое сечение: интервал / 1.618 за шаг")
ax[1].grid(alpha=0.3)
plt.tight_layout()
plt.savefig(R + "fig3_convergence.png", dpi=150)
print("saved fig1..fig3 to results/")
