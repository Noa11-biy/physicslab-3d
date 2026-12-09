"""Recalcule toutes les réponses numériques des exercices du cours d'ondes (aucune valeur n'est écrite à la main dans les corrigés :
ce qui est imprimé ici est ce qui figure à l'annexe A). Les formules de la grille sont celles de include/physicslab/waves/Dispersion.hpp."""
import math

pi = math.pi


def fmt(x, n=4):
    return f"{x:.{n}g}".replace(".", ",")


def show(label, **vals):
    print(f"{label:34s}", "  ".join(f"{k} = {fmt(v) if isinstance(v, (int, float)) else v}" for k, v in vals.items()))


# --------------------------------------------------------------- formules de la grille
def phase1d(x, C):          # v_phase / c, 1D
    return 2 * math.asin(C * math.sin(x / 2)) / (C * x)


def group1d(x, C):          # v_groupe / c, 1D
    return math.cos(x / 2) / math.sqrt(1 - C * C * math.sin(x / 2) ** 2)


def kgrid(w, dt, dx, C):    # k le long d'un axe : sin(w dt / 2) = C sin(k dx / 2)
    return 2 * math.asin(math.sin(w * dt / 2) / C) / dx


def doppler_grid(f0, v, dt, dx, C, ahead):
    w0 = 2 * pi * f0
    wmax = 2 * math.asin(min(1, C)) / dt
    g = lambda w: w - w0 + (-v if ahead else v) * kgrid(w, dt, dx, C)
    if ahead:
        lo, hi = w0, w0
        for s in range(1, 2001):
            w = w0 + (wmax * (1 - 1e-12) - w0) * s / 2000
            if g(w) >= 0:
                hi = w
                break
            lo = w
    else:
        lo, hi = 0.0, w0
    for _ in range(200):
        m = (lo + hi) / 2
        if g(m) < 0:
            lo = m
        else:
            hi = m
    return (lo + hi) / 2 / (2 * pi)


# =============================================================== chapitre 1
print("== chapitre 1")
show("E1.2 c = lambda f (son 440 Hz)", c=340.0, f=440.0, lam=340.0 / 440.0)
show("E1.3 pas de temps", dx=0.02, c=1.0, C=0.5, dt=0.5 * 0.02 / 1.0, steps_per_m=1 / (0.5 * 0.02))
show("E1.4 pas pour traverser 4 m", n=4.0 / (0.5 * 0.02))
c, L = 2.0, 3.0
show("E1.5 d'Alembert", t_mur=(L - 1.0) / c, t_retour=(L - 1.0 + L - 1.0) / c, amp=0.5)
errs = [7.001e-3, 1.724e-3, 4.317e-4]
show("E1.6 ordres", p1=math.log2(errs[0] / errs[1]), p2=math.log2(errs[1] / errs[2]))
for C in (1.02,):
    b = 1 - 2 * C * C
    show("E1.7 facteur de croissance 1D", C=C, b=b, lam=abs(b) + math.sqrt(b * b - 1))
C2 = 0.72
b2 = 1 - 2 * C2 * C2 * 2
show("E1.7 2D", C=C2, b=b2, lam=abs(b2) + math.sqrt(b2 * b2 - 1))
R, order, e, cc = 0.03, 1, 0.6, 1.0
show("E1.8 sigma max", R=R, e=e, sigma=(order + 1) * cc * math.log(1 / R) / (2 * e))

# =============================================================== chapitre 2
print("== chapitre 2")
L, f1 = 0.65, 329.6
c = 2 * L * f1
mu = 0.4e-3
show("E2.2 corde 65 cm, f1 329,6", c=c, T=mu * c * c)
show("E2.3 f2, f3", f2=2 * f1, f3=3 * f1)
show("E2.4 tendre de 21 %", ratio=math.sqrt(1.21))
show("E2.4 raccourcir au 2/3", ratio=1 / (2 / 3))
x0 = 0.25
bn = lambda n: math.sin(n * pi * x0) / n ** 2
ref = bn(1)
show("E2.5 b_n/b_1 pincement a L/4", b1=bn(1) / ref, b2=bn(2) / ref, b3=bn(3) / ref, b4=abs(bn(4)) / ref, b5=bn(5) / ref)
N, k_over_m = 3, 1.0
chain = [2 * math.sin(n * pi / (2 * (N + 1))) for n in (1, 2, 3)]
show("E2.6 chaine de 3 masses", w1=chain[0], w2=chain[1], w3=chain[2])
show("E2.6 rapport a la corde", r1=chain[0] / (1 * pi / (N + 1)), r2=chain[1] / (2 * pi / (N + 1)), r3=chain[2] / (3 * pi / (N + 1)))
Nn, Ln, cn = 50, 1.0, 2.0
a = Ln / (Nn + 1)
wmax = 2 * cn / a
show("E2.7 chaine de 50 masses", a=a, wmax=wmax, dt_verlet=2 / wmax, dt_rk4=2 * math.sqrt(2) / wmax)
show("E2.7 rapport mode 50", r=math.sin(50 * pi / 102) / (50 * pi / 102))

