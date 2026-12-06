# LABS ONE · TONE par pad

## Choisir un instrument

Sélectionne un pad en **PAD MODE**, puis appuie sur **TONE**. Choisis l’instrument sur l’écran A et le preset sur l’écran B. Le clic sélectionne. **OPEN** ou **Entrée** applique le choix au pad et ouvre l’éditeur. Les flèches gauche et droite changent d’écran. La molette, les potentiomètres et les flèches haut et bas parcourent la liste de l’écran actif.

**Patch actuel du pad** rouvre le son déjà en place. Modular propose huit points de départ. Le bouton **Parcourir…** de l’écran B ajoute une création `.anksres` ou une chaîne `.ankschain` à la liste. Les fichiers placés dans `presets/Modular/` près de l’exécutable apparaissent aussi dans la liste. Les créations enregistrées avec un WAV ou un AIFF embarqué conservent cet audio dans le projet LABS ONE. Les presets d’usine MS1 sont adaptés aux fonctions du moteur MS1 intégré.

Dans Modular, les huit touches au-dessus des écrans ouvrent les huit slots. **Type** ouvre la liste des 19 modules. Choisis un module avec la molette, les flèches ou la souris, puis valide avec **CHOISIR** ou **Entrée**. **Vide** retire le module. **Paramètres** fait défiler les commandes détaillées du module. **Bypass** le désactive et **Déplacer →** le décale. **Shift** et une touche de slot déplacent le module directement.

Dans MS1, les huit touches du haut ouvrent les pages **OSC, Sources, Filtres, ENV, LFO, Routes, Effets et Sortie**. Les deux oscillateurs partagent la page **OSC**, avec A à gauche et B à droite. Chaque page affiche seize réglages. Les huit potentiomètres pilotent la banque active sur les deux écrans. Clique sur **Banque 1** ou **Banque 2**, sur le réglage voulu, ou appuie sur **Entrée** pour changer de banque. Tu peux aussi régler chaque valeur avec la molette ou en faisant glisser le réglage. **Page précédente/suivante** change de page. **Maj + Page précédente/suivante** change de banque. Les encodeurs MIDI assignés aux Q-Links suivent la banque active.

**Échap** ferme l’éditeur. Pour enlever le synthé, ouvre **TONE** et choisis **Retirer l’instrument**, puis confirme avec **RETIRER** ou **Entrée**. Le pad retrouve son sample précédent, ou devient vide. Déposer un WAV sur le pad affecte ce WAV dès que son chargement réussit. La ligne conserve ses pas, ses hauteurs et ses réglages dans les deux cas.

## Séquencer un pad TONE

1. Sélectionne le pad et joue une note en **KEYBOARD**. Pour poser la note jouée, passe en **STEP** et appuie sur les pas voulus. **REC** permet aussi de saisir le jeu en temps réel.
2. En **SÉQ**, clique sur un pas de la ligne du pad. Un clic sur une cellule vide crée un pas. Un clic droit retire un pas actif.
3. Sur l’écran B, appuie sur **HAUTEUR** et tourne **P5** pour changer la note du pas. Appuie à nouveau sur la même touche pour retrouver la vélocité sur P5. P6, P7 et P8 pilotent la probabilité, le ratchet et la durée.

Chaque pas porte une hauteur sur sa ligne. Les accords se jouent en direct et l’enregistrement d’un accord place sa première note sur le pas. Les pistes de pads et la voie mélodique des anciens projets restent disponibles au moteur.

## Démo Windows

Extrais le ZIP dans un dossier dédié et lance `LabsOne.exe`. Ouvre `LABS-ONE-Demo.kicklab`, puis lance **PLAY**. La démo combine des samples et les pads 14, 15 et 16 en TONE. Le mode **Song** enchaîne deux patterns. Les exports pattern et Song utilisent les mêmes inserts, niveaux et limiteur que la lecture, en WAV stéréo PCM 24 bits à 48 kHz.

Les profils MIDI KICK s’utilisent depuis `profiles/`. Les touches Soft 1 à 8 et les Q-Links P1 à P8 appris pilotent l’éditeur.

## Bibliothèque de samples

1. Ouvre **BROWSER → SOURCE → Choisir ma bibliothèque…** et sélectionne un dossier sur ton PC ou sur un disque externe.
2. Navigue dans ses sous-dossiers pour retrouver tes loops, one-shots et samples WAV. Reprends la même commande pour passer à une autre bibliothèque.
3. Après avoir ajouté, renommé ou retiré des fichiers dans l’Explorateur Windows, utilise **SOURCE → Rescanner la bibliothèque** ou **F5** sur l’écran du navigateur. Les deux navigateurs ouverts relisent leur dossier.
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
