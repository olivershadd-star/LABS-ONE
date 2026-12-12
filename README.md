# LABS ONE

**[Télécharger la dernière version pour Windows x64](https://github.com/olivershadd-star/LABS-ONE/releases/latest/download/LABS-ONE-Windows-x64.zip)** · [Versions et notes de publication](https://github.com/olivershadd-star/LABS-ONE/releases)

LABS ONE est une groovebox portable à seize pads. Joue tes samples, charge **Modular** ou **MS1** dans **TONE**, construis ton morceau pas par pas et exporte le master ou les pistes séparées en WAV.

## Démarrer

1. Extrais le ZIP dans un dossier et lance `LabsOne.exe`.
2. Ouvre `LABS-ONE-Demo.kicklab` et appuie sur **PLAY**. La démo associe samples et synthés sur plusieurs pads.
3. En **PAD MODE**, sélectionne un pad et ouvre **TONE**. Choisis **Modular** ou **MS1** à gauche et le preset à droite, puis valide avec **OPEN** ou **Entrée**.
4. Joue une note en **KEYBOARD**, puis passe en **STEP** pour la poser. En **SÉQ**, sélectionne un pas et utilise **HAUTEUR** et **P5** pour changer sa note.

Le ZIP contient l’exécutable, la démo, ses samples et le guide. Garde le dossier `demo-kit` près du fichier de démo pour que le projet retrouve les sons.

[Mode d’emploi complet](LABS-ONE.md), avec les commandes des deux écrans, les huit pages de MS1, le rack Modular, le retour à un sample et l’export WAV.

La surface adopte un fond uni noir et gris métallique, avec des repères jaune vif et carmin. La fenêtre Windows reste redimensionnable.

## Ta bibliothèque de samples

Dans **Préférences → Choisir le dossier de bibliothèque…**, sélectionne un dossier de loops, samples ou one-shots. Tu peux changer de dossier à tout moment. **Rescanner la bibliothèque** ou **F5** actualise les fichiers visibles. [Détails dans le mode d’emploi](LABS-ONE.md#bibliothèque-de-samples)

## Quatre pistes

La piste 1 garde les seize pads rythmiques. Les pistes 2, 3 et 4 ont chacune un synthé, huit blocs A–H et un piano roll polyphonique. **MIXER** dose les quatre voies avant le master. [Mode d’emploi des quatre pistes](LABS-ONE.md#quatre-pistes-indépendantes)

## Charger un sample dans Modular

Dans **TONE → Modular → Source audio…**, parcours la bibliothèque de samples et injecte le WAV sélectionné. La commande **Presets / dossier…** gère le dossier des presets et des chaînes Modular. Dans le rack, **Type** affiche les 19 modules disponibles. [Mode d’emploi de Modular](LABS-ONE.md#modular-et-ses-bibliothèques)

## Jouer et écrire à la souris

**STEP** permet de saisir les seize pas directement sur l’écran B. **KEYBOARD** ouvre le piano roll pour placer et déplacer les notes, éditer les prises live et régler leur longueur, leur vélocité et leur fondu. En **PAD MODE**, le menu contextuel permet d’effacer le son d’un pad pendant la lecture. [Commandes du piano roll](LABS-ONE.md#piano-roll-en-mode-keyboard)

## Arpégiateur

**ARP** ouvre deux écrans pour choisir un contour ou un preset, régler l’ordre, la vitesse, les octaves et le gate, et programmer un motif de 16 pas. **INSCRIRE** transforme le motif en notes éditables aux divisions prises en charge par la grille. [Commandes de l’arpégiateur](LABS-ONE.md#lpd8-et-arpégiateur)

## Encodeur 4D et Q-Links

Le 4D sait parcourir une liste en boucle. Les modes relatifs et absolu cyclique sont configurables dans les affectations MIDI. [Configurer un encodeur infini](LABS-ONE.md#encodeurs-midi)

## Crossfader

Fais tourner deux blocs à la fois et dose leur mix sur l’écran B, ou fais évoluer les réglages d’un pattern entre deux scènes. Le curseur fonctionne à la souris, sur P5 ou avec un fader MIDI assigné. [Mode d’emploi du crossfader](LABS-ONE.md#crossfader)

## Édition et export

Le menu **Édition** regroupe la copie, le collage et le renommage. Dans **Fichier → Export audio**, choisis le master ou les stems, puis le pattern actif, une banque A–H ou le clip complet assemblé dans Song. Les stems sont des fichiers WAV stéréo 24 bits à 48 kHz alignés sur le même départ. [Mode d’emploi de l’export](LABS-ONE.md#export-audio)

## Sources et versions

LABS ONE reprend Groovebox, dérivée de KICK. Les versions autonomes de [Modular](https://github.com/olivershadd-star/MODULAR) et [MS1](https://github.com/olivershadd-star/MS1) vivent dans leurs propres dépôts. Les sources intégrées et les notices sont dans [vendor](experiments/kicklab/source/vendor).

Le [guide de compilation](LABS-ONE.md#compilation) explique comment construire LABS ONE. Un tag `labs-one-vX.Y.Z` déclenche le build Windows, les tests du moteur et de l’interface, puis la publication du ZIP. Le lien en haut de ce README pointe vers la dernière version publiée.

## Attribution / Paternité

**Aniki Shad / ANKS Labs — LABS-ONE.** Si vous réutilisez les contributions originales d'ANKS Labs lorsque la licence le permet, merci de citer leur auteur et [le projet source](https://github.com/olivershadd-star/LABS-ONE). Respectez les licences et crédits des tiers. Cette mention ne change pas la licence du dépôt.

If you reuse original ANKS Labs contributions where permitted, please credit **Aniki Shad / ANKS Labs** and link to the original project. Preserve third-party notices and applicable licences. This notice does not grant additional rights or change the project's licence.
