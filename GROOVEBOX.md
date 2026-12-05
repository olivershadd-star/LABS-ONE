# Groovebox · TONE par pad

## Choisir un instrument

Sélectionne un pad en **PAD MODE**, puis appuie sur **TONE**. Parcours le sélecteur avec la molette, un potentiomètre ou les flèches. Clique sur **Modular** ou **MS1**, ou valide avec **Entrée**. L’instrument se charge sur le pad et son éditeur occupe les deux écrans.

Dans Modular, les huit touches au-dessus des écrans ouvrent les huit slots. **Type** ajoute ou change le module, **Bypass** le désactive et **Déplacer →** le décale. **Shift** et une touche de slot déplacent le module directement. La vue MS1 donne accès à huit réglages des oscillateurs, du filtre et de l’enveloppe.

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
- MS1 reprend les formes BASIC et le filtre échelle de son moteur. Cet aperçu portable expose deux oscillateurs et huit réglages, avec quatre voix par pad. Les banques AKWF, les presets d’usine, la matrice de modulation et l’éditeur complet du VST3 restent dans MS1 autonome.
- Les nouvelles hauteurs par pad et les patches MS1 utilisent KICKLAB 22. Un kit contenant MS1 utilise KICKKIT 7. Groovebox ouvre les formats KICK antérieurs. Les projets Tone peuvent référencer les WAV placés près du projet par chemin relatif.

## Compilation

Depuis la racine, avec Visual Studio 2022 et le SDK Windows.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
Start-Process build/incremental-port/Release/Groovebox.exe -ArgumentList '--smoke-test' -Wait -PassThru
```

Le test d’interface génère une petite bibliothèque dans le dossier du binaire. Les sources et la provenance des deux moteurs figurent dans `experiments/kicklab/source/vendor/`.
