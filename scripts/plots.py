"""
plots.py : genere les figures du rapport a partir des fichiers de results/.

Usage (depuis la racine du TP5) :  python scripts/plots.py
Sortie : rapport/figures/*.pdf (vectoriel, net a l'impression)
"""
import math
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parent.parent
RES = ROOT / "results"
OUT = ROOT / "rapport" / "figures"
OUT.mkdir(parents=True, exist_ok=True)

# Palette (slots fixes) et encres de texte
BLUE, ORANGE, AQUA = "#257de0", "#f47230", "#00b894"
TEXT, TEXT2, GRID = "#191919", "#666666", "#e6e6e6"
T_975_9 = 2.262                                     # Student, 9 ddl

plt.rcParams.update({
    "font.family": "DejaVu Sans", "font.size": 10,
    "axes.edgecolor": TEXT2, "axes.labelcolor": TEXT, "xtick.color": TEXT2,
    "ytick.color": TEXT2, "axes.spines.top": False, "axes.spines.right": False,
    "axes.grid": True, "grid.color": GRID, "grid.linewidth": 0.8,
    "axes.axisbelow": True, "legend.frameon": False,
})


def read_cols(path):
    """Lit un fichier de resultats (colonnes separees par des espaces).

    Args:
        path: chemin du fichier.
    Returns:
        Liste de lignes, chaque ligne = liste de chaines.
    """
    return [l.split() for l in Path(path).read_text().splitlines() if l.strip()]


def mean_ci(xs):
    """Moyenne et demi-largeur de l'IC a 95 % (loi de Student, n = 10).

    Args:
        xs: liste de 10 valeurs (une par replication).
    Returns:
        (moyenne, demi_largeur).
    """
    n = len(xs)
    m = sum(xs) / n
    s = math.sqrt(sum((x - m) ** 2 for x in xs) / (n - 1))
    return m, T_975_9 * s / math.sqrt(n)


def save(fig, name):
    """Enregistre une figure en PDF dans rapport/figures/ puis la ferme.

    Args:
        fig: figure matplotlib.
        name: nom du fichier sans extension.
    Returns:
        Rien.
    """
    fig.tight_layout()
    fig.savefig(OUT / f"{name}.pdf")
    plt.close(fig)


def fig_make():
    """Barres : temps reel et temps CPU (user) de make sequentiel vs make -j8.

    Returns:
        Rien (ecrit fig_make.pdf).
    """
    labels = ["make", "make -j8"]
    real, user = [73.5, 15.9], [65.6, 98.3]
    fig, ax = plt.subplots(figsize=(6, 2.6))
    y = [1, 0]
    h = 0.36
    ax.barh([v + h / 2 + 0.01 for v in y], real, h, color=BLUE, label="temps réel (attente)")
    ax.barh([v - h / 2 - 0.01 for v in y], user, h, color=ORANGE, label="temps CPU (user)")
    for v, r, u in zip(y, real, user):
        ax.text(r + 1.5, v + h / 2, f"{r:.1f} s", va="center", color=TEXT)
        ax.text(u + 1.5, v - h / 2, f"{u:.1f} s", va="center", color=TEXT)
    ax.set_yticks(y, labels)
    ax.set_xlabel("secondes")
    ax.set_xlim(0, 115)
    ax.grid(axis="y", visible=False)
    ax.legend(loc="lower center", bbox_to_anchor=(0.5, 1.0), ncol=2)
    save(fig, "fig_make")


def fig_speedup():
    """Courbe du speedup mesure (sphere, 10 replications) contre le speedup ideal.

    Returns:
        Rien (ecrit fig_speedup.pdf).
    """
    rows = read_cols(RES / "speedup_sphere.txt")
    n = [int(r[0]) for r in rows]
    t = [float(r[1]) for r in rows]
    sp = [t[0] / x for x in t]
    fig, ax = plt.subplots(figsize=(6, 3.4))
    ax.plot([1, 10], [1, 10], ls="--", lw=1.5, color=TEXT2)
    ax.text(8.6, 9.3, "idéal", color=TEXT2, ha="right")
    ax.axvspan(4.5, 10.5, color="#f2f2f2", zorder=0)
    ax.text(9.2, 1.4, "zone hyperthreading\n(4 cœurs physiques)", ha="center", color=TEXT2, fontsize=9)
    ax.plot(n, sp, marker="o", ms=7, lw=2, color=BLUE)
    for x, s, tt in zip(n, sp, t):
        ax.annotate(f"×{s:.2f}\n({tt:.0f} s)", (x, s), textcoords="offset points",
                    xytext=(0, 9), ha="center", color=TEXT, fontsize=8.5)
    ax.set_xticks(n)
    ax.set_xlim(0.5, 10.5)
    ax.set_ylim(0, 10.5)
    ax.set_xlabel("processus simultanés (cœurs logiques)")
    ax.set_ylabel("speedup  T₁ / Tₙ")
    save(fig, "fig_speedup")


