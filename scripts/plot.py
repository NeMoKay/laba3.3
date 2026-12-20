import pandas as pd
import matplotlib.pyplot as plt

df = pd.read_csv("benchmark.csv")

fig, axes = plt.subplots(1, 2, figsize=(12, 4.8), dpi=150)

ax = axes[0]
ax.plot(df["N"], df["Simple_ms"], marker="o", linewidth=2, markersize=5, color="tab:blue", label="DijkstraSimple O(V² + E)")
ax.plot(df["N"], df["Heap_ms"], marker="s", linewidth=2, markersize=5, linestyle="--", color="tab:orange", label="DijkstraHeap O((V + E) log V)")
ax.set_title("Дейкстра: простая и с кучей", fontsize=11, pad=10)

ax = axes[1]
ax.plot(df["N"], df["Heap_ms"], marker="s", linewidth=2, markersize=5, linestyle="--", color="tab:orange", label="DijkstraHeap O((V + E) log V)")
ax.plot(df["N"], df["Components_ms"], marker="^", linewidth=2, markersize=5, color="tab:green", label="ConnectedComponents O(V + E)")
ax.set_title("Дейкстра с кучей и компоненты связности", fontsize=11, pad=10)

for ax in axes:
    ax.set_xlabel("Количество вершин N", fontsize=10)
    ax.set_ylabel("Время (мс)", fontsize=10)
    ax.grid(True, linestyle=":", alpha=0.6)
    ax.spines["top"].set_visible(False)
    ax.spines["right"].set_visible(False)
    ax.legend(frameon=False, fontsize=9)

plt.tight_layout()
plt.show()
