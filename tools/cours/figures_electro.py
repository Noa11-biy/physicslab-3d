"""Figures du cours « L'électrodynamique par la simulation » : trace les CSV de figdata_electro (vraies exécutions des solveurs du projet) dans img-electro/."""
import csv
import math
import os

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, "data-electro")
IMG = os.path.join(HERE, "img-electro")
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
        out[k] = np.array([float(r[k]) for r in rows])
    return out


def matrix(name):
    with open(os.path.join(DATA, name)) as f:
        lines = f.read().strip().split("\n")
    return np.array([[float(v) for v in ln.split(",")] for ln in lines[1:]])


def save(fig, name):
    fig.savefig(os.path.join(IMG, name))
    plt.close(fig)
    print(name)


# ------------------------------------------------------------------ chapitre 1
d = read("boris_energie.csv")
fig, ax = plt.subplots(1, 2, figsize=(9.4, 3.6))
ax[0].semilogy(d["periode"], d["euler"], color=ORANGE, label="Euler explicite (explose)")
ax[0].set_ylim(1e-15, 1e3)
ax[0].semilogy(d["periode"], d["rk4"], color=GREEN, label="RK4")
ax[0].semilogy(d["periode"], d["boris"], color=TEAL, label="Boris")
ax[0].set_xlabel("temps (périodes cyclotron)")
ax[0].set_ylabel("|écart relatif de l'énergie|")
ax[0].set_title("Énergie (20 pas par période)")
ax[0].legend(loc="center right")
ax[1].semilogy(d["periode"], d["err_rk4"], color=GREEN, label="RK4")
ax[1].semilogy(d["periode"], d["err_boris"], color=TEAL, label="Boris")
ax[1].set_xlabel("temps (périodes cyclotron)")
ax[1].set_ylabel("écart de position / rayon de Larmor")
ax[1].set_title("Position : Boris dérive en phase")
ax[1].set_ylim(1e-3, 5)
ax[1].legend(loc="lower right")
save(fig, "fig_boris_energie.png")

d = read("boris_ordre.csv")
fig, ax = plt.subplots(figsize=(5.4, 3.8))
ax.loglog(d["pas"], d["boris"], "o-", color=TEAL, label="Boris : pente −2")
ax.loglog(d["pas"][:5], d["rk4"][:5], "s-", color=GREEN, label="RK4 : pente −4")
ns = np.array([50.0, 1600.0])
ax.loglog(ns, d["boris"][0] * (ns / 50.0) ** -2, "--", color=GREY, lw=1)
ax.loglog(ns, d["rk4"][0] * (ns / 50.0) ** -4, "--", color=GREY, lw=1)
ax.set_xlabel("nombre de pas (Boris) ")
ax.set_ylabel("erreur de position")
ax.set_title("Ordre de convergence")
ax.legend()
save(fig, "fig_boris_ordre.png")

d = read("boris_helice.csv")
fig, ax = plt.subplots(figsize=(7.4, 3.2))
ax.plot(d["x_ex"], d["y_ex"], color=BLUE, lw=2.2, label="exacte")
ax.plot(d["x_b"], d["y_b"], "o", color=TEAL, ms=3.5, label="Boris (12 pas par période)")
ax.plot(d["x_e"], d["y_e"], "-", color=ORANGE, lw=1.2, label="Euler (12 pas par période)")
ax.set_xlabel("x / rayon de Larmor")
ax.set_ylabel("y / rayon de Larmor")
ax.set_title("Cycloïde : le cercle dérive sous E × B")
ax.set_xlim(d["x_ex"].min() - 1, d["x_ex"].max() + 1)
ax.set_ylim(d["y_ex"].min() - 1, d["y_ex"].max() + 1)
ax.set_aspect("equal")
ax.legend(loc="upper center", bbox_to_anchor=(0.5, -0.5), ncol=3, fontsize=9)
save(fig, "fig_boris_helice.png")

