# Mode d'emploi de LABS ONE 0.13.0

Version d'essai pour Maschine+. Huit pistes, **A** à **H**, et les gestes de Maschine.

## Sortir d'une page

La sortie est écrite en jaune, en haut à droite.

- **Bouton tenu** (SCENE, PATTERN, EVENTS, VARIATION, DUPLICATE, SELECT, MUTE, SOLO, NOTE REPEAT) : relâche. **Bouton 1** garde la page ouverte, puis la ferme.
- **Autres pages** : le même bouton ouvre et ferme.
- **PLUG-IN** ramène toujours au départ.

## Premier rythme

1. Frappe un pad, puis **STEP** : les 16 pads sont les 16 pas de ce son.
2. **PLAY**.
3. **B**, choisis une machine avec l'encodeur, **CHARGER** (bouton 8).
4. **KEYBOARD**, puis **REC** et **PLAY** : ce que tu joues s'écrit.
5. **SHIFT + FILE** enregistre.

## Jouer et écrire

- **PAD MODE** un son par pad, **KEYBOARD** des notes, **CHORDS** des accords, **STEP** les pas.
- **Tiens un pas et tourne un potard** : ce pas seulement.
- **REC tenu** : la longueur. **SHIFT + REC** : décompte. **ERASE + REC** : remplace.
- **ERASE + un pad** pendant la lecture efface ses notes. **SHIFT + pad 1** annule, **pad 2** refait.
- **TAP** donne le tempo, **SHIFT + TAP** le métronome.
- **NOTE REPEAT** tenu : vitesses sur les boutons 5 à 8, VERROU sur le bouton 2.

## Scènes et chanson

- **PATTERN + un pad** : le pattern de la lettre choisie. Un pad éteint en commence un.
- **SCENE + un pad** : une scène, avec ses huit lignes. Un pad éteint en crée une, vide.
- **SCENE + bouton 3 (APPEND)**, puis les scènes dans l'ordre : la chanson se remplit.
- **SHIFT + SCENE** passe d'IDÉES à CHANSON. **SHIFT + RESTART** : en boucle ou jusqu'à la fin.
- **SHIFT + FOLLOW** : quand les scènes changent.

## Sons, effets, mixage

- **BROWSER** : les sons. **SHIFT + BROWSER** : les machines et les effets.
- **PLUG-IN** : les réglages sous les huit potards, **PAGE** pour la suite.
- **MIXER** : les niveaux. Encodeur vers le bas : les sons du KICK. Encodeur appuyé : la place gauche-droite.
- **AUTO tenu + un potard** écrit un mouvement, **ERASE + ce potard** l'efface. **MACRO tenu + un potard** le donne à une macro.
- **LOCK** retient les réglages, **LOCK** encore les rend.

## Sampling

**SAMPLING**, puis les boutons 1 à 4 :

1. **ENREGISTRER** : choisis un pad, bouton 5 pour démarrer et arrêter, bouton 6 pour annuler. PAGE : mode, seuil, moniteur.
2. **ÉDITER** : potards 1 et 2 pour le début et la fin, boutons 5 et 6 pour choisir quoi faire, 8 pour le faire.
3. **DÉCOUPER** : potard 1 la façon, potard 2 combien. Chaque pad joue sa tranche. Bouton 8, puis OK.
4. **ZONE** : quatre couches par pad.

## Bounce

**PAD MODE**, puis **SHIFT + bouton 6**. Potard 1 : 1, 2, 4 ou 8 mesures. Il part avec la mesure, il faut **PLAY**.

| Bouton | |
|---|---|
| 1 BOUNCE | l'audio va sur la première lettre vide, la piste reste ouverte |
| 2 FIGER | pareil, puis la piste dort et libère le processeur |
| 3 REPRENDRE | la construction revient |
| 4 REBOUNCER | refait l'audio à la même lettre |
| 5 AUDIO | revient au dernier rendu, sans les retouches |
| 8 ANNULER | arrête sans rien changer |

STOP, un changement de tempo ou un mute pendant l'enregistrement l'annulent aussi.

## Projets

**FILE** : nouveau, ouvrir, copie, enregistrer. **EXPORTER** : la chanson, la scène ou chaque piste, revenir à Maschine, éteindre.

Tes sons : un dossier `LABS ONE` sur la carte SD. Les projets sont dans `/ni/labs-one`.

## Compiler

```sh
cmake -S . -B build
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
bash experiments/kicklab/source/cartouches/construire.sh swarm travail cartouches
```

GCC 12.3 ou plus récent. Les sources reprises sont dans `NOTICES.md`.
