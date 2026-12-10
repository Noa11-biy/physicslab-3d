"""Recalcule toutes les réponses numériques des exercices du cours d'électrodynamique (aucune valeur n'est écrite à la main dans les corrigés :
ce qui est imprimé ici est ce qui figure à l'annexe A). Constantes : CODATA 2022 (include/physicslab/core/Constants.hpp)."""
import math

pi = math.pi
c = 299792458.0
e = 1.602176634e-19
eps0 = 8.8541878188e-12
mu0 = 1.25663706127e-6
m_e = 9.1093837139e-31
m_p = 1.67262192595e-27
k = 1 / (4 * pi * eps0)
G = 6.67430e-11
a0 = 5.29177210544e-11


def fmt(x, n=4):
    return f"{x:.{n}g}".replace(".", ",")


def show(label, **vals):
    print(f"{label:30s}", "  ".join(f"{kk} = {fmt(v) if isinstance(v, (int, float)) else v}" for kk, v in vals.items()))


# ----------------------------------------------------------------- chapitre 1
print("== chapitre 1")
show("1.2 rapport e/p", rapport=m_p / m_e)
B = 0.1
v = 1e6
r_p = m_p * v / (e * B)
T_p = 2 * pi * m_p / (e * B)
r_e = m_e * v / (e * B)
show("1.3 proton 1000 km/s, 0,1 T", r_cm=100 * r_p, T_us=T_p * 1e6, f_MHz=1e-6 / T_p, r_electron_mm=1000 * r_e)
E, Bd = 1000.0, 0.01
show("1.4 derive E x B", vd=E / Bd)
x = 2 * pi / 20
th = 2 * math.atan(x / 2)
show("1.5 pas de Boris, 20 pas/periode", x=x, angle=th, rapport=th / x, retard_18_per=2 * pi * 18 * (1 - th / x), erreur_18=2 * math.sin(pi * 18 * (1 - th / x)))
fac = math.sqrt(1 + x * x)
show("1.6 Euler", facteur=fac, apres_800=fac ** 800, energie_4000=(1 + x * x) ** 4000)

# ----------------------------------------------------------------- chapitre 2
print("== chapitre 2")
for R in (2, 4, 10):
    show(f"2.2/2.3 R = {R}", fraction_piegee=math.sqrt((R - 1) / R), perdue=1 - math.sqrt((R - 1) / R), angle_critique=math.degrees(math.asin(1 / math.sqrt(R))))
al = math.radians(60)
R = 2
zm = math.sqrt((1 / math.sin(al) ** 2 - 1) / (R - 1))
L = 4.0
Tb = 2 * pi * L / (v * math.sin(al) * math.sqrt(R - 1))
show("2.4 alpha = 60, R = 2", z_m_sur_L=zm, z_m=zm * L, Tb_us=Tb * 1e6, B_miroir=1 / math.sin(al) ** 2)
vperp = v * math.sin(al)
mu = m_p * vperp ** 2 / (2 * B)
show("2.5 moment magnetique", mu=mu, vperp_miroir=vperp * math.sqrt((1 / math.sin(al) ** 2)))
rl0 = m_p * vperp / (e * B)
show("2.6 adiabaticite", r_L0=rl0, r_L_miroir=rl0 / 2, eps_centre=rl0 / L, eps_bout=(rl0 / 2) / L)

# ----------------------------------------------------------------- chapitre 3
print("== chapitre 3")
show("3.2 doubler la finesse", iterations=4, travail=16)
show("3.3 champ = pente", E_V_m=12 / 0.03, E_cond=1e-9 / eps0, U_cond=1e-9 / eps0 * 0.01)
lam = 1e-9
show("3.4 fil charge", dV_2_10=lam / (2 * pi * eps0) * math.log(10 / 2), E_5cm=lam / (2 * pi * eps0 * 0.05), coef=lam / (2 * pi * eps0))
N = 63
rj = math.cos(pi / (N + 1))
om = 2 / (1 + math.sqrt(1 - rj * rj))
it = math.log(1e6)
show("3.5 N = 63", rho_J=rj, it_Jacobi=it / -math.log(rj), it_GS=it / -math.log(rj * rj), omega=om, rho_SOR=om - 1, it_SOR=it / -math.log(om - 1))
e1, e2, e3 = 3.219e-3, 8.036e-4, 2.008e-4
show("3.6 ordre", p12=math.log2(e1 / e2), p23=math.log2(e2 / e3))