# ------------------------------------------------------------------ chapitre 2
d = read("bottle_orbit.csv")
fig, ax = plt.subplots(1, 2, figsize=(9.4, 3.5))
ax[0].plot(d["t_sur_Tb"], d["z_sur_L"], color=TEAL, lw=1.6, label="simulation")
ax[0].plot(d["t_sur_Tb"], d["zth"], "--", color=ORANGE, lw=1.3, label="prévision harmonique")
ax[0].set_xlabel("temps / période de rebond")
ax[0].set_ylabel("z / L")
ax[0].set_title("Rebond entre les miroirs (α = 60°, R = 2)")
ax[0].legend(loc="upper right", fontsize=9)
ax[1].plot(d["t_sur_Tb"], 100 * d["mu"], color=PURPLE, lw=1.0)
ax[1].set_xlabel("temps / période de rebond")
ax[1].set_ylabel("variation de μ (%)")
ax[1].set_title("Le moment magnétique reste constant")
save(fig, "fig_bouteille_orbite.png")

d = read("bottle_loss.csv")
fig, ax = plt.subplots(figsize=(5.6, 3.8))
rr = np.linspace(1.3, 8.2, 200)
ax.plot(rr, 1 - np.sqrt((rr - 1) / rr), color=BLUE, lw=2, label="théorie : 1 − √((R−1)/R)")
ax.plot(d["R"], d["perdue"], "o", color=ORANGE, label="simulation (200 particules par point)")
ax.set_xlabel("rapport de miroir R = B_max / B_min")
ax.set_ylabel("fraction de particules perdues")
ax.set_title("Cône de perte")
ax.legend()
save(fig, "fig_cone_perte.png")

d = read("bottle_profil.csv")
fig, ax = plt.subplots(figsize=(5.6, 3.6))
ax.plot(d["z_sur_L"], d["R2"], color=TEAL, label="R = 2")
ax.plot(d["z_sur_L"], d["R4"], color=ORANGE, label="R = 4")
ax.plot(d["z_sur_L"], d["R8"], color=PURPLE, label="R = 8")
ax.set_xlabel("z / L")
ax.set_ylabel("B(z) / B0")
ax.set_title("Profil du champ de la bouteille")
ax.legend()
save(fig, "fig_bouteille_profil.png")

# ------------------------------------------------------------------ chapitre 3
d = read("poisson_residu.csv")
fig, ax = plt.subplots(figsize=(6.4, 3.9))
ax.semilogy(d["iteration"], d["jacobi"], color=ORANGE, label="Jacobi")
ax.semilogy(d["iteration"], d["gs"], color="#C9A227", label="Gauss-Seidel")
ax.semilogy(d["iteration"], d["sor"], color=PURPLE, label="SOR optimal")
mg = d["mg"][d["iteration"] <= 40]
ax.semilogy(d["iteration"][d["iteration"] <= 40], mg, "o-", color=TEAL, ms=3.5, label="multigrille (1 cycle = 1 itération)")
ax.set_ylim(1e-14, 2)
ax.set_xlabel("itérations")
ax.set_ylabel("résidu relatif")
ax.set_title("Quatre façons de résoudre Poisson (grille 63 × 63)")
ax.legend(fontsize=9, loc="upper right")
save(fig, "fig_poisson_residu.png")

fig, ax = plt.subplots(1, 2, figsize=(9.6, 3.9))
for a, nm, ttl in zip(ax, ["poisson_dipole.csv", "poisson_condensateur.csv"], ["Dipôle (deux fils de charges opposées)", "Condensateur plan"]):
    v = matrix(nm)
    n = v.shape[0]
    x = np.linspace(0, 1, n)
    lim = np.percentile(np.abs(v), 99.3)
    a.imshow(v, origin="lower", extent=[0, 1, 0, 1], cmap="RdBu_r", vmin=-lim, vmax=lim)
    a.contour(x, x, v, levels=np.linspace(-lim, lim, 15), colors="k", linewidths=0.5)
    gy, gx = np.gradient(v, x, x)
    sk = 9
    a.streamplot(x, x, -gx, -gy, color="#222B36", density=1.0, linewidth=0.5, arrowsize=0.7)
    a.set_title(ttl)
    a.set_xlabel("x / L")
    a.set_ylabel("y / L")
    a.grid(False)
