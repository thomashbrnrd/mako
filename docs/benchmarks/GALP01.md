# GALP01 face à Dolphin

Produit par `tools/bench_dolphin.py GALP01 --save` ; médiane (min–max). Méthode : en-tête du script.

## 2026-12-25 — 2026-12-25, first measure, one run

Commit `c1e8421+`, Apple M4, Dolphin 2609.

**fight**

| | passages | instructions (M/image) | cycles (M/image) | cœurs rapides (% du temps) | images/s | durée d'image p50 (ms) | p99 (ms) | pire (ms) | CPU (% d'un cœur) | CPU (ms/image) | énergie CPU (mJ/image) | GPU (ms/image) | mémoire (Mo) | charge machine |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ours | 1 | 31.7 (31.7–31.7) | 16.0 (16.0–16.0) | 21.1 (21.1–21.1) | 60.0 (60.0–60.0) | 16.7 (16.7–16.7) | 18.1 (18.1–18.1) | 21.2 (21.2–21.2) | 44.5 (44.5–44.5) | 7.4 (7.4–7.4) | 3.0 (3.0–3.0) | 3.7 (3.7–3.7) | 944.7 (944.7–944.7) | 2.5 (2.5–2.5) |
| dolphin | 1 | 25.3 (25.3–25.3) | 9.7 (9.7–9.7) | 83.1 (83.1–83.1) | 58.2 (58.2–58.2) | 16.6 (16.6–16.6) | 20.0 (20.0–20.0) | 403.6 (403.6–403.6) | 28.3 (28.3–28.3) | 4.9 (4.9–4.9) | 5.1 (5.1–5.1) | 3.0 (3.0–3.0) | 807.9 (807.9–807.9) | 1.5 (1.5–1.5) |

## 2026-12-26 — code chargé traduit, profil de jeu, pipelines retrouvés d'un coup

Commit `60aa779+`, Apple M4, Dolphin 2609.

**fight**

| | passages | instructions (M/image) | cycles (M/image) | cœurs rapides (% du temps) | images/s | durée d'image p50 (ms) | p99 (ms) | pire (ms) | CPU (% d'un cœur) | CPU (ms/image) | énergie CPU (mJ/image) | GPU (ms/image) | mémoire (Mo) | charge machine |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ours | 1 | 27.5 (27.5–27.5) | 16.0 (16.0–16.0) | 0.9 (0.9–0.9) | 60.0 (60.0–60.0) | 16.6 (16.6–16.6) | 18.1 (18.1–18.1) | 18.8 (18.8–18.8) | 49.8 (49.8–49.8) | 8.3 (8.3–8.3) | 1.5 (1.5–1.5) | 3.4 (3.4–3.4) | 953.7 (953.7–953.7) | 2.3 (2.3–2.3) |
| dolphin | 1 | 24.8 (24.8–24.8) | 10.1 (10.1–10.1) | 67.7 (67.7–67.7) | 59.9 (59.9–59.9) | 16.6 (16.6–16.6) | 19.4 (19.4–19.4) | 20.1 (20.1–20.1) | 34.5 (34.5–34.5) | 5.8 (5.8–5.8) | 3.4 (3.4–3.4) | 3.4 (3.4–3.4) | 801.0 (801.0–801.0) | 2.4 (2.4–2.4) |

## 2026-12-26 — Commandes GX groupées, points sûrs tranquilles, pipelines allégés

Commit `f76649a+`, Apple M4, Dolphin 2609.

**fight**

| | passages | instructions (M/image) | cycles (M/image) | cœurs rapides (% du temps) | images/s | durée d'image p50 (ms) | p99 (ms) | pire (ms) | CPU (% d'un cœur) | CPU (ms/image) | énergie CPU (mJ/image) | GPU (ms/image) | mémoire (Mo) | charge machine |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ours | 3 | 23.7 (23.7–23.8) | 13.0 (11.8–14.4) | 24.8 (0.5–45.0) | 60.0 (60.0–60.0) | 16.7 (16.6–16.7) | 18.1 (18.0–18.8) | 19.1 (18.5–27.0) | 36.4 (32.2–44.8) | 6.1 (5.4–7.5) | 3.2 (1.4–3.2) | 3.0 (2.9–3.3) | 940.1 (939.5–942.8) | 3.1 (2.7–3.2) |
| dolphin | 3 | 26.7 (25.2–27.9) | 12.4 (9.7–14.7) | 65.5 (29.2–86.5) | 59.9 (58.4–59.9) | 16.7 (16.7–16.7) | 19.3 (18.8–19.4) | 34.2 (20.5–369.3) | 31.0 (29.5–31.7) | 5.3 (4.9–5.3) | 6.0 (4.5–6.8) | 2.8 (2.0–7.8) | 808.3 (764.6–811.8) | 2.2 (2.0–3.0) |
