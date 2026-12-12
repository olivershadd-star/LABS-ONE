# Guide LABS ONE

[Télécharger le ZIP Windows x64](https://github.com/olivershadd-star/LABS-ONE/releases/latest/download/LABS-ONE-Windows-x64.zip)

## Choisir un instrument

Sélectionne un pad en **PAD MODE**, puis appuie sur **TONE**. Choisis l’instrument sur l’écran A et le preset sur l’écran B. Le clic sélectionne. **OPEN** ou **Entrée** applique le choix au pad et ouvre l’éditeur. Les flèches gauche et droite changent d’écran. La molette, les potentiomètres et les flèches haut et bas parcourent la liste de l’écran actif.

### Modular et ses bibliothèques

- **TONE → Modular → Source audio…** ouvre ta bibliothèque de samples sur l’écran B. Navigue dans les dossiers, écoute un WAV, puis clique sur **Injecter** ou double-clique sur le fichier. Si le pad a déjà un rack Modular, ses slots et réglages restent en place. Sinon, Modular démarre avec un rack vide.
- Depuis un rack ouvert, **Source → Bibliothèque de samples…** change l’audio du patch. **Source** permet aussi de choisir un WAV directement sur le PC, de boucler le sample ou de revenir à une source interne. Un fichier audio injecté est intégré au projet et au kit, dans la limite de 60 secondes et de 16 Mio par source. Modular mélange les deux canaux d’une source stéréo en mono à l’entrée du rack.
- Dans le navigateur, **SOURCE** permet de choisir le dossier actif et de le rescanner. **Gérer** permet d’importer, créer des dossiers, renommer, déplacer et retirer des WAV. Ce navigateur utilise la même bibliothèque que les pads de samples.
- **Presets / dossier…** choisit le dossier de presets Modular, le rescane, l’ouvre, importe des fichiers ou renomme le preset sélectionné. Les sous-dossiers sont inclus. **F5** actualise la liste. **Rack vide**, **Patch actuel du pad** et les presets d’usine restent disponibles. Sélectionne un preset .anksres ou une chaîne .ankschain, puis confirme avec **OPEN** ou **Entrée**.
- Dans le rack, les huit touches du haut sélectionnent les huit slots. **Type** affiche sur une page les **19 modules** et **Vide**. Clique sur le module puis valide avec **CHOISIR** ou **Entrée**. **Paramètres** fait défiler ses réglages. **Bypass** le désactive et **Déplacer →** le décale. **Maj** et une touche de slot le déplacent directement.

Dans MS1, les huit touches du haut ouvrent les pages **OSC, Sources, Filtres, ENV, LFO, Routes, Effets et Sortie**. Les deux oscillateurs partagent la page **OSC**, avec A à gauche et B à droite. Chaque page affiche seize réglages. Les huit potentiomètres pilotent la banque active sur les deux écrans. Clique sur **Banque 1** ou **Banque 2**, sur le réglage voulu, ou appuie sur **Entrée** pour changer de banque. Tu peux aussi régler chaque valeur avec la molette ou en faisant glisser le réglage. **Page précédente/suivante** change de page. **Maj + Page précédente/suivante** change de banque. Les encodeurs MIDI assignés aux Q-Links suivent la banque active.

**Échap** ferme l’éditeur. Pour enlever le synthé, ouvre **TONE** et choisis **Retirer l’instrument**, puis confirme avec **RETIRER** ou **Entrée**. Le pad retrouve son sample précédent, ou devient vide. Déposer un WAV sur le pad affecte ce WAV dès que son chargement réussit. La ligne conserve ses pas, ses hauteurs et ses réglages dans les deux cas.

## Séquencer un pad TONE

1. Sélectionne un pad et joue une note en **KEYBOARD**. Pour poser la dernière hauteur jouée sur la grille d’un pad TONE, passe en **STEP**. **REC** permet de saisir le jeu en temps réel.
2. En **STEP**, l’écran A choisit la piste et la mesure. Sur l’écran B, clique sur un des seize pas pour le créer ou sélectionner un pas existant. Le clic droit retire un pas. Les pads matériels restent utilisables pour basculer les pas.
3. En **STEP**, P5 choisit le pas, P6 règle sa vélocité, P7 règle le volume de la piste et P8 ajuste le swing de toute la séquence. **Groove** fait défiler 50, 55, 60 et 67 %. **Événements** ouvre les réglages détaillés. **HAUTEUR** permet de régler la note avec P5. P6, P7 et P8 pilotent alors la probabilité, le ratchet et la durée.

En **PAD MODE**, un clic droit sur un pad ouvre le menu des sons. **Effacer le son du pad** coupe immédiatement le sample ou le synthé de ce pad, en conservant ses pas et ses réglages. Le reste du morceau continue.

## Piano roll en mode Keyboard

- L’écran A garde la piste, la longueur du pattern et le choix de mesure. L’écran B montre le piano roll de la mesure. Le jeu enregistré avec **REC** apparaît sur la même grille.
- À la souris, clique sur une case pour ajouter une note, clique sur un bloc pour le sélectionner, glisse-le pour le déplacer et fais un clic droit pour le retirer. La molette au-dessus de la grille monte ou descend dans les notes.
- Avec l’encodeur 4D ou les flèches du clavier, déplace le curseur. Appuie sur l’encodeur ou sur **Entrée** pour sélectionner. Une deuxième pression déplace la note jusqu’au curseur. Avec **Maj**, un déplacement gauche/droite ou une rotation avance ou recule d’une mesure. Les touches de l’écran B permettent également de changer de mesure ou de registre.
- **P5 Longueur** et **P7 Fondu** s’expriment en doubles croches. **P6** règle la vélocité et **P8** le registre affiché. Pour une note de trois mesures qui décroît sur toute sa durée, règle **Longueur** et **Fondu** sur 48. Les réverbérations et delays en aval peuvent continuer après le fondu.
- Les pads **TONE** gardent une note par pas sur leur propre piste. La voie mélodique des samples et Keygroups accepte les notes superposées. Les réglages de durée étendue et de fondu utilisent le format projet KICKLAB 25.

## Quatre pistes indépendantes

- **PISTES** ouvre la vue des quatre voies. **1 · Rythmique** est la boîte à rythmes à seize pads. Un pad de cette piste peut toujours héberger Modular ou MS1.
- Sélectionne **TONE 2**, **TONE 3** ou **TONE 4** pour jouer un synthé dédié. **TONE** ouvre son instrument et ses presets. **KEYBOARD** revient au piano roll. Écris un accord à la souris ou joue sur les pads ou un clavier MIDI avec **REC**.
- Chaque piste a ses propres blocs **A–H**. Les huit touches A–H à l’écran et celles du LPD8 contrôlent la piste sélectionnée. Pendant la lecture, le nouveau bloc entre à la fin de la boucle de sa piste. Sur une piste Tone, les boutons **− / +** règlent de une à quatre mesures pour le bloc actif.
- **MIXER** ouvre le niveau des quatre voies. **P1–P4** règlent la rythmique et les trois synthés avant le master. Le clic droit sur **MIXER** ouvre le mixeur des seize pistes rythmiques. **Maj + MIXER** ouvre le mixeur des pads.
- Le projet mémorise les synthés dédiés, les blocs, les notes et les quatre niveaux (KICKLAB 28). Song enchaîne les blocs rythmiques pendant que chacun des trois synthés boucle sur son bloc actif. Lors d’un export STEMS avec des pistes Tone, trois WAV Tone-2 à Tone-4 s’ajoutent aux seize WAV des pads.

## Démo Windows

Extrais le ZIP dans un dossier dédié et lance `LabsOne.exe`. Ouvre `LABS-ONE-Demo.kicklab`, puis lance **PLAY**. La démo combine des samples et les pads 14, 15 et 16 en TONE. Le mode **Song** enchaîne deux patterns.

Les profils MIDI KICK s’utilisent depuis `profiles/`. Les touches Soft 1 à 8 et les Q-Links P1 à P8 appris pilotent l’éditeur.

## Menus Windows

La fenêtre s’ouvre centrée et redimensionnable, avec les commandes Windows de réduction, d’agrandissement et de fermeture. Les menus sont alignés à droite, sous la barre de titre.

- **Fichier** ouvre et enregistre les projets et les kits, et lance les exports audio.
- **Édition** copie et colle un pad, une mesure, un pattern ou un kit. Pour coller, sélectionne d’abord la destination. Le collage d’un pattern conserve le kit du pattern de destination. Le collage d’un kit crée un programme et l’affecte au pattern actif. Le menu permet aussi de renommer le pattern ou le programme actif.
- **MIDI** donne accès aux contrôleurs, aux affectations et aux profils MIDI. **Préférences** regroupe la sortie audio, l’apparence et la bibliothèque de samples.

## Encodeurs MIDI

Dans **MIDI → Affectations MIDI**, fais un clic droit sur **Rotation 4D** ou sur un Q-Link **P1–P16** pour choisir son mode. Pour un encodeur infini, règle l’encodeur en mode relatif dans le logiciel de configuration du contrôleur et choisis le format correspondant dans LABS ONE.

- **REL 1/127** reçoit notamment 1 dans un sens et 127 dans l’autre.
- **REL 63/65** reçoit notamment 65 dans un sens et 63 dans l’autre.
- **ABS cyclique** prend en charge les encodeurs qui envoient une valeur absolue et repassent de 127 à 0 ou de 0 à 127. Il réagit aussi aux messages répétés aux extrémités.
- **ABS** est le mode pour les contrôles à course bornée.

Dans le navigateur, le 4D peut faire défiler la liste en boucle dans les deux sens. Les profils existants sont relus et LABS ONE conserve le mode enregistré. Les anciens profils avec une rotation 4D absolue passent en **ABS cyclique**. Si ton contrôleur cesse d’envoyer des messages à 0 ou à 127, configure sa rotation en **relatif** pour continuer au-delà.

## LPD8 et arpégiateur

Sur la colonne de droite, les boutons **A–H** du LPD8 sont au-dessus des huit potentiomètres de macros. Clique sur une banque pour la sélectionner. Le clic droit conserve l’apprentissage MIDI. À gauche, **MENU**, **PADS**, **SÉQ**, les commandes de jeu et les éditeurs sont regroupés sous **AUTO / MACROS**.

**REPEAT** répète les frappes de pads. Le bouton **ARP** ouvre sur les deux écrans l’arpégiateur mélodique. Sur Maschine, **Maj + Note Repeat** ouvre également **ARP** si ces commandes sont assignées. Sélectionne un pad sonore puis maintiens plusieurs notes en **KEYBOARD**, ou un accord en **CHORDS**. **HOLD** maintient l’arpège après le relâchement. Le prochain accord prend sa place.

- **Écran A**. Choisis Montant, Descendant, Aller-retour, Retour-aller, Ordre joué, Aléatoire, Octaves syncopées ou Triolet accentué. P1 règle l’ordre, P2 la division (y compris les triolets), P3 les octaves et P4 la durée d’ouverture de chaque note.
- **Écran B**. Clique sur un des seize pas pour le choisir. Un clic droit ou **ACTIF / PAUSE** alterne note et silence. P5 règle le swing, P6 la longueur du motif, P7 la transposition du pas et P8 sa vélocité. **Maj + P8** règle la probabilité.
- **INSCRIRE** crée les notes éditables à partir de la mesure choisie, aux divisions **1/4, 1/8 et 1/16** de la grille du séquenceur. Les divisions plus fines et les triolets se jouent en live. Pour une inscription avec du swing, règle le swing du pattern dans **STEP**. Les réglages de l’arpégiateur sont sauvegardés par pattern (KICKLAB 26).

## Crossfader

Ouvre **CROSSFADER** sous les commandes de jeu ou utilise la commande MIDI **Scene**. Le panneau s’ouvre sur l’écran B.

- **Blocs A–H**. Choisis le bloc de gauche et prépare le bloc de droite. Si la lecture tourne, le bloc de droite démarre au début de la mesure suivante. Chaque bloc boucle à sa propre longueur et les deux suivent le même tempo. Le curseur dose leur signal avant le master et son limiteur. Même à fond d’un côté, l’autre bloc continue à tourner. Le pattern et le kit du bloc de droite sont pris à sa préparation. Après avoir édité ses notes ou ses sons, prépare de nouveau ce bloc pour appliquer les changements.
- **Scènes du pattern**. Ajuste le niveau des pistes, leur panoramique et les réglages des inserts, puis clique sur **Mémoriser la scène A**. Change les réglages et mémorise B. Le curseur fait évoluer ces valeurs sur le pattern qui joue. Un insert suit la scène quand il est du même type que celui mémorisé.
- Déplace le curseur à la souris ou avec **P5**. Pour assigner un vrai fader MIDI, fais un clic droit sur le curseur ou appuie sur **MIDI LEARN**, puis bouge un contrôle MIDI qui envoie un CC absolu. L’affectation est mémorisée sur le PC.
- Le projet conserve le mode, le bloc de droite, la position du curseur et les scènes (KICKLAB 27). La lecture Song et les exports de patterns restent des lectures individuelles des blocs. Le fondu de blocs s’utilise pendant le jeu en direct.

## Export audio

1. Ouvre **Fichier → Export audio** et choisis **Master stéréo** ou **Pistes séparées (stems)**.
2. Choisis **Pattern actif**, une **Banque A–H** ou **Clip complet (Song)**. Le clip suit l’ordre des blocs et leurs répétitions dans Song.
3. Pour le master, donne un nom au WAV. Pour les stems, choisis le dossier parent. LABS ONE y crée un nouveau dossier avec seize WAV, un par pad. Les exports de pattern et de banque ajoutent le nom de la piste, du sample ou du synthé lorsqu’il est disponible. Pour le clip, les fichiers suivent les numéros de pad sur toute la durée de l’arrangement.

Tous les WAV sont en stéréo PCM 24 bits à 48 kHz. Les stems démarrent au même point et ont la même durée, y compris les pads silencieux. Dans ton DAW, place-les tous au même point de départ. Ils gardent les inserts, le panoramique et le niveau des pistes, avant le volume et le limiteur du master. Le master inclut le volume et le limiteur. Le rendu s’arrête à la fin de la dernière mesure. Si un délai ou une réverbération doit sonner au-delà, ajoute un bloc vide à la fin du clip.

## Apparence

La surface LABS ONE utilise un fond uni, des gris métalliques et des noirs profonds. Le jaune indique la sélection ou l’activité. Le carmin signale notamment l’enregistrement et les alertes du master. **Préférences → Apparence** permet d’ajuster les couleurs du fond uni, des boutons et des pads au repos, puis de rétablir la palette de LABS ONE. La nouvelle palette est chargée par défaut à la place des anciens thèmes avec image de fond.

## Bibliothèque de samples

1. Ouvre **Préférences → Choisir le dossier de bibliothèque…** et sélectionne un dossier sur ton PC ou sur un disque externe.
2. Navigue dans ses sous-dossiers pour retrouver tes loops, one-shots et samples WAV. Reprends la même commande pour passer à une autre bibliothèque.
3. Après avoir ajouté, renommé ou retiré des fichiers dans l’Explorateur Windows, utilise **Préférences → Rescanner la bibliothèque** ou **F5** sur l’écran du navigateur. Les deux navigateurs ouverts relisent leur dossier.
4. **Revenir au dossier samples de LABS ONE** rétablit le dossier `samples/` près de l’application. **Parcourir un dossier temporairement…** permet de consulter un autre dossier le temps d’une session.

LABS ONE retient la dernière bibliothèque choisie sur le PC. Si un disque est absent au démarrage, l’application utilise le dossier `samples/`. Rebranche le disque et rescane pour retrouver le dossier mémorisé. Le changement de bibliothèque et le rescan laissent les samples déjà chargés sur les pads et les références des projets en place.

## Périmètre

- Modular reprend le moteur 1.7.0. Dix-neuf types de modules et huit slots. Quatre voix par pad. Les sources internes comprennent l’impact, quatre formes d’onde et un mode sans source externe pour les générateurs FM et Wavetable.
- L’éditeur MS1 de LABS ONE expose 128 réglages répartis sur ses huit pages. Cette intégration utilise les formes BASIC, quatre voix par pad et une matrice à quatre routes. Les presets du MS1 d’origine sont adaptés à cette intégration. Les banques AKWF et certains réglages restent propres au VST3, donc le rendu des presets peut différer.
- Les patches Modular enrichis utilisent KICKLAB 24 et KICKKIT 9. Les patches MS1 à huit pages utilisent KICKLAB 23 et KICKKIT 8. LABS ONE récupère les valeurs des huit anciens réglages MS1 à l’ouverture des projets KICKLAB 22 et des kits KICKKIT 7. Les formats KICK antérieurs restent lisibles. Les projets Tone peuvent référencer les WAV placés près du projet par chemin relatif.

## Compilation

Depuis la racine, avec Visual Studio 2022 et le SDK Windows.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
Start-Process build/incremental-port/Release/LabsOne.exe -ArgumentList '--smoke-test' -Wait -PassThru
```

Le test d’interface génère une petite bibliothèque dans le dossier du binaire. Les sources et la provenance des deux moteurs figurent dans `experiments/kicklab/source/vendor/`.