save(fig, "fig_poisson_cartes.png")

d = read("poisson_ordre.csv")
fig, ax = plt.subplots(figsize=(5.2, 3.7))
h = 1.0 / (d["n"] + 1)
ax.loglog(h, d["erreur"], "o-", color=TEAL, label="erreur maximale")
ax.loglog(h, d["erreur"][0] * (h / h[0]) ** 2, "--", color=GREY, label="pente 2")
ax.set_xlabel("pas h / L")
ax.set_ylabel("erreur")
ax.set_title("Ordre 2 du schéma à 5 points")
ax.legend()
save(fig, "fig_poisson_ordre.png")

# ------------------------------------------------------------------ chapitre 4
d = read("rutherford.csv")
t = read("rutherford_traj.csv")
fig, ax = plt.subplots(1, 2, figsize=(9.6, 3.9))
bb = np.logspace(-1.1, 1.2, 200)
ax[0].semilogx(bb, 2 * np.degrees(np.arctan(1 / bb)), color=BLUE, lw=2, label="θ = 2 arctan(a/b)")
ax[0].semilogx(d["b_sur_a"], d["mesure"], "o", color=ORANGE, label="simulation")
ax[0].set_xlabel("paramètre d'impact b / a")
ax[0].set_ylabel("angle de déviation (°)")
ax[0].set_title("Diffusion de Rutherford (alpha sur or)")
ax[0].legend()
for ba, col in zip([0.25, 0.5, 1.0, 2.0], [PURPLE, RED, ORANGE, TEAL]):
    m = t["b_sur_a"] == ba
    ax[1].plot(t["x"][m], t["y"][m], color=col, lw=1.6, label=f"b = {ba:g} a")
ax[1].plot([0], [0], "o", color="k", ms=6)
ax[1].set_xlim(-12, 12)
ax[1].set_ylim(-4, 12)
ax[1].set_aspect("equal")
ax[1].set_xlabel("x / a")
ax[1].set_ylabel("y / a")
ax[1].set_title("Trajectoires relatives")
ax[1].legend(fontsize=9, loc="upper left")
save(fig, "fig_rutherford.png")

d = read("bohr.csv")
fig, ax = plt.subplots(1, 2, figsize=(9.4, 3.5))
ax[0].plot(d["tours"], d["rayon"], color=TEAL)
ax[0].set_xlabel("tours")
ax[0].set_ylabel("rayon / a0")
ax[0].set_title("Orbite circulaire du proton et de l'électron")
ax[0].ticklabel_format(useOffset=False)
ax[1].semilogy(d["tours"], d["derive_energie"], color=PURPLE)
ax[1].set_xlabel("tours")
ax[1].set_ylabel("|écart relatif de l'énergie|")
ax[1].set_title("Énergie conservée (Verlet)")
save(fig, "fig_bohr.png")