# =============================================================== chapitre 3
print("== chapitre 3")
show("E3.1 cases par lambda", lam=1.0, dx=0.1, n=10.0, x=2 * pi / 10)
x = 2 * pi / 10
for C in (0.5, 0.9):
    show("E3.2 vitesse de phase", C=C, approx=1 - (1 - C * C) * x * x / 24, exact=phase1d(x, C))
show("E3.3 dephasage apres 20 lambda", exact=20 * (1 - phase1d(x, 0.5)), approx=20 * (1 - 0.5 ** 2) * x * x / 24)
dx, cc = 0.01, 340.0
show("E3.4 CFL", dt1d=dx / cc, dt2d=dx / (cc * math.sqrt(2)))
show("E3.5 x = 1, C = 0.5", phase=phase1d(1.0, 0.5), group=group1d(1.0, 0.5))
Cx = 1.2
bx = 1 - 2 * Cx * Cx
show("E3.6 instabilite 1D", C=Cx, b=bx, lam=abs(bx) + math.sqrt(bx * bx - 1), lam50=(abs(bx) + math.sqrt(bx * bx - 1)) ** 50)
show("E3.7 erreur proportionnelle a 1 - C^2", rapport_05_09=(1 - 0.25) / (1 - 0.81), mesure=1.724e-3 / 4.384e-4)
show("E3.7 C = 0.99", rapport=(1 - 0.25) / (1 - 0.99 ** 2), mesure=1.724e-3 / 4.602e-5)

# =============================================================== chapitre 4
print("== chapitre 4")
g = 9.81
show("E4.1 lambda dans la zone lente", f=2.0, c1=1.0, c2=0.6, lam1=0.5, lam2=0.6 / 2.0)
th1 = math.radians(30)
s2 = 0.6 * math.sin(th1)
show("E4.2 Snell", theta2=math.degrees(math.asin(s2)), n=1 / 0.6)
show("E4.3 c = sqrt(g h)", c1=math.sqrt(g * 1.0), c2=math.sqrt(g * 0.25), ratio=0.5)
show("E4.4 Fresnel incidence normale", R=(1 - 0.6) / (1 + 0.6), energie=((1 - 0.6) / (1 + 0.6)) ** 2)
th2 = math.asin(s2)
Rr = (math.cos(th1) - 0.6 * math.cos(th2)) / (math.cos(th1) + 0.6 * math.cos(th2))
show("E4.4 Fresnel 30 degres", R=Rr, energie=Rr * Rr, transmis=1 - Rr * Rr)
show("E4.5 angle critique", theta_c=math.degrees(math.asin(0.6)))
r1, r2 = 0.5, 2.5
show("E4.6 amplitude des rides", ratio=math.sqrt(r1 / r2), A2_si_A1_0_08=0.08 * math.sqrt(r1 / r2))
# loi de la grille (E4.7) : 10 cases par lambda dans le milieu 1, C = 0,5 (vitesse maximale), c2/c1 = 0,7
cfl1, cfl2, kdx = 0.5, 0.5 * 0.7, 2 * pi / 10
for d in (20.0, 40.0):
    t = math.radians(d)
    kx, ky = kdx * math.cos(t), kdx * math.sin(t)
    wdt = 2 * math.asin(cfl1 * math.sqrt(math.sin(kx / 2) ** 2 + math.sin(ky / 2) ** 2))
    sy = math.sin(ky / 2)
    s2g = (math.sin(wdt / 2) / cfl2) ** 2 - sy * sy
    kx2 = 2 * math.asin(math.sqrt(s2g))
    S = math.sqrt(math.sin(kx2 / 2) ** 2 + sy * sy)
    vx = math.sin(kx2 / 2) * math.cos(kx2 / 2) / (S * math.sqrt(1 - cfl2 ** 2 * S * S))
    vy = sy * math.cos(ky / 2) / (S * math.sqrt(1 - cfl2 ** 2 * S * S))
    show(f"E4.7 theta1 = {d:.0f}", continu=math.degrees(math.asin(0.7 * math.sin(t))), grille=math.degrees(math.atan2(vy, vx)))

