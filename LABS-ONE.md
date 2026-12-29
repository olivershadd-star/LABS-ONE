# Mode d'emploi de LABS ONE 0.10.0

LABS ONE est une groovebox. Tu montes un morceau avec des **pistes** ; chaque piste a un **instrument**, une **chaîne de modules** et une voie de mixage. La même application tourne sur Windows et sur Maschine+.

C'est une version d'essai.

## Démarrer

**Windows.** Décompresse `LABS-ONE-Windows-x64.zip` et lance `LabsOne.exe`. Garde les dossiers qui l'accompagnent. **FILE → Ouvrir un projet** ouvre `LABS-ONE-Demo.labsone`, puis **PLAY**.

**Maschine+.** Il faut l'image développeur de Native Instruments sur une clé USB. Décompresse `LABS-ONE-Maschine-Plus.zip` et suis `LISEZ-MOI.txt`.

## Les deux écrans

Les huit boutons du haut et les huit potards **P1 à P8** agissent sur ce qui est affiché juste à côté d'eux. À la souris, tout se clique, et la molette tourne les potards.

| Page | Sur le PC | Sur Maschine+ |
|---|---|---|
| Pistes et chaîne | **PISTES**, ou le logo | **CHANNEL** |
| Réglages du module | clic sur le module | **PLUG-IN** |
| Mixeur des pistes | **MIXER** | **MIXER** |
| Menu de toutes les pages | **MENU** | Retour depuis PISTES |

## Pistes

- **PISTE +** ajoute une piste. Il y en a huit au maximum.
- **Drum Kit** : seize pads, un son par pad.
- **Sampler** : un seul son, joué en notes. Les pads deviennent un clavier.
- **BROWSER** charge les samples sur la piste choisie. Pour un Sampler, le son va sur le premier pad et sert dans les huit blocs.
- **P1** change de piste, **P2** règle son niveau, **P3** son panoramique, **P4** son bloc.
- Avec **SHIFT**, les boutons deviennent **INSTRUMENT**, **RENOMMER**, **RETIRER** et **A-H : PISTE / TOUT**.

La piste 1 mène le tempo. Elle ne peut pas être retirée.

### Blocs A à H

Chaque piste a ses huit blocs, de la longueur que tu veux. Pendant la lecture, un nouveau bloc entre à la fin de la boucle de sa piste. **A-H : TOUT** change le bloc de toutes les pistes à la fois. **SHIFT + A à H** choisit la piste.

En **Song**, toutes les pistes passent ensemble au bloc de chaque étape.

## Modules

Chaque piste a six emplacements, traversés de gauche à droite.

1. Sur l'écran B, choisis un emplacement vide.
2. À gauche, choisis le module. À droite, son modèle.
3. Règle-le avec P1 à P8.

| Module | Modèles |
|---|---|
| **Filtre** | Multimode (MODULAR) · Échelle, Diode, MS-20, SEM (MORPHOR) |
| **Disto** | Saturation, Saturation à mémoire, Waveshaper (MODULAR) · Octave Fuzz (ANKS FX SUITE) |
| **EQ** | EQ 4 bandes (MODULAR) · Baxandall (KICK) |
| **Delay** | Delay (MODULAR) · Tape Delay (KICK) · Reverse Delay (RMC7) |
| **Reverb** | Chamber, Galactic (KICK) · Ressort (MORPHOR) |
| **Chorus** | Chorus (MODULAR) · Stéréo (KICK) |

- **MODÈLE** passe au modèle suivant, **COUPER** met le module hors circuit, **SHIFT + DÉPLACER** change sa place.
- **MOUVEMENT** fait bouger un réglage tout seul : sinus, triangle, dent, carré, hasard, ou l'enveloppe du son. La vitesse va de 8 mesures à 1/32 et suit le tempo. **CIBLE** choisit le réglage qui bouge. **SORTIE** règle le volume du module.

Les 200 effets de KICK restent disponibles sur chaque pad, avec **PERFORM / FX**.

## Processeur

La jauge **CPU** montre la part du temps de calcul utilisée. Chaque piste affiche la sienne. Vert : à l'aise. Orange : au-dessus de 60 %. Rouge : au-dessus de 85 %. **Retards** compte les moments où le son n'a pas été prêt à temps.

Un module coupé calcule encore ; un emplacement vide ne coûte rien. Un module qui ne reçoit plus de son s'endort après six secondes.

## Jouer et écrire

- **PAD MODE** joue les pads, **KEYBOARD** des notes, **CHORDS** des accords.
- **STEP** écrit pas par pas : les seize pads sont les seize pas. **EVENTS** règle la vélocité, la probabilité, les répétitions et la durée.
- **REC** puis **PLAY** enregistre ton jeu sur la piste affichée.
- **NOTE REPEAT** répète un pad, ou arpège les notes tenues en KEYBOARD.
- **BLOC A / BLOC B** et la bande tactile font glisser la piste d'un bloc à l'autre.
- **SONG EDITOR** enchaîne les blocs.

## Maschine+

- Les pads, boutons, encodeurs, la bande tactile et les lumières répondent directement.
- Pose un doigt sur un encodeur : son réglage s'allume et grossit.
- **A à H** clignotent quand un bloc attend son tour. En tenant **SHIFT**, ils prennent la couleur des pistes.
- Les blocs, les pas et les notes s'allument dans la couleur de la piste.
- **FILE → Éteindre la Maschine+** éteint proprement la machine.
- Tes samples vont dans `/data/labs-one/samples`, tes projets sont dans `/data/labs-one`.

Pas encore branché : l'entrée audio, la pression des pads, la pédale et l'éditeur de sample aux encodeurs.

## Projets

- Un projet finit par `.labsone`. Les samples rangés à côté de lui sont retrouvés si tu déplaces tout le dossier, y compris entre le PC et la Maschine+.
- **FILE** exporte le bloc en cours ou la Song en WAV stéréo 24 bits, avec toutes les pistes.

### Projets de LABS ONE 0.9 et de KICK

Les fichiers `.kicklab` et `.kickPrj` s'ouvrent. L'enregistrement crée un nouveau fichier `.labsone` ; l'ancien n'est jamais modifié.

Les synthés **Modular** et **MS1** de la 0.9 ne sont pas encore dans LABS ONE. Leurs notes sont gardées sur des pistes Sampler, sans son. Rouvre l'ancien fichier quand ces instruments seront revenus. En attendant, la version 0.9.0 reste téléchargeable.

## Compiler

```sh
cmake -S . -B build
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
```

Windows : Visual Studio 2022. Linux : GCC 12.3 ou plus récent. Les détails de la version Maschine+ sont dans `experiments/kicklab/source/linux/README.md`, les sources reprises dans `NOTICES.md`.