# ------------------------------------------------------------------ chapitre 5
d = read("helmholtz_axe.csv")
fig, ax = plt.subplots(figsize=(6.4, 3.9))
for k, col, lab in zip(["d06", "d08", "d10", "d12", "d15"], [PURPLE, TEAL, RED, ORANGE, BLUE], ["d = 0,6 R", "d = 0,8 R", "d = R (Helmholtz)", "d = 1,2 R", "d = 1,5 R"]):
    ax.plot(d["z_sur_R"], d[k] / d[k][len(d[k]) // 2], color=col, lw=2.4 if k == "d10" else 1.4, label=lab)
ax.set_ylim(0.6, 1.25)
ax.set_xlim(-1.5, 1.5)
ax.set_xlabel("z / R")
ax.set_ylabel("B(z) / B(0)")
ax.set_title("Champ sur l'axe d'une paire de boucles")
ax.legend(fontsize=9, loc="lower center", ncol=2)
save(fig, "fig_helmholtz_axe.png")

fig, ax = plt.subplots(1, 2, figsize=(9.6, 3.9))
for a, nm, ttl, d_ in zip(ax, ["lignes_helmholtz.csv", "lignes_maxwell.csv"], ["Helmholtz : courants dans le même sens", "Courants opposés (écart √3 R)"], [1.0, math.sqrt(3)]):
    l = read(nm)
    for i in np.unique(l["ligne"]):
        m = l["ligne"] == i
        a.plot(l["z"][m], l["x"][m], color=BLUE, lw=0.9)
        a.plot(l["z"][m], -l["x"][m], color=BLUE, lw=0.9)
        a.plot(-l["z"][m], l["x"][m], color=BLUE, lw=0.9)
        a.plot(-l["z"][m], -l["x"][m], color=BLUE, lw=0.9)
    for s in (-1, 1):
        a.plot([s * 0.5 * d_] * 2, [1, 1], "o", color=ORANGE, ms=6)
        a.plot([s * 0.5 * d_] * 2, [-1, -1], "o", color=ORANGE, ms=6)
    a.set_aspect("equal")
    a.set_xlim(-2.6, 2.6)
    a.set_ylim(-2.2, 2.2)
    a.set_xlabel("z / R (axe)")
    a.set_ylabel("ρ / R")
    a.set_title(ttl, fontsize=11)
save(fig, "fig_lignes_champ.png")

d = read("biot_polygone.csv")
fig, ax = plt.subplots(figsize=(5.6, 3.8))
ax.loglog(d["M"], d["sur_la_boucle"], "o-", color=ORANGE, label="sommets sur la boucle (ordre 2)")
ax.loglog(d["M"], d["decale"], "s-", color=TEAL, label="sommets décalés (ordre 4)")
ax.set_xlabel("nombre de segments M")
ax.set_ylabel("erreur relative sur B")
ax.set_title("Polygone de segments droits")
ax.legend(fontsize=9)
save(fig, "fig_biot_polygone.png")

d = read("solenoide_axe.csv")
fig, ax = plt.subplots(figsize=(6.2, 3.7))
for k, col, lab in zip(["L4", "L10", "L30"], [PURPLE, TEAL, ORANGE], ["L = 4 R", "L = 10 R", "L = 30 R"]):
    ax.plot(d["z_sur_R"], d[k] / 1.25663706127e-6, color=col, label=lab)
ax.axhline(1.0, color=GREY, lw=0.8, ls="--")
ax.set_xlabel("z / R")
ax.set_ylabel("B / (μ0 n I)")
ax.set_title("Champ sur l'axe d'un solénoïde")
ax.legend()
save(fig, "fig_solenoide.png")

# ------------------------------------------------------------------ chapitre 6
d = read("fdtd_fresnel.csv")
p = read("fdtd_profil.csv")
fig, ax = plt.subplots(1, 2, figsize=(9.6, 3.6))
for k, col, lab in zip(["t1", "t2", "t3"], [TEAL, ORANGE, PURPLE], ["t₁", "t₂", "t₃"]):
    ax[0].plot(p["x_mm"], p[k], color=col, lw=1.3, label=lab)
ax[0].axvspan(900, 1380, color="#DCE6F2", alpha=0.7)
ax[0].text(1140, 0.42, "ε_r = 4", ha="center", color=NAVY, fontsize=10)
ax[0].set_xlabel("x (mm)")
ax[0].set_ylabel("E (V/m)")
ax[0].set_title("Une impulsion arrive sur une lame")
ax[0].legend(loc="upper left", fontsize=9)
ax[1].plot(d["t"], d["A"], color=BLUE, label="sonde A (avant la lame)")
ax[1].plot(d["t"], d["B"], color=ORANGE, label="sonde B (dans la lame)")
ax[1].set_xlabel("c t / Δx")
ax[1].set_ylabel("E (V/m)")
ax[1].set_title("r = −1/3, t = 2/3")
ax[1].legend(fontsize=9)
save(fig, "fig_fdtd_fresnel.png")

d = read("fdtd_pml.csv")
fig, ax = plt.subplots(figsize=(6.0, 3.8))
for cells, col in zip([6, 10, 16], [ORANGE, TEAL, PURPLE]):
    m = d["cellules"] == cells
    ax.loglog(d["cible"][m], d["mesure"][m], "o-", color=col, label=f"{cells} mailles")
ax.loglog([1e-5, 1e-2], [1e-5, 1e-2], "--", color=GREY, label="mesure = cible")
ax.set_xlabel("réflexion visée R(0)")
ax.set_ylabel("réflexion mesurée")
ax.set_title("PML : visée contre mesure")
ax.legend(fontsize=9)
save(fig, "fig_pml.png")

fig, ax = plt.subplots(1, 3, figsize=(10.4, 3.6))
for a, nm, ttl in zip(ax[:2], ["fdtd_2d_murs.csv", "fdtd_2d_pml.csv"], ["Murs conducteurs", "Couche PML"]):
    z = matrix(nm)
    lim = 0.6 * np.max(np.abs(z))
    a.imshow(z, origin="lower", cmap="RdBu_r", vmin=-lim, vmax=lim)
    a.set_title(ttl)
    a.grid(False)
    a.set_xticks([])
    a.set_yticks([])
e = read("fdtd_2d_energie.csv")
ax[2].semilogy(e["pas"], e["murs"], color=ORANGE, label="murs")
ax[2].semilogy(e["pas"], e["pml"], color=TEAL, label="PML")
ax[2].set_xlabel("pas de temps")
ax[2].set_ylabel("énergie / énergie à 140 pas")
ax[2].set_title("Énergie dans la grille")
ax[2].legend()
save(fig, "fig_fdtd_2d.png")

# ------------------------------------------------------------------ chapitre 7
d = read("rlc_resonance.csv")
fig, ax = plt.subplots(1, 2, figsize=(9.4, 3.7))
for k, col in zip(["Q1", "Q3", "Q10", "Q30"], [ORANGE, PURPLE, TEAL, BLUE]):
    ax[0].plot(d["w_sur_w0"], d[k], color=col, label=f"Q = {k[1:]}")
ax[0].axhline(1 / math.sqrt(2), color=GREY, lw=0.8, ls="--")
ax[0].text(0.42, 0.72, "1/√2", color=GREY, fontsize=9)
ax[0].set_xlabel("ω / ω0")
ax[0].set_ylabel("I / (U/R)")
ax[0].set_title("Courbes de résonance")
ax[0].legend(fontsize=9)
for k, col in zip(["ph1", "ph3", "ph10", "ph30"], [ORANGE, PURPLE, TEAL, BLUE]):
    ax[1].plot(d["w_sur_w0"], d[k], color=col)
ax[1].axhline(45, color=GREY, lw=0.8, ls="--")
ax[1].axhline(-45, color=GREY, lw=0.8, ls="--")
ax[1].set_xlabel("ω / ω0")
ax[1].set_ylabel("déphasage du courant (°)")
ax[1].set_title("Déphasage")
save(fig, "fig_rlc_resonance.png")

d = read("rlc_libre.csv")
fig, ax = plt.subplots(1, 2, figsize=(9.4, 3.6))
ax[0].plot(d["periodes"], d["q_Q10"], color=TEAL, label="Q = 10")
ax[0].plot(d["periodes"], d["env"], "--", color=GREY, lw=1, label="enveloppe e^(−γt)")
ax[0].plot(d["periodes"], -d["env"], "--", color=GREY, lw=1)
ax[0].plot(d["periodes"], d["q_crit"], color=ORANGE, label="critique")
ax[0].plot(d["periodes"], d["q_sur"], color=PURPLE, label="sur-amorti")
ax[0].set_xlabel("temps (périodes propres)")
ax[0].set_ylabel("charge / charge initiale")
ax[0].set_title("Décharge d'un condensateur")
ax[0].legend(fontsize=9)
ax[1].semilogy(d["periodes"], d["energie"], color=TEAL)
ax[1].set_xlabel("temps (périodes propres)")
ax[1].set_ylabel("énergie / énergie initiale")
ax[1].set_title("Énergie (Q = 10)")
save(fig, "fig_rlc_libre.png")

# ------------------------------------------------------------------ chapitre 8
z = matrix("dipole_instantane.csv")      # lignes : z, colonnes : r (0..110)
full = np.hstack([z[:, :0:-1], z])         # miroir : r négatif
lim = 0.18 * np.max(np.abs(z[:, 12:]))
fig, ax = plt.subplots(figsize=(6.2, 4.6))
ax.imshow(full.T if False else full, origin="lower", extent=[-110, 110, -90.5, 90.5], cmap="RdBu_r", vmin=-lim, vmax=lim, aspect="equal")
ax.plot([0], [0], "o", color="#F5C518", ms=5)
ax.set_xlabel("r (mailles de 1 mm)")
ax.set_ylabel("z (mailles de 1 mm)")
ax.set_title("Champ E_z d'un dipôle oscillant selon z (λ = 24 mailles)")
ax.grid(False)
save(fig, "fig_dipole_instantane.png")

# couverture : même champ, sans axes
fig, ax = plt.subplots(figsize=(4.5, 3.26))
ax.imshow(full, origin="lower", cmap="RdBu_r", vmin=-lim, vmax=lim, aspect="auto")
ax.axis("off")
fig.savefig(os.path.join(IMG, "cover_scene.png"), dpi=200, bbox_inches="tight", pad_inches=0)
plt.close(fig)

d = read("dipole_puissance.csv")
fig, ax = plt.subplots(figsize=(5.8, 3.9))
w = np.linspace(d["omega"].min() * 0.9, d["omega"].max() * 1.1, 100)
ax.loglog(w, d["theorie"][0] * (w / d["omega"][0]) ** 4, color=BLUE, lw=2, label="P ∝ ω⁴ (théorie)")
ax.loglog(d["omega"], d["mesure"], "o", color=ORANGE, label="simulation")
ax.set_xlabel("ω (rad/s)")
ax.set_ylabel("puissance rayonnée (W)")
ax.set_title("Loi en ω⁴")
ax.legend()
save(fig, "fig_dipole_puissance.png")

d = read("dipole_diagramme.csv")
fig, ax = plt.subplots(figsize=(5.6, 3.7))
th = np.linspace(0, 90, 200)
ax.plot(th, np.sin(np.radians(th)) ** 2, color=BLUE, lw=2, label="sin²θ")
ax.plot(d["theta"], d["mesure"], "o", color=ORANGE, label="simulation (à 2,5 λ)")
ax.set_xlabel("angle θ avec l'axe du dipôle (°)")
ax.set_ylabel("flux d'énergie / flux à l'équateur")
ax.set_title("Diagramme de rayonnement")
ax.legend(loc="upper left")
save(fig, "fig_dipole_diagramme.png")

d = read("dipole_equateur.csv")
fig, ax = plt.subplots(figsize=(6.0, 3.5))
ax.plot(d["t_sur_T"], d["exact"] * 1e-3, color=BLUE, lw=2, label="formule du dipôle")
ax.plot(d["t_sur_T"], d["simule"] * 1e-3, "o", color=ORANGE, ms=3, label="simulation")
ax.set_xlabel("temps (périodes)")
ax.set_ylabel("E_z à 2 λ de l'équateur (kV/m)")
ax.set_title("Champ proche et retard compris")
ax.legend(fontsize=9)
save(fig, "fig_dipole_equateur.png")
