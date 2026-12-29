# KICK pour Linux et Maschine+

Version autonome de KICK, dessinée sur deux écrans de 480 × 272. Elle utilise le
même moteur et la même interface que la version Windows : `kick_linux.cpp` inclut
`src/windows.cpp`, et `compat/` fournit les fonctions Windows dont elle a besoin.

**État : testée sur un PC Linux, jamais encore sur une Maschine+.**

## Ce qui marche

- Les deux écrans, avec les boutons contextuels en haut de chacun.
- Les menus, messages, choix de fichiers et saisies de nom, en pages sur l'écran.
- La sortie audio ALSA, et les entrées et sorties MIDI du noyau.
- Les commandes de la surface, reçues sous forme de texte.

## Ce qui manque

- La lecture directe des pads, boutons et encodeurs de Maschine+, et leurs LED.
- L'enregistrement depuis une entrée audio.
- L'éditeur de sample s'affiche sur les deux écrans, mais ne se règle qu'à la souris.
- Les images de fond.

## Compiler et essayer

```sh
cmake -S experiments/kicklab/source -B build && cmake --build build -j4
(ulimit -s unlimited; ctest --test-dir build --output-on-failure)
./build/KickLab-Linux --shot ecrans.png
```

Maschine+ a une glibc 2.35. Pour elle, compile sous Ubuntu 22.04 avec `g++-12`, comme
le fait `.github/workflows/kicklab-linux.yml`. GCC 11.4 et les versions plus anciennes
gèrent mal les noms de fichiers accentués ; CMake écarte alors ce programme.

| Option ou variable | Rôle |
|---|---|
| `--framebuffer A,B` | Affiche les écrans, par exemple `/dev/fb0,/dev/fb1` (32 bits) |
| `--control FICHIER` | Lit les commandes dans un tube nommé, un fichier, ou `-` |
| `--shot`, `--shot-desktop` | Enregistre une image PNG puis quitte |
| `--list-buttons` | Donne le nom des boutons |
| `KICK_HOME` | Dossier des samples, kits, projets et réglages |
| `KICK_AUDIO` | Périphérique ALSA, `none`, ou `raw:FICHIER` |

## Commandes

Une par ligne. Un pilote pour la surface de Maschine+ n'aura qu'à les produire.

```
pad 1 110         pad 1 à 16, vélocité 0 à 127 ; 0 relâche
knob 3 -2         encodeur 1 à 8, nombre de crans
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
