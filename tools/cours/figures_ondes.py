"""Figures du cours « Les ondes par la simulation » : trace les CSV de figdata_ondes (vraies exécutions des solveurs du projet) dans img-ondes/."""
import csv
import math
import os

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, "data-ondes")
IMG = os.path.join(HERE, "img-ondes")
os.makedirs(IMG, exist_ok=True)

NAVY, TEAL, ORANGE, RED, PURPLE, GREEN, GREY, BLUE = "#1F3A5F", "#0F8B8D", "#E07A1F", "#C0392B", "#7B4B94", "#3C8D5A", "#6B7280", "#2E6DA4"

plt.rcParams.update({
    "font.family": ["Calibri", "DejaVu Sans"],
    "font.size": 11,
    "axes.edgecolor": "#9AA3AE",
    "axes.labelcolor": "#222B36",
    "axes.titleweight": "bold",
    "axes.titlesize": 12,
    "axes.grid": True,
    "grid.color": "#E4E8EC",
    "grid.linewidth": 0.8,
    "legend.frameon": False,
    "savefig.dpi": 200,
    "savefig.bbox": "tight",
    "figure.facecolor": "white",
})


def read(name):
    with open(os.path.join(DATA, name), newline="") as f:
        rows = list(csv.DictReader(f))
    out = {}
    for k in rows[0]:
        try:
            out[k] = np.array([float(r[k]) for r in rows])
        except ValueError:
            out[k] = np.array([r[k] for r in rows])
    return out


def comma(s):
    return s.replace(".", ",")


def save(fig, name):
    fig.savefig(os.path.join(IMG, name))
    plt.close(fig)
    print("écrit", name)


# ---------------------------------------------------------------- d'Alembert : la bosse se coupe en deux et se réfléchit (inversée)
d = read("dalembert.csv")
fig, ax = plt.subplots(figsize=(6.6, 4.2))
cols = [k for k in d if k != "x"]
for i, k in enumerate(cols):
    off = -i * 0.75
    ax.fill_between(d["x"], off, off + d[k], color=TEAL, alpha=0.25)
    ax.plot(d["x"], off + d[k], color=TEAL, lw=1.8)
    ax.axhline(off, color="#C9D0D8", lw=0.8)
    ax.text(2.04, off + 0.05, comma("t = " + k[1:] + " s"), fontsize=10, color=NAVY, va="bottom")
ax.axvline(0, color=ORANGE, lw=3)
ax.axvline(2, color=ORANGE, lw=3)
ax.set_xlim(-0.02, 2.5)
ax.set_yticks([])
ax.set_xlabel("position x (m) : deux murs fixes en 0 et 2 m (traits orange)")
ax.set_title("Une bosse lâchée se coupe en deux ; sur un mur fixe elle revient inversée")
ax.grid(False)
save(fig, "fig_dalembert.png")

# ---------------------------------------------------------------- ordre 2 du schéma
d = read("order2.csv")
slope = np.polyfit(np.log(d["cells"][1:]), np.log(d["error"][1:]), 1)[0]
fig, ax = plt.subplots(figsize=(5.8, 3.8))
ax.loglog(d["cells"], d["error"], "o-", color=TEAL, lw=2, ms=6, label=comma(f"calcul (pente {slope:.2f})"))
ref = d["error"][1] * (d["cells"][1] / d["cells"]) ** 2
ax.loglog(d["cells"], ref, "--", color=GREY, lw=1.5, label="pente −2 (ordre 2)")
ax.set_xlabel("nombre de cases (plus il est grand, plus la grille est fine)")
ax.set_ylabel("erreur maximale")
ax.set_title("Diviser la case par 2 divise l'erreur par 4")
ax.legend()
save(fig, "fig_ordre2.png")
print("pente ordre 2 :", round(slope, 3))

# ---------------------------------------------------------------- corde pincée au tiers : spectre
s = read("string_spectrum.csv")
p = read("string_peaks.csv")
fig, ax = plt.subplots(figsize=(6.8, 3.8))
ax.fill_between(s["f"], 1e-9, np.maximum(s["amp"], 1e-9), color=TEAL, alpha=0.3)
ax.semilogy(s["f"], np.maximum(s["amp"], 1e-9), color=TEAL, lw=1.4)
for n in range(1, 10):
    absent = p["amp_rel"][n - 1] < 1e-4
    ax.axvline(n, color=RED if absent else GREY, lw=1.0, ls="--" if absent else ":")
    ax.text(n, 1.6, f"{n}" + ("\nabsent" if absent else ""), ha="center", va="bottom", fontsize=9, color=RED if absent else NAVY)
