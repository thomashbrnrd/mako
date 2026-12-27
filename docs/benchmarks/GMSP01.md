# GMSP01 face à Dolphin

Produit par `tools/bench_dolphin.py GMSP01 --save` ; médiane (min–max). Méthode : en-tête du script.

## 2026-12-27 — Premier essai

Commit `c408597+`, Apple M4, Dolphin 2609.

**airstrip**

| | passages | instructions (M/image) | cycles (M/image) | cœurs rapides (% du temps) | images/s | durée d'image p50 (ms) | p99 (ms) | pire (ms) | CPU (% d'un cœur) | CPU (ms/image) | énergie CPU (mJ/image) | GPU (ms/image) | mémoire (Mo) | charge machine |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ours | 1 | 35.3 (35.3–35.3) | 18.7 (18.7–18.7) | 53.3 (53.3–53.3) | 30.0 (30.0–30.0) | 33.3 (33.3–33.3) | 36.7 (36.7–36.7) | 48.8 (48.8–48.8) | 25.9 (25.9–25.9) | 8.6 (8.6–8.6) | 6.2 (6.2–6.2) | 5.0 (5.0–5.0) | 944.9 (944.9–944.9) | 3.3 (3.3–3.3) |
| dolphin | 1 | 37.7 (37.7–37.7) | 24.0 (24.0–24.0) | 40.6 (40.6–40.6) | 30.0 (30.0–30.0) | 33.4 (33.4–33.4) | 43.9 (43.9–43.9) | 75.3 (75.3–75.3) | 31.0 (31.0–31.0) | 10.4 (10.4–10.4) | 7.2 (7.2–7.2) | 5.7 (5.7–5.7) | 794.6 (794.6–794.6) | 1.9 (1.9–1.9) |