# =============================================================== chapitre 5
print("== chapitre 5")
lam, a_, D = 650e-9, 0.2e-3, 2.0
show("E5.2 interfrange laser", i_mm=lam * D / a_ * 1e3)
show("E5.2 vagues", i=1.0 * 12.0 / 4.0)
show("E5.3 une fente", theta=math.degrees(math.asin(1.0 / 2.0)), theta_b15=math.degrees(math.asin(1.0 / 3.0)))
mins = [(m + 0.5) * 1.0 / 4.0 for m in range(3)]
show("E5.4 minima de Young", s0=mins[0], s1=mins[1], s2=mins[2], th0=math.degrees(math.asin(mins[0])), th1=math.degrees(math.asin(mins[1])), th2=math.degrees(math.asin(mins[2])))
show("E5.4 y sur l'ecran D = 12", y0=12 * math.tan(math.asin(mins[0])), y1=12 * math.tan(math.asin(mins[1])))
show("E5.4 ordre manquant", a_sur_b=4.0 / 2.0, ordre_m=2, sin=2 * 1.0 / 4.0)
N, a, b, lam, D = 5, 4.0, 2.0, 1.0, 12.0
show("E5.5 reseau", pic=lam / a, largeur=lam / (N * a), secondaires=N - 2, minima=N - 1, intensite=N * N, fresnel=((N - 1) * a + b) ** 2 / (lam * D), talbot=2 * a * a / lam)
show("E5.6 FFT de l'ouverture", dy=0.1, n=20, b=2.0, f_zero=1 / 2.0, sin_theta=1.0 * 1 / 2.0)
for ppw, dx, dt in ((10.0, 0.1, 0.0625), (20.0, 0.05, 0.03125)):  # lambda = 1 m, c = 1 m/s, C = 0,625
    w = 2 * pi
    kd = 2 * math.asin(math.sin(w * dt / 2) / 0.625)
    show(f"E5.7 source en ligne, {ppw:.0f} cases/lambda", ratio_grille_sur_continu=w * dx / (math.sin(kd)))
show("E5.7 decalage des franges", mesure_sur_theorie=0.1338 / 0.1238, grille_sur_theorie=0.1320 / 0.1238, mesure_sur_grille=0.1338 / 0.1320, fin=0.1282 / 0.1248)

# =============================================================== chapitre 6
print("== chapitre 6")
c = 343.0
show("E6.2 tuyau ouvert 50 cm", f1=c / (2 * 0.5), f2=c / 0.5, f3=3 * c / (2 * 0.5))
show("E6.2 tuyau bouche 50 cm", f1=c / (4 * 0.5), f2=3 * c / (4 * 0.5), f3=5 * c / (4 * 0.5))
show("E6.3 ambulance 700 Hz, 20 m/s", devant=700 / (1 - 20 / c), derriere=700 / (1 + 20 / c), v_kmh=72)
show("E6.4 L pour 440 Hz bouche", L=c / (4 * 440))
L, a = 0.3, 0.03
d0 = 0.612701 * a
show("E6.5 tuyau bouche corrige", f1_sans=c / (4 * L), f1_avec=c / (4 * (L + d0)), ecart_pct=100 * (1 - (L) / (L + d0)), d_mm=d0 * 1e3)
show("E6.6 Mach", alpha=math.degrees(math.asin(1 / 1.3)), v_pour_30deg=1 / math.sin(math.radians(30)))
for v in (0.4, 0.6):
    show(f"E6.7 Doppler grille v = {v}", continu_devant=1 / (1 - v), grille_devant=doppler_grid(1.0, v, 0.03, 0.05, 0.6, True), ecart_pct=100 * (doppler_grid(1.0, v, 0.03, 0.05, 0.6, True) * (1 - v) - 1))
show("E6.8 0,6133 contre 0,612701", relatif=0.6133 / 0.612701 - 1, delta_mm=(0.6133 - 0.612701) * a * 1e3, df_rel=(0.6133 - 0.612701) * a / (L + d0))