def fig_sphere():
    """Les 10 estimations du volume, leur moyenne, l'IC 95 % et la valeur exacte.

    Returns:
        Rien (ecrit fig_sphere.pdf).
    """
    v = [float(r[1]) for r in read_cols(RES / "sphere_seq.txt")]
    m, h = mean_ci(v)
    exact = 4 * math.pi / 3
    fig, ax = plt.subplots(figsize=(6, 3.2))
    reps = list(range(1, 11))
    ax.axhspan(m - h, m + h, color=BLUE, alpha=0.12, lw=0)
    ax.axhline(m, color=BLUE, lw=1.5)
    ax.axhline(exact, color=TEXT, lw=1.5, ls="--")
    ax.scatter(reps, v, s=40, color=BLUE, edgecolor="white", linewidth=1.5, zorder=3)
    ax.text(10.6, exact + 0.00002, "exact 4π/3", va="bottom", color=TEXT, fontsize=9)
    ax.text(10.6, m - 0.00002, "moyenne", va="top", color=BLUE, fontsize=9)
    ax.text(10.6, m - h, "IC 95 %", va="bottom", color=BLUE, fontsize=9)
    ax.set_xticks(reps)
    ax.set_xlim(0.5, 12.2)
    ax.set_xlabel("réplication (10⁹ points chacune)")
    ax.set_ylabel("volume estimé")
    ax.ticklabel_format(axis="y", useOffset=False)
    save(fig, "fig_sphere")


def fig_neutron():
    """Barres : devenir des neutrons (transmis, reflechis, absorbes) en %.

    Returns:
        Rien (ecrit fig_neutron.pdf).
    """
    rows = read_cols(RES / "neutron_par.txt")
    vals = [100 * mean_ci([float(r[c]) for r in rows])[0] for c in (3, 2, 1)]
    labels = ["absorbés", "réfléchis\n(ressortis à l'avant)", "transmis\n(traversent 30 cm)"]
    fig, ax = plt.subplots(figsize=(6, 2.4))
    ax.barh(range(3), vals, 0.55, color=BLUE)
    for i, x in enumerate(vals):
        ax.text(x + 1, i, f"{x:.3f} %" if x < 1 else f"{x:.1f} %", va="center", color=TEXT)
    ax.set_yticks(range(3), labels)
    ax.set_xlim(0, 95)
    ax.set_xlabel("% des neutrons (moyenne de 10 × 10⁸)")
    ax.grid(axis="y", visible=False)
    save(fig, "fig_neutron")


def fig_neutron_transmis():
    """Fraction transmise par replication, avec moyenne et IC 95 % (evenement rare).

    Returns:
        Rien (ecrit fig_neutron_transmis.pdf).
    """
    tr = [1e4 * float(r[1]) for r in read_cols(RES / "neutron_par.txt")]
    m, h = mean_ci(tr)
    fig, ax = plt.subplots(figsize=(6, 2.8))
    reps = list(range(1, 11))
    ax.axhspan(m - h, m + h, color=BLUE, alpha=0.12, lw=0)
    ax.axhline(m, color=BLUE, lw=1.5)
    ax.scatter(reps, tr, s=40, color=BLUE, edgecolor="white", linewidth=1.5, zorder=3)
    ax.text(10.6, m, f"moyenne\n{m:.3f}", va="center", color=BLUE, fontsize=9)
    ax.set_xticks(reps)
    ax.set_xlim(0.5, 12.2)
    ax.set_xlabel("réplication (10⁸ neutrons chacune)")
    ax.set_ylabel("transmis (pour 10 000)")
    save(fig, "fig_neutron_transmis")


if __name__ == "__main__":
    fig_make()
    fig_speedup()
    fig_sphere()
    fig_neutron()
    fig_neutron_transmis()
    print("figures ecrites dans", OUT)