# ----------------------------------------------------------------- chapitre 4
print("== chapitre 4")
F = k * e * e / a0 ** 2
Fg = G * m_p * m_e / a0 ** 2
show("4.2 force dans l'atome", F_N=F, Fg_N=Fg, rapport=F / Fg)
mu_r = m_p * m_e / (m_p + m_e)
vrel = math.sqrt(k * e * e / (mu_r * a0))
Tb = 2 * pi * math.sqrt(mu_r * a0 ** 3 / (k * e * e))
show("4.3 orbite de Bohr", v_ms=vrel, T_s=Tb, E_eV=-k * e * e / (2 * a0) / e)
mA, mG = 6.6446573357e-27, 196.966569 * 1.66053906892e-27
q1, q0 = 2 * e, 79 * e
vA = math.sqrt(2 * 5e6 * e / mA)
muA = mA * mG / (mA + mG)
aR = k * q0 * q1 / (muA * vA * vA)
show("4.4 Rutherford 5 MeV", a_fm=aR * 1e15, rmin_fm=2 * aR * 1e15, rmin_sans_recul_fm=k * q0 * q1 / (5e6 * e) * 1e15, recul=muA / mA)
for ba in (0.5, 1.0, 2.0):
    show(f"4.5 b = {ba} a", angle=math.degrees(2 * math.atan(1 / ba)))
show("4.5 angle 60 degres", b_sur_a=1 / math.tan(math.radians(30)))
err = [1.612153e-2, 4.406411e-3, 1.232351e-3, 3.047325e-4]
show("4.6 ordre de Verlet", p1=math.log2(err[0] / err[1]), p2=math.log2(err[1] / err[2]), p3=math.log2(err[2] / err[3]))

# ----------------------------------------------------------------- chapitre 5
print("== chapitre 5")
show("5.3 boucle de 50 tours", B_mT=1e3 * mu0 * 50 * 2 / (2 * 0.05))
BH = (4 / 5) ** 1.5 * mu0 * 100 * 1 / 0.1
show("5.4 Helmholtz", B_mT=BH * 1e3, I_pour_50uT=50e-6 / ((4 / 5) ** 1.5 * mu0 * 100 / 0.1), coeff=(4 / 5) ** 1.5)
Lsol, Rsol = 0.5, 0.05
show("5.5 solenoide", B_infini_mT=1e3 * mu0 * 2000 * 0.5, facteur=(Lsol / 2) / math.sqrt(Rsol ** 2 + Lsol ** 2 / 4), B_fini_mT=1e3 * mu0 * 2000 * 0.5 * (Lsol / 2) / math.sqrt(Rsol ** 2 + Lsol ** 2 / 4))
e16, e32 = 1.088780e-2, 2.691735e-3
s16, s32 = 3.044779e-4, 1.920089e-5
show("5.6 ordres", ordre_plain=math.log2(e16 / e32), ordre_shift=math.log2(s16 / s32))
s64 = 1.201285e-6
p64 = 6.710437e-4
show("5.6 segments pour 1e-8", decale=64 * (s64 / 1e-8) ** 0.25, sur_la_boucle=64 * (p64 / 1e-8) ** 0.5)

