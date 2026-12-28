# GZLP01 face à Dolphin

Produit par `tools/bench_dolphin.py GZLP01 --save` ; médiane (min–max). Méthode : en-tête du script.

## 2026-12-27 — Premier essai

Commit `c408597+`, Apple M4, Dolphin 2609.

**story**

| | passages | instructions (M/image) | cycles (M/image) | cœurs rapides (% du temps) | images/s | durée d'image p50 (ms) | p99 (ms) | pire (ms) | CPU (% d'un cœur) | CPU (ms/image) | énergie CPU (mJ/image) | GPU (ms/image) | mémoire (Mo) | charge machine |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ours | 1 | 75.7 (75.7–75.7) | 26.2 (26.2–26.2) | 50.6 (50.6–50.6) | 29.9 (29.9–29.9) | 33.3 (33.3–33.3) | 34.5 (34.5–34.5) | 49.8 (49.8–49.8) | 33.9 (33.9–33.9) | 11.3 (11.3–11.3) | 11.0 (11.0–11.0) | 3.6 (3.6–3.6) | 803.9 (803.9–803.9) | 2.9 (2.9–2.9) |
| dolphin | 1 | 76.8 (76.8–76.8) | 29.6 (29.6–29.6) | 92.0 (92.0–92.0) | 30.0 (30.0–30.0) | 33.4 (33.4–33.4) | 36.2 (36.2–36.2) | 49.6 (49.6–49.6) | 33.7 (33.7–33.7) | 11.3 (11.3–11.3) | 18.1 (18.1–18.1) | 5.0 (5.0–5.0) | 914.8 (914.8–914.8) | 3.8 (3.8–3.8) |
