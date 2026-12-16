"""Membre D : temps moyen par algorithme et par taille n, à partir d'un CSV de résultats.

Usage :  python scripts/plot_results.py results/A_dfs_bench.csv

Colonnes utilisées : algo, n, time_ms, timeout (format de bench.hpp).
Les timeouts (timeout == 1) ne sont PAS tracés : on ne dessine pas de temps inventé.
Prérequis : pip install pandas matplotlib
"""
import sys
import pandas as pd
import matplotlib.pyplot as plt


def main(path):
    df = pd.read_csv(path)
    ok = df[df["timeout"] == 0]
    mean = ok.groupby(["algo", "n"], as_index=False)["time_ms"].mean()

    fig, ax = plt.subplots(figsize=(7, 4.5))
    for algo, g in mean.groupby("algo"):
        ax.plot(g["n"], g["time_ms"], marker="o", label=algo)
    ax.set_xlabel("Nombre d'objets n")
    ax.set_ylabel("Temps moyen (ms)")
    ax.set_yscale("log")
    ax.set_title("Temps d'exécution moyen par algorithme")
    ax.legend()
    ax.grid(True, which="both", alpha=0.3)
    fig.tight_layout()
    fig.savefig("results/time_vs_n.png", dpi=150)
    print("Graphe écrit dans results/time_vs_n.png")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    main(sys.argv[1])
