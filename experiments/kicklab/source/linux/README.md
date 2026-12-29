# LABS ONE pour Linux et Maschine+

Version autonome, dessinée sur deux écrans de 480 × 272. `labs_linux.cpp` inclut
`src/windows.cpp`, et `compat/` fournit les fonctions Windows dont elle a besoin.
`maschine_panel.hpp` lit les pads, boutons, encodeurs et la bande tactile de
Maschine+ par USB, et commande ses lumières.

**État : testée sur un PC Linux avec une surface simulée, jamais encore sur une Maschine+.**

## Ce qui manque

- L'enregistrement depuis une entrée audio, la pression des pads et la pédale.
- L'éditeur de sample s'affiche sur les deux écrans, mais ne se règle qu'à la souris.
- Les images de fond.

## Compiler et essayer

```sh
cmake -S . -B build && cmake --build build -j4
(ulimit -s unlimited; ctest --test-dir build --output-on-failure)
./build/incremental-port/LabsOne-Linux --shot ecrans.png
```

Maschine+ a une glibc 2.35. Pour elle, compile sous Ubuntu 22.04 avec `g++-12`, comme
le fait `.github/workflows/labs-one.yml`. GCC 11.4 et les versions plus anciennes
gèrent mal les noms de fichiers accentués ; CMake écarte alors ce programme.

| Option ou variable | Rôle |
|---|---|
| `--framebuffer A,B` | Affiche les écrans, par exemple `/dev/fb0,/dev/fb1` (32 bits) |
| `--maschine-plus` | Écrans, surface et lumières de Maschine+ |
| `--panel-file FICHIER` | Surface simulée, pour les essais |
| `--mesure` | Temps de dessin des deux écrans |
| `--control FICHIER` | Lit les commandes dans un tube nommé, un fichier, ou `-` |
| `--shot`, `--shot-desktop` | Enregistre une image PNG puis quitte |
| `--list-buttons` | Donne le nom des boutons |
| `LABS_HOME` | Dossier des samples, kits, projets et réglages |
| `LABS_AUDIO` | Périphérique ALSA, `none`, ou `raw:FICHIER` |

## Commandes

Une par ligne. Elles s'ajoutent à la surface de Maschine+.

```
pad 1 110         pad 1 à 16, vélocité 0 à 127 ; 0 relâche
knob 3 -2         encodeur 1 à 8, nombre de crans
touch 3 1         doigt posé sur l'encodeur 3, 0 pour levé
strip 500         bande tactile, 0 à 1000
turn 1            encodeur principal
button browser    appui court ; « button shift 1 » puis « button shift 0 » pour maintenir
wait 500          attente en millisecondes
shot ecrans.png   image des deux écrans
print             état actuel
quit
```

## Composants tiers

Open Sans (Apache 2.0, voir `fonts/`), stb_truetype et stb_image_write (domaine
public ou MIT, voir la fin de chaque fichier).
