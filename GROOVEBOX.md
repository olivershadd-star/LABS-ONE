# Groovebox · TONE par pad

## Choisir un instrument

Sélectionne un pad en **PAD MODE**, puis appuie sur **TONE**. Parcours le sélecteur avec la molette, un potentiomètre ou les flèches. Clique sur **Modular** ou **MS1**, ou valide avec **Entrée**. L’instrument se charge sur le pad et son éditeur occupe les deux écrans.

Dans Modular, les huit touches au-dessus des écrans ouvrent les huit slots. **Type** ajoute ou change le module, **Bypass** le désactive et **Déplacer →** le décale. **Shift** et une touche de slot déplacent le module directement. Dans MS1, les huit touches du haut ouvrent les pages **OSC, Sources, Filtres, ENV, LFO, Routes, Effets et Sortie**. Les deux oscillateurs partagent la page **OSC**, avec A sur l’écran gauche et B sur l’écran droit.

Chaque page affiche seize réglages, huit répartis sur chacun des deux écrans. Les huit potentiomètres pilotent la colonne de la **banque** sélectionnée sur les deux écrans. Clique sur **Banque 1** ou **Banque 2**, sur le réglage voulu, ou appuie sur **Entrée** pour changer de banque. Tu peux aussi régler chaque valeur avec la molette ou en faisant glisser le réglage. **Page précédente/suivante** change de page. **Maj + Page précédente/suivante** change de banque. Les encodeurs MIDI assignés aux Q-Links suivent la banque active.

La page **Routes** relie un LFO, une enveloppe, la vélocité ou le clavier à un paramètre sonore. La page **Effets** donne accès au chorus, au délai, au phaser et à la réverbération. **Sortie** regroupe notamment la distorsion, l’unison et la compression.

**Échap** ferme l’éditeur. Pour enlever le synthé, ouvre **TONE** et choisis **Retirer l’instrument**. Le pad retrouve son sample précédent, ou devient vide. Déposer un WAV sur le pad affecte ce WAV dès que son chargement réussit. La ligne conserve ses pas, ses hauteurs et ses réglages dans les deux cas.

## Séquencer un pad TONE

1. Sélectionne le pad et joue une note en **KEYBOARD**. Pour poser la note jouée, passe en **STEP** et appuie sur les pas voulus. **REC** permet aussi de saisir le jeu en temps réel.
2. En **SÉQ**, clique sur un pas de la ligne du pad. Un clic sur une cellule vide crée un pas. Un clic droit retire un pas actif.
3. Sur l’écran B, appuie sur **HAUTEUR** et tourne **P5** pour changer la note du pas. Appuie à nouveau sur la même touche pour retrouver la vélocité sur P5. P6, P7 et P8 pilotent la probabilité, le ratchet et la durée.

Chaque pas porte une hauteur sur sa ligne. Les accords se jouent en direct et l’enregistrement d’un accord place sa première note sur le pas. Les pistes de pads et la voie mélodique des anciens projets restent disponibles au moteur.

## Démo Windows

Extrais le ZIP dans un dossier dédié et lance `Groovebox.exe`. Ouvre `Groovebox-Demo.kicklab`, puis lance **PLAY**. La démo combine des samples et les pads 14, 15 et 16 en TONE. Le mode **Song** enchaîne deux patterns. Les exports pattern et Song utilisent les mêmes inserts, niveaux et limiteur que la lecture, en WAV stéréo PCM 24 bits à 48 kHz.

Les profils MIDI KICK s’utilisent depuis `profiles/`. Les touches Soft 1 à 8 et les Q-Links P1 à P8 appris pilotent l’éditeur. La bibliothèque personnelle se place séparément dans `samples/`, à côté de l’exécutable.

## Périmètre

- Modular reprend le moteur 1.7.0. Quatre ondes internes, quatre voix par pad et huit slots. Filtre, saturation et délai sont disponibles.
- L’éditeur MS1 de Groovebox expose 128 réglages répartis sur ses huit pages. Cette intégration utilise les formes BASIC, quatre voix par pad et une matrice à quatre routes. Les banques AKWF, les presets d’usine et certains réglages du VST3 restent propres à MS1 autonome.
- Les patches MS1 à huit pages utilisent KICKLAB 23 et KICKKIT 8. Groovebox récupère les valeurs des huit anciens réglages MS1 à l’ouverture des projets KICKLAB 22 et des kits KICKKIT 7. Les formats KICK antérieurs restent lisibles. Les projets Tone peuvent référencer les WAV placés près du projet par chemin relatif.

## Compilation

Depuis la racine, avec Visual Studio 2022 et le SDK Windows.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
Start-Process build/incremental-port/Release/Groovebox.exe -ArgumentList '--smoke-test' -Wait -PassThru
```

Le test d’interface génère une petite bibliothèque dans le dossier du binaire. Les sources et la provenance des deux moteurs figurent dans `experiments/kicklab/source/vendor/`.