ax.set_ylim(1e-5, 8)
ax.set_xlim(0, 9.5)
ax.set_xlabel("fréquence (Hz) ; les traits sont les harmoniques n f₁ de la corde continue")
ax.set_ylabel("amplitude relative (échelle log)")
ax.set_title("Corde pincée au tiers : les harmoniques 3, 6 et 9 manquent")
save(fig, "fig_spectre_corde.png")

# ---------------------------------------------------------------- dispersion de la chaîne de masses
N = 47
n = np.arange(1, N + 1)
t = n * np.pi / (2 * (N + 1))
fig, ax = plt.subplots(figsize=(5.8, 3.8))
ax.plot(n / (N + 1), np.sin(t) / t, color=NAVY, lw=2, label="chaîne de 47 masses : sin(t)/t")
meas = [(int(a), b / c) for a, b, c in zip(p["n"], p["f_measured"], p["f_continuum"]) if p["amp_rel"][int(a) - 1] > 1e-4]
ax.plot([m[0] / (N + 1) for m in meas], [m[1] for m in meas], "o", color=ORANGE, ms=7, label="fréquences lues dans le spectre")
ax.axhline(1.0, color=GREY, ls="--", lw=1.2, label="corde continue (harmoniques entiers)")
ax.set_xlabel("n / (N + 1) : numéro de l'harmonique rapporté au nombre de masses")
ax.set_ylabel("fréquence / fréquence de la corde continue")
ax.set_title("Une corde faite de masses est un peu trop grave aux harmoniques élevés")
ax.legend(loc="lower left")
save(fig, "fig_dispersion_chaine.png")

# ---------------------------------------------------------------- vitesse de phase de la grille
f = read("phase_formula.csv")
m = read("phase_measured.csv")
fig, ax = plt.subplots(figsize=(6.4, 4.0))
for key, color, lab in [("c0.2", PURPLE, "C = 0,2"), ("c0.5", TEAL, "C = 0,5"), ("c0.9", ORANGE, "C = 0,9"), ("c1.0", GREEN, "C = 1")]:
    ax.semilogx(f["points_per_wavelength"], f[key], color=color, lw=2, label=lab)
ax.semilogx(m["points_per_wavelength"], m["measured"], "o", color=NAVY, ms=6, label="mesuré (C = 0,5)")
ax.set_xlabel("cases par longueur d'onde (échelle log)")
ax.set_ylabel("vitesse de phase / c")
ax.set_ylim(0.8, 1.01)
ax.set_xticks([4, 6, 10, 20, 40, 60])
ax.set_xticklabels(["4", "6", "10", "20", "40", "60"])
ax.minorticks_off()
ax.set_title("La grille ralentit les ondes courtes, sauf à C = 1")
ax.legend(loc="lower right")
save(fig, "fig_vitesse_phase.png")

# ---------------------------------------------------------------- anisotropie 2D
a = read("anisotropy.csv")
th = np.radians(np.concatenate([a["theta_deg"], 180 - a["theta_deg"][::-1][1:], 180 + a["theta_deg"][1:], 360 - a["theta_deg"][::-1][1:]]))
fig = plt.figure(figsize=(4.8, 4.8))
ax = fig.add_subplot(111, projection="polar")
for key, color, lab in [("x0.5", TEAL, "12,6 cases par λ"), ("x1.0", ORANGE, "6,3 cases par λ"), ("x1.5", PURPLE, "4,2 cases par λ")]:
    v = a[key]
    full = np.concatenate([v, v[::-1][1:], v[1:], v[::-1][1:]])
    ax.plot(th, full, color=color, lw=2, label=lab)
ax.set_rmin(0.9)
ax.set_rmax(1.0)
ax.set_rticks([0.92, 0.96, 1.0])
ax.set_title("Vitesse de phase / c selon la direction (C = 0,6)", fontsize=11, pad=14)
ax.legend(loc="lower left", bbox_to_anchor=(0.9, -0.12), fontsize=9)
save(fig, "fig_anisotropie.png")

