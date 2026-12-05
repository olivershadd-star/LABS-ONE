# Groovebox · aperçu TONE

Branche `groovebox` issue de KICK 1.0.0 (`e640e752ece28bfa42fd7c659a5ada3ecbb36781`). Le moteur DSP provient de Modular 1.7.0. Le commit Modular `0aa9a3c` ajoute des rapports et mesures à cette version.

## Essayer la démo Windows

1. Extraire le ZIP dans un dossier dédié et lancer `Groovebox.exe`.
2. Ouvrir `Groovebox-Demo.kicklab`, puis lancer **PLAY**. Le pad 1 joue le kick et le pad 16 la mélodie. L’arrangement **Song** enchaîne deux patterns.
3. En **PAD MODE**, sélectionner le pad 16, puis ouvrir **TONE**. Les huit touches au-dessus des écrans ouvrent les huit slots. **Type** ajoute ou change le module, **Bypass** le désactive, et **Déplacer →** décale le module. **Shift** et une touche de slot déplacent le module directement.
4. Enregistrer en **KEYBOARD** avec **REC** et **PLAY**, puis passer à **STEP** ou **SÉQ** pour éditer. Dans le **Track Mixer**, couper la piste 16 ou modifier son niveau. Enregistrer le projet sous un nouveau nom, le rouvrir, puis exporter le pattern et l’arrangement Song en WAV.

L’éditeur est aussi accessible depuis **MENU → Tone**. Dans l’éditeur, **Tab** change d’écran, **←/→** choisissent le potentiomètre et **↑/↓** le règlent. **Page précédente/suivante** change de slot. Avec **Shift**, ces touches déplacent le module. **Entrée** choisit Modular ou change le type du module. **Shift+Entrée** bascule le bypass. **F2** sélectionne Sample ou Modular, **F3** change l’onde et **F4** charge le preset suivant. **Échap** revient à l’accueil.

Les profils MIDI KICK s’utilisent depuis `profiles/`. Les touches Soft 1 à 8 et les Q-Links P1 à P8 appris pilotent le rack. En mode Keyboard, le MPK Mini joue les notes. Le LPD8 conserve ses affectations de groupes et de macros. La bibliothèque personnelle se place séparément dans `samples/`, à côté de l’exécutable.

## Périmètre de cet aperçu

- Quatre ondes internes, quatre voix par pad Modular, huit slots et trois types de modules disponibles (filtre, saturation, délai). Deux presets internes. L’import des presets et des sources WAV de Modular relève d’une étape ultérieure.
- Un pattern utilise la voie mélodique polyphonique de KICK, liée au pad source sélectionné, en parallèle des seize lignes Drum. Chaque Program porte ses patches. L’ordre, l’identité et le bypass des modules sont sauvegardés.
- Les projets et kits contenant un patch Tone utilisent respectivement KICKLAB 21 et KICKKIT 6. Les anciens formats sont lisibles. Un projet Tone référence par chemin relatif les WAV placés dans son dossier ou dans un sous-dossier. Les autres WAV conservent leurs chemins absolus.
- L’export pattern et Song passe par les mêmes inserts, niveaux et limiteur que la lecture. Il produit du WAV stéréo PCM 24 bits à 48 kHz.

## Compilation

Depuis la racine, avec Visual Studio 2022 et le SDK Windows.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
Start-Process build/incremental-port/Release/Groovebox.exe -ArgumentList '--smoke-test' -Wait -PassThru
```

Le test d’interface génère une petite bibliothèque dans le dossier du binaire. Lancer ce test depuis un dossier de build dédié. Les licences et sources de Modular et de ses dépendances DSP sont dans `experiments/kicklab/source/vendor/Modular/`.
