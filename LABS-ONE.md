# Mode d'emploi de LABS ONE 0.12.0

LABS ONE est une groovebox à huit pistes, de **A** à **H**. Chaque piste a une **machine**, une **chaîne d'effets** et une voie de mixage. Le même programme tourne sur Windows et sur Maschine+.

C'est une version d'essai.

## Démarrer

**Windows.** Décompresse `LABS-ONE-Windows-x64.zip` et lance `LabsOne.exe`. Garde les dossiers qui l'accompagnent : `cartouches` contient les machines. La façade se joue à la souris : clic sur les boutons, glisser vers le haut ou la molette sur les potards. Un clic droit garde un bouton enfoncé, pour SHIFT par exemple.

**Maschine+.** Mets **SSH** sur **ON** dans **SETTINGS → SYSTEM → ADVANCED**, décompresse `LABS-ONE-Maschine-Plus.zip` et ouvre `LABS-ONE-Maschine.exe` sur le PC. LABS ONE s'installe dans la machine, sans toucher au système de NI.

## Le principe

- **Les huit potards** règlent ce qui est écrit juste au-dessus d'eux.
- **Les huit boutons du haut** font ce qui est écrit sous eux.
- **L'encodeur vers la gauche et la droite** passe d'un module à l'autre dans la chaîne.
- **PAGE** passe d'une page à l'autre dans ce module.
- **SHIFT + un potard** règle finement.

## Pistes et machines

- Une **lettre** choisit sa piste. Une lettre vide ouvre la liste des machines : tourne l'encodeur, puis **CHARGER**.
- **SHIFT + BROWSER** change la machine, ou l'effet choisi.
- **BROWSER** ouvre les sons de la machine, rangés par famille. Tu tournes, tu entends. **ANNULER** rend le son d'avant.
- Sur KICK et SAMPLER, **BROWSER** ouvre tes samples : carte SD, clé USB, dossiers.

| Machine | Ce que c'est |
|---|---|
| **KICK** | 16 pads, un son par pad, quatre effets par pad |
| **SAMPLER** | un son joué en notes |
| **SWARM** | essaims d'oscillateurs, 41 sons |
| **MORPHOR** | leads et mélodies, 22 sons |
| **MODULAR** | synthé modulaire, 230 sons |
| **MODULE-SXT** | moteur Surge, 251 sons |
| **RMC7** | synthé de la groovebox, 328 sons |
| **RMC7 Batterie** | 16 pads, 20 kits |
| **BBD LAB** | ligne à étages, à explorer |

## Effets

1. **PLUG-IN**, puis l'encodeur vers la droite jusqu'à la place libre, le **+**.
2. Appuie sur l'encodeur, ou **SHIFT + BROWSER**. À gauche l'étagère, à droite l'effet.
3. Tourne : tu l'entends tout de suite. **GARDER** ou **ANNULER**.

**PAR GENRE** range tous les effets ensemble, sans tenir compte de la machine d'où ils viennent. Tiens **SHIFT** : les boutons du haut déplacent, coupent ou retirent l'effet choisi.

Les **platines** de BEAT JUGGLING font le passe-passe sur la dernière boucle de la piste.

**RECETTE** enregistre la piste entière : machine, réglages, effets, courbes. Les recettes sont à la fin de la liste des machines.

## Jouer et écrire

- **PAD MODE** joue les 16 sons d'un kit, **KEYBOARD** des notes dans ta gamme, **CHORDS** un accord par pad.
- **STEP** : les 16 pads sont les 16 pas. Allumé : une note. Éteint : rien. **La note écrite est la dernière que tu as jouée**, l'accord aussi. Encodeur haut et bas : une autre note.
- **Tiens un pas et tourne un potard** : le réglage vaut pour ce pas seulement. Ça marche avec tous les potards de **PLUG-IN**.
- Dans **STEP**, les onglets règlent la condition, le décalage et le roulement d'un pas, la longueur et la vitesse de la piste, son LFO et ses deux scènes.
- **REC** puis **PLAY** écrit ce que tu joues. **NOTE REPEAT** répète ou arpège, l'encodeur change la vitesse.
- **SHIFT + pads** : annuler, refaire, caler, décaler, effacer, copier, coller, transposer, comme c'est écrit sur la machine.
- **EVENTS** change toutes les notes d'un son ensemble, ou une seule. **VARIATION** en propose d'autres.

## Patterns, scènes, morceau

- **PATTERN** tenu + un pad : le pattern de cette piste. **SCENE** tenu + un pad : toutes les pistes ensemble.
- **ARRANGER** montre les pistes en colonnes et les scènes en lignes. **MORCEAU** met les scènes bout à bout.

## Faire bouger les réglages

- **AUTO** : huit courbes par piste. **DESSIN** avec les pads ou la bande tactile, **FORMES** toutes prêtes, **MOTS** pour écrire un mouvement (« Ouvre Oscille »), **LIGNES** pour les huit ensemble. **VARIER** en tire une autre, **VERROU** la protège.
- **AUTO tenu + un potard** enregistre ton geste.
- **MACRO tenu + un potard** : la macro choisie fera ce geste. Une macro peut bouger plusieurs réglages.
- **Deux scènes de réglages** : règle ton son, **RETENIR A** ; change-le, **RETENIR B**. **PERFORM**, et la bande tactile glisse de l'un à l'autre.
- **ERASE tenu + un potard** efface son mouvement.

## Le gel

**LOCK**, puis la lettre : la piste gèle. Elle joue un enregistrement d'elle-même et ne coûte presque plus rien. Le niveau, la place, mute et solo marchent toujours. **LOCK**, puis la lettre : elle dégèle, et tu retrouves toute ta chaîne. Le gel reste dans le projet. Après un changement de tempo, la piste demande à être gelée de nouveau.

**SETTINGS** montre ce que chaque piste prend au processeur, en part d'un cœur.

## Mixeur

**MIXER** montre les huit pistes sur les huit potards. Encodeur vers le bas : les pads de la piste, **PAGE** pour passer de 1–8 à 9–16. Appuie sur l'encodeur : les potards règlent la place à gauche ou à droite.

## Maschine+

- **FILE → Revenir à Maschine** ferme LABS ONE. Pour le relancer : `LABS-ONE-Maschine.exe` sur le PC, bouton **RELANCER**.
- **FILE → Éteindre la machine** l'éteint proprement. Elle se rallume toujours sur Maschine.
- **Tes sons** : crée un dossier `LABS ONE` sur la carte SD ou sur une clé USB, sans la formater. **BROWSER** le montre en premier.
- Tes projets sont dans `/ni/labs-one`.

Pas encore branché : l'entrée audio, la pression des pads et la pédale.

## Projets

- Un projet finit par `.labsone`. **SHIFT + FILE** l'enregistre tout de suite.
- **FILE** exporte le morceau, ou chaque piste à part, en WAV.
- Les projets de LABS ONE 0.9 à 0.11 et ceux de KICK (`.kicklab`, `.kickPrj`) s'ouvrent. Un projet enregistré avec la 0.12 ne s'ouvre pas dans une version plus ancienne.

## Compiler

```sh
cmake -S . -B build
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
bash experiments/kicklab/source/cartouches/construire.sh swarm travail cartouches
```

La dernière ligne fabrique une machine depuis son propre dépôt ; il y en a onze. Windows : Visual Studio 2022. Linux : GCC 12.3 ou plus récent. Les sources reprises sont dans `NOTICES.md`.