# ---------------------------------------------------------------- rides : amplitude en fonction de la distance
r = read("ripples.csv")
fig, ax = plt.subplots(figsize=(6.0, 3.8))
ax.plot(r["r"], r["amplitude"], "o", color=TEAL, ms=5, label="calcul (source ponctuelle)")
ax.plot(r["r"], r["hankel"], "-", color=NAVY, lw=2, label="|H₀(k r)| : solution exacte")
ax.plot(r["r"], r["inv_sqrt"], "--", color=ORANGE, lw=1.6, label="1 / √r")
ax.set_xlabel("distance r à la source (m)")
ax.set_ylabel("amplitude des rides")
ax.set_title("Les rides s'affaiblissent comme 1/√r")
ax.legend()
save(fig, "fig_rides.png")

# ---------------------------------------------------------------- Snell : continu et grille
sn = read("snell.csv")
fig, ax = plt.subplots(figsize=(5.8, 3.9))
ax.plot(sn["theta1_deg"], sn["continuum"], color=GREY, lw=2, ls="--", label="Snell-Descartes du continu")
ax.plot(sn["theta1_deg"], sn["grid"], color=NAVY, lw=2, label="loi de la grille (vitesse de groupe)")
ax.plot([20, 40], [15.32, 28.25], "o", color=ORANGE, ms=8, label="mesuré avec le logiciel (paquet d'ondes)")
ax.set_xlabel("angle d'incidence θ₁ (°)")
ax.set_ylabel("angle du faisceau transmis θ₂ (°)")
ax.set_title("Passage vers un milieu 1,43 fois plus lent (10 cases par λ)")
ax.legend(loc="upper left", fontsize=9.5)
save(fig, "fig_snell.png")

# ---------------------------------------------------------------- Young : fente simple et deux fentes sur un arc de 22 m
fig, axs = plt.subplots(1, 2, figsize=(8.4, 3.5), sharey=True)
for ax, name, title in [(axs[0], "young1.csv", "une fente (b = 2 m)"), (axs[1], "young2.csv", "deux fentes (b = 2 m, a = 4 m)")]:
    y = read(name)
    m = (y["sin_theta"] > -0.8) & (y["sin_theta"] < 0.8)
    x = y["sin_theta"][m]
    ax.plot(x, y["fraunhofer"][m] if name == "young1.csv" else y["fraunhofer"][m], color=BLUE, lw=1.6, label="Fraunhofer (théorie du manuel)")
    ax.plot(x, y["grid_rs"][m], color=ORANGE, lw=1.6, ls="--", label="intégrale avec la phase de la grille")
    ax.plot(x, y["measured"][m], color=GREEN, lw=2.2, label="mesure sur la grille")
    ax.set_xlabel("sin θ")
    ax.set_title(title, fontsize=11)
axs[0].set_ylabel("intensité / maximum")
axs[0].legend(loc="upper center", fontsize=8.5, bbox_to_anchor=(1.05, -0.22), ncol=3)
fig.suptitle("Intensité sur un arc de 22 m derrière l'écran (λ = 1 m, 10 cases par λ)", fontsize=12, fontweight="bold", y=1.02)
save(fig, "fig_young.png")

# ---------------------------------------------------------------- Young : facteur de fente et facteur d'interférences
s_ = np.linspace(-0.9, 0.9, 1801)
b, a_, lam = 2.0, 4.0, 1.0
sinc2 = np.sinc(b * s_ / lam) ** 2
cos2 = np.cos(np.pi * a_ * s_ / lam) ** 2
fig, ax = plt.subplots(figsize=(6.6, 3.6))
ax.plot(s_, sinc2, color=BLUE, lw=1.8, label="une fente : sinc²(π b sin θ / λ)")
ax.plot(s_, cos2, color=ORANGE, lw=1.0, alpha=0.8, label="interférences : cos²(π a sin θ / λ)")
ax.plot(s_, sinc2 * cos2, color=GREEN, lw=2.4, label="produit : ce que l'on voit")
ax.set_xlabel("sin θ")
ax.set_ylabel("intensité / maximum")
ax.set_title("Deux fentes : des franges sous la tache d'une fente")
ax.legend(loc="upper center", bbox_to_anchor=(0.5, -0.2), ncol=1, fontsize=9)
save(fig, "fig_young_facteurs.png")