# ----------------------------------------------------------------- chapitre 6
print("== chapitre 6")
lam3 = 0.03
show("6.2 verre n = 2", v=c / 2, lambda_mm=lam3 / 2 * 1e3)
n = 1.5
show("6.3 verre n = 1,5", r=(1 - n) / (1 + n), R=((1 - n) / (1 + n)) ** 2, T=1 - ((1 - n) / (1 + n)) ** 2, t=2 / (1 + n))
dx = 1e-3
show("6.4 limites de Courant", dt1D_ps=dx / c * 1e12, dt2D_ps=dx / (c * math.sqrt(2)) * 1e12)
d2 = lam3 / 20
dt2 = 0.95 * d2 / (c * math.sqrt(2))
show("6.4 10 GHz, lambda/20", dx_mm=d2 * 1e3, dt_ps=dt2 * 1e12, pas_par_periode=(lam3 / c) / dt2)
eta = math.sqrt(mu0 / eps0)
show("6.5 PML", eta=eta, sigma_max=-4 * math.log(1e-6) / (2 * eta * 0.01), sigma_max_1e4=-4 * math.log(1e-4) / (2 * eta * 0.01))
S = 0.5
kdx = 2 * pi / 20
w_dt = 2 * math.asin(S * math.sin(kdx / 2))
show("6.6 dispersion lambda = 20 dx", vphase_sur_c=w_dt / (S * kdx), retard_pct=100 * (1 - w_dt / (S * kdx)))
kdx = 2 * pi / 10
show("6.6 lambda = 10 dx", vphase_sur_c=2 * math.asin(S * math.sin(kdx / 2)) / (S * kdx))

# ----------------------------------------------------------------- chapitre 7
print("== chapitre 7")
Lc, Cc = 10e-3, 100e-9
show("7.2 radio", f0=1 / (2 * pi * math.sqrt(Lc * Cc)), f0_C_div4=1 / (2 * pi * math.sqrt(Lc * Cc / 4)))
L3, C3, R3 = 1e-3, 1e-6, 5.0
f3 = 1 / (2 * pi * math.sqrt(L3 * C3))
Q3 = math.sqrt(L3 / C3) / R3
show("7.3 RLC 1 mH 1 uF 5 ohm", f0=f3, Q=Q3, bande_Hz=f3 / Q3)
Lq, Cq, Rq = 10e-3, 100e-9, 10.0
Qq = math.sqrt(Lq / Cq) / Rq
show("7.4 resonance", I=2 / Rq, Q=Qq, UC=Qq * 2)
w0 = 1 / math.sqrt(Lq * Cq)
root = math.sqrt(1 + 1 / (4 * Qq ** 2))
show("7.5 demi-puissance", w0=w0, wm=w0 * (root - 1 / (2 * Qq)), wp=w0 * (root + 1 / (2 * Qq)), largeur=w0 / Qq)
Le, Ce, Re = 10.37e-3, 1e-6, 250.0
w0e = 1 / math.sqrt(Le * Ce)
Qe = math.sqrt(Le / Ce) / Re
root = math.sqrt(1 + 1 / (4 * Qe ** 2))
show("7.6 experience publiee", f0=w0e / (2 * pi), Q=Qe, f_moins=w0e * (root - 1 / (2 * Qe)) / (2 * pi), f_plus=w0e * (root + 1 / (2 * Qe)) / (2 * pi), largeur_Hz=Re / Le / (2 * pi))

# ----------------------------------------------------------------- chapitre 8
print("== chapitre 8")
p0 = 1e-12
lam8 = 0.024
w8 = 2 * pi * c / lam8
P8 = mu0 * p0 ** 2 * w8 ** 4 / (12 * pi * c)
show("8.3 puissance", omega=w8, f_GHz=w8 / (2 * pi) * 1e-9, P_W=P8)
r8 = 1.0
Eth = p0 * w8 ** 2 / (4 * pi * eps0 * c ** 2 * r8)
Sav = 0.5 * eps0 * c * Eth ** 2
show("8.4 champ lointain a 1 m (equateur)", E_V_m=Eth, S_W_m2=Sav, P_sphere=Sav * 8 * pi / 3 * r8 ** 2)
show("8.5 Rayleigh", rapport=(650 / 450) ** 4)
l = lam8 / 20
I0 = w8 * p0 / l
Rrad = 2 * P8 / I0 ** 2
show("8.6 antenne courte", l_mm=l * 1e3, I0=I0, R_rad=Rrad, formule=80 * pi ** 2 * (l / lam8) ** 2)