# ---------------------------------------------------------------- tuyau : spectre
sp = read("pipe_spectrum.csv")
L, c = 0.3, 343.0
a_p = 0.03
fig, ax = plt.subplots(figsize=(6.8, 3.8))
mm = sp["f"] > 100
ax.semilogy(sp["f"][mm], np.maximum(sp["amp"][mm], 1e-6), color=TEAL, lw=1.4, label="calcul (impulsion, micro au fond)")
ideal = [(2 * n - 1) * c / (4 * L) for n in range(1, 9)]
dd = read("pipe_delta.csv")
corr = [(2 * n - 1) * c / (4 * (L + dl * a_p)) for n, dl in zip(range(1, 9), dd["exact"])]
for i, (fi, fc) in enumerate(zip(ideal, corr)):
    ax.axvline(fi, color=BLUE, lw=1.0, alpha=0.7, label="formule c/4L sans correction" if i == 0 else None)
    ax.axvline(fc, color=ORANGE, lw=1.0, alpha=0.9, label="avec la correction d'extrémité exacte" if i == 0 else None)
ax.set_xlim(100, 4500)
ax.set_ylim(1e-5, 3)
ax.set_xlabel("fréquence (Hz)")
ax.set_ylabel("amplitude relative (échelle log)")
ax.set_title("Un tuyau bouché de 30 cm : seulement les harmoniques impairs")
ax.legend(loc="upper right", fontsize=9)
save(fig, "fig_tuyau_spectre.png")

# ---------------------------------------------------------------- correction d'extrémité
cv = read("pipe_curve.csv")
fig, ax = plt.subplots(figsize=(6.2, 3.9))
ax.plot(cv["ka"], cv["delta_over_a"], color=NAVY, lw=2, label="Levine-Schwinger exact (approximation d'Aarts 2026)")
ax.plot(dd["ka"], dd["delta6"], "s", color=ORANGE, ms=5, alpha=0.7, label="calcul, 6 cellules par rayon")
ax.plot(dd["ka"], dd["delta12"], "^", color=PURPLE, ms=5, alpha=0.7, label="calcul, 12 cellules par rayon")
ax.plot(dd["ka"], dd["extrapolated"], "o", color=GREEN, ms=7, label="extrapolation (l'erreur est d'ordre 1)")
ax.axhline(0.612701, color=GREY, ls=":", lw=1.2)
ax.text(3.8, 0.625, "0,612701", ha="right", fontsize=9, color=GREY)
ax.set_xlabel("ka = 2π a / λ (rayon rapporté à la longueur d'onde)")
ax.set_ylabel("correction d'extrémité δ / a")
ax.set_title("La bouche du tuyau « rallonge » le tuyau de 0,6 rayon")
ax.set_ylim(0.3, 0.75)
ax.legend(loc="upper right", fontsize=8.5)
save(fig, "fig_correction_extremite.png")

# ---------------------------------------------------------------- Doppler
dp = read("doppler.csv")
vv = np.linspace(0.0, 0.62, 200)
fig, ax = plt.subplots(figsize=(6.2, 3.9))
ax.plot(vv, 1 / (1 - vv), color=GREY, lw=1.6, ls="--", label="devant : f₀ / (1 − v/c)")
ax.plot(vv, 1 / (1 + vv), color=GREY, lw=1.6, ls="--", label="derrière : f₀ / (1 + v/c)")
for side, color, lab, mk in [("ahead", GREEN, "devant", "o"), ("behind", ORANGE, "derrière", "s")]:
    mask = dp["side"] == side
    ax.plot(dp["v"][mask], dp["grid"][mask], "-", color=color, lw=1.2, alpha=0.7)
    ax.plot(dp["v"][mask], dp["measured"][mask], mk, color=color, ms=7, label=f"mesuré {lab} (ondes planes)")
ax.set_xlabel("vitesse de la source / vitesse des ondes")
ax.set_ylabel("fréquence reçue (Hz), source à 1 Hz")
ax.set_title("Effet Doppler : devant plus aigu, derrière plus grave")
ax.legend(fontsize=9, loc="upper left")
save(fig, "fig_doppler.png")
