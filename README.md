# Cesichi : animal virtuel en C++ / SFML

Une petite **patate** à nourrir, nettoyer et amuser, qui vit dans une **ferme**. Elle grandit en trois stades (Bébé, Ado, Adulte) et sa forme finale (patate dorée, brune ou violacée et germée) dépend de la façon dont tu t'es occupé d'elle.

**Nouveautés de cette version**

- une **patate** à la place du monstre, et une **ferme** comme décor de départ (grange, silo, champ de patates) ;
- une **nourriture payante** : un repas coûte **5 pièces** (on les gagne dans les mini-jeux) ;
- un **menu de démarrage** : Continuer, Nouvelle partie, Sauvegarde, Règles (4 pages), Paramètres, Quitter ;
- un **mode plein écran** (`F11`, ou dans les paramètres), sans déformation ;
- des **pièces** gagnées en jouant et à chaque évolution, et une **boutique** : 8 accessoires, 5 boosts, 6 décors de fond (on peut **essayer** avant d'acheter) ;
- **4 mini-jeux** : chifoumi, attrape-pommes, memory, écho ;
- une patate **agressive quand elle a faim** : elle fume, rougit, fait des bonds menaçants et **mord** si on la dérange ;
- une **sauvegarde** de la partie (automatique ou à la demande) et des réglages.

- Langage : **C++17**
- Bibliothèque graphique : **SFML 2.6** (fenêtre, dessin, texte). Pas de son.
- Construction : **CMake**, pensé pour **VS Code**
- Images : générées par `tools/make_assets.py` et `tools/make_assets_extra.py` (pixel-art procédural, rien à télécharger)

| Document | Contenu |
|---|---|
| [`REGLES_DU_JEU.md`](REGLES_DU_JEU.md) | Le court document de règles demandé (besoins, mini-jeux, états, évolution, pièces, boutique, agressivité, menus, sauvegarde, mode démo) |
| [`DIAGRAMMES_VS_CODE.md`](DIAGRAMMES_VS_CODE.md) | Correspondance entre tes diagrammes et le code, les écarts assumés, et l'extension |
| [`docs/SOUTENANCE.md`](docs/SOUTENANCE.md) | Plan des 25 minutes, script de la démo, questions probables |
| [`docs/GUIDE_DU_CODE.md`](docs/GUIDE_DU_CODE.md) | Les commandes C++ et SFML qui reviennent dans le code, expliquées avec des extraits, et les questions du jury |
| [`docs/diagrammes/`](docs/diagrammes) | 6 diagrammes de classes UML (un par module) et 2 diagrammes de séquence (clic sur « Nourrir », une image de la boucle), avec leurs sources PlantUML |
| [`docs/Diagrammes_Cesichi.pdf`](docs/Diagrammes_Cesichi.pdf) | Les 8 diagrammes d'origine |
| [`docs/extension_classes.png`](docs/extension_classes.png), [`docs/extension_navigation.png`](docs/extension_navigation.png) | Les 2 diagrammes de l'extension : classes ajoutées, navigation entre les écrans |

![Le jeu](docs/captures/03_jeu_normal.png)

| | |
|---|---|
| ![Menu](docs/captures/01_menu_principal.png) | ![Boutique](docs/captures/10_boutique_accessoires.png) |
| ![Choix du jeu](docs/captures/04_choix_du_mini_jeu.png) | ![Patate affamée](docs/captures/14_monstre_agressif.png) |
| ![Pas assez de pièces pour nourrir](docs/captures/23_pas_assez_de_pieces.png) | ![Décors de la boutique](docs/captures/12_boutique_decors.png) |

---

## 1. Installer ce qu'il faut

### Dans tous les cas

1. **VS Code** et ces deux extensions (VS Code te les proposera à l'ouverture du dossier) :
   - *C/C++* (Microsoft)
   - *CMake Tools* (Microsoft)
2. **CMake ≥ 3.16**, **Git** et un compilateur C++17 (voir ci-dessous).

La première configuration **télécharge et compile SFML 2.6.2 toute seule** si elle n'est pas installée (1 à 3 minutes, une seule fois, il faut donc Internet). Elle est liée en statique : il n'y a aucune DLL à copier.

### Windows

Deux options, au choix :

- **MSYS2 / MinGW-w64** (le plus simple avec VS Code). Dans le terminal « MSYS2 UCRT64 » :
  ```bash
  pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-gdb git
  ```
  Puis ajoute `C:\msys64\ucrt64\bin` au `PATH` de Windows.
- **Visual Studio 2022** (charge de travail « Développement Desktop en C++ ») : CMake Tools détecte le kit MSVC tout seul.

### macOS

```bash
xcode-select --install
brew install cmake
```
(Ne fais pas `brew install sfml` : Homebrew installe SFML 3, incompatible. CMake téléchargera la 2.6.2 tout seul.)

### Linux (Debian / Ubuntu)

```bash
sudo apt install build-essential cmake git gdb \
     libx11-dev libxrandr-dev libxcursor-dev libxi-dev libudev-dev libfreetype-dev libgl1-mesa-dev
```
(Si tu as déjà `libsfml-dev` en version 2.6, il sera utilisé directement.)

---

## 2. Ouvrir, compiler, lancer (VS Code)

1. `Fichier → Ouvrir le dossier…` et choisis le dossier **`Cesichi`** (celui qui contient `CMakeLists.txt`).
2. CMake Tools demande un **kit** : choisis ton compilateur (GCC / MinGW, Clang ou Visual Studio). Il configure automatiquement.
3. Compiler : `F7` ou le bouton **Build** de la barre du bas.
4. Lancer : `Ctrl+F5` ou le bouton ▶ de la barre du bas. Le jeu retrouve tout seul le dossier `assets/`, d'où qu'il soit lancé.
5. Déboguer : `F5`, puis choisis la configuration qui correspond à ton système (gdb / lldb / MSVC) dans `.vscode/launch.json`.

Le menu `Terminal → Exécuter la tâche…` propose aussi : *Configurer*, *Compiler*, *Lancer le jeu*, *Tests*, *Régénérer les images*, *Nettoyer*.

### Sans VS Code (terminal)

```bash
cmake -S . -B build
cmake --build build
./build/cesichi          # Windows : build\cesichi.exe  (ou build\Debug\cesichi.exe avec Visual Studio)
```

### Tests de la logique

```bash
ctest --test-dir build --output-on-failure
```
Ils vérifient (sans ouvrir de fenêtre, plus de 2 200 contrôles) les jauges, les états, l'horloge, les actions, l'évolution (négligence contre soins avec les vraies valeurs de `Config.hpp`), le mode démo, les 4 mini-jeux, les pièces, la boutique et ses achats, les boosts, l'agressivité, la sauvegarde (écriture, relecture, fichier abîmé), les réglages, les listes de menus et les écrans de menu.

---

## 3. Commandes

| Touche / souris | Action |
|---|---|
| Boutons à la souris, ou `N` / `L` / `J` | **N**ourrir (5 pièces) / **L**aver / **J**ouer (choix du mini-jeu) |
| `S` | **Boutique** (la même touche la referme) |
| `Échap` | Menu de pause ; retour dans les menus ; abandon d'un mini-jeu |
| **`F11`** | Plein écran / fenêtre, à tout moment |
| Clic sur la patate | Câlin, ou **morsure** si elle a faim |
| `↑` `↓` `Entrée`, ou la souris | Se déplacer / valider dans les menus et la boutique |
| `←` `→` | Pages des règles, onglets de la boutique |
| `C` / `A` / `M` / `E` (choix du jeu) | Chifoumi / Attrape-pommes / Memory / Écho |
| `P` / `F` / `C` (dans le chifoumi) | **P**ierre / **F**euille / **C**iseaux |
| `Entrée` | Valider le nom, fermer la fin du mini-jeu, nouvelle patate après un game over |
| `F1` ou `Tab` | **Mode démo** (affiche un panneau avec les touches) |

Les touches sont des **lettres, des flèches, `Échap`, F1, F11 et Tab** : aucune touche de chiffre, donc pas de souci avec un clavier AZERTY.

Mode démo (détail dans [`REGLES_DU_JEU.md`](REGLES_DU_JEU.md#8-mode-démo-pour-tester-et-présenter)) :

| Touche | Effet |
|---|---|
| `T` | Vitesse du temps ×1 → ×5 → ×20 → ×100 |
| `←` `→` / `↓` `↑` | Temps −10 s / +10 s ; −60 s / +60 s |
| `F` `P` `B` (+`Maj` pour baisser) | Faim, Propreté, Bonheur ±10 |
| `I` `M` `C` | Tout à 100 / 50 / 10 |
| `E` | Forcer l'évolution maintenant |
| `R` | Réinitialiser le scénario |
| `G` (+`Maj`) | **+100 pièces** (−100 avec `Maj`) |

---

## 3 bis. Sauvegarde

Deux fichiers texte, dans un dossier propre à chaque système :

| Système | Dossier |
|---|---|
| Windows | `%APPDATA%\Cesichi` |
| macOS | `~/Library/Application Support/Cesichi` |
| Linux | `~/.local/share/Cesichi` (ou `$XDG_DATA_HOME/Cesichi`) |

- `partie.sav` : la patate, les pièces, les achats, le décor ;
- `reglages.cfg` : plein écran, synchronisation verticale, sauvegarde automatique.

La variable d'environnement **`CESICHI_SAVE_DIR`** remplace ce dossier (utile pour tester sans toucher à sa vraie partie). Pour tout effacer : menu *Sauvegarde → Supprimer*, ou supprime le dossier.

---

## 4. Structure du projet

```
Cesichi/
├── CMakeLists.txt          construction (SFML, jeu, tests)
├── assets/                 images (créature, accessoires, décors, icônes) et polices
├── src/
│   ├── main.cpp            point d'entrée
│   ├── Game.hpp/.cpp       boucle principale : événements -> mise à jour -> affichage ; écrans et menus
│   ├── Config.hpp          TOUTES les constantes d'équilibrage
│   ├── model/              Need, Creature, StateResolver, CreatureState, Evolution
│   ├── time/               GameClock, EvolutionManager
│   ├── actions/            ActionController, MiniGame, RockPaperScissors, CatchGame, MemoryGame, EchoGame, MiniGameKind, MiniGameUI
│   ├── economy/            Wallet (les pièces)
│   ├── shop/               Catalog, Shop, Inventory, ActiveBoosts
│   ├── save/               SaveManager, SaveData, Settings
│   ├── demo/               DemoMode
│   └── ui/                 UI, Button, NeedBar, Animation, CreatureView, Resources, DrawUtils,
│                           Menu, MenuScreens, ShopScreen, Accessories
├── tests/test_logic.cpp    tests de la logique et des menus (sans fenêtre)
├── tools/make_assets.py    générateur des images (appelle make_assets_extra.py)
├── tools/make_assets_extra.py   décors, accessoires, icônes de la boutique et des menus
├── tools/make_evolution_tree.py dessine docs/arbre_evolution.png à partir des images de la patate
├── docs/                   diagrammes (classes, séquence), captures, arbre d'évolution, guide du code, soutenance
└── .vscode/                tâches, débogage, réglages
```

### Qui fait quoi (par rapport aux diagrammes)

| Classe | Rôle |
|---|---|
| `Game` | Possède tout, lance la boucle, route les événements, gère les écrans (menu, nom, jeu, game over), le plein écran et la sauvegarde |
| `Need` | Une jauge de 0 à 100 (borne, « presque pleine », « presque vide ») |
| `Creature` | La patate : les 3 besoins, l'âge, le stade et la forme, la liste d'états, les actions |
| `StateResolver` | Transforme les jauges en liste d'états (Repus, Sale, Malade, En pleine forme…) |
| `GameClock` | Temps de jeu = temps réel × vitesse |
| `EvolutionManager` | Surveille les échéances et choisit la forme (score = moyenne des jauges) |
| `ActionController` | Nourrir, nettoyer, lancer un mini-jeu (au choix) et calculer les pièces gagnées |
| `MiniGame` | Interface abstraite des mini-jeux |
| `RockPaperScissors`, `CatchGame`, `MemoryGame`, `EchoGame` | Les 4 mini-jeux : chifoumi, attrape-pommes, memory, écho |
| `Wallet` | Les pièces : gain, dépense refusée si pas assez (boutique **et** repas) |
| `Catalog`, `Shop`, `Inventory` | Les objets à vendre, les achats, ce que le joueur possède et porte |
| `ActiveBoosts` | Potion de lenteur et trèfle : minuteurs en temps de jeu |
| `SaveManager`, `SaveData`, `Settings` | Sauvegarde de la partie et des réglages (texte `clé=valeur`) |
| `MenuList`, `MenuScreens`, `ShopScreen` | Listes de choix, pages de menu, boutique |
| `Accessories` | Dessine les accessoires et les fait suivre la patate |
| `DemoMode` | Les outils de test, sans toucher au code du jeu normal |
| `UI`, `Button`, `NeedBar`, `Animation`, `CreatureView` | Tout l'affichage |

Principe important : **la logique (`model`, `time`, `economy`, `shop`, `save`, `demo`) ne dépend pas de l'affichage** ; `actions` n'en dépend que pour le dessin des mini-jeux. C'est ce qui permet de la tester sans fenêtre.

Deux temps coexistent dans la boucle :

- le **temps réel** (`realDt`) fait vivre l'interface et les animations ;
- le **temps de jeu** (`gameDt = realDt × vitesse`) fait baisser les besoins et déclenche les évolutions. Le mode démo n'agit que sur celui-ci. Il est **suspendu** quand un menu ou la boutique est ouvert.

![Arbre d'évolution](docs/arbre_evolution.png)

![Vue d'ensemble des classes](docs/diagrammes/01_vue_ensemble.png)

![Séquence : clic sur Nourrir](docs/diagrammes/07_sequence_nourrir.png)

Les autres diagrammes (modèle, mini-jeux, boutique, sauvegarde, affichage, boucle de jeu) sont dans [`docs/diagrammes/`](docs/diagrammes). Les diagrammes de l'extension d'origine restent disponibles : [`extension_classes.png`](docs/extension_classes.png), [`extension_navigation.png`](docs/extension_navigation.png).

---

## 5. Régler le jeu

Tout est dans [`src/Config.hpp`](src/Config.hpp) : vitesse de baisse des besoins, gains des actions, dates d'évolution (`EvolutionDeadlines`), seuils 80 / 20 et 65 / 35, vitesses du mode démo, **prix du repas** (`FeedCost`), **pièces de départ et gains** (`StartingCoins`, `CoinsWin`, `MiniGameCoinFactor`, `EvolutionCoins…`), **durée des boosts**, **morsure** (`BitePenalty`, `PokeCooldown`) et **intervalle de sauvegarde automatique** (`AutosaveInterval`). Les **prix** sont dans [`src/shop/Catalog.cpp`](src/shop/Catalog.cpp) : une ligne par objet.

Pour **régénérer les images** (facultatif, elles sont déjà dans `assets/`) :

```bash
pip install pillow numpy
python tools/make_assets.py          # ajoute --sheet pour une planche-contact
```
Ce script appelle aussi `tools/make_assets_extra.py` (décors, accessoires, icônes). La patate et la ferme sont dessinées dans `make_assets.py` (`draw_creature` et `make_background`). Pour ajouter un accessoire ou un décor : dessine-le dans `make_assets_extra.py`, relance le script, puis ajoute **une ligne** dans `Catalog.cpp`. Après avoir changé la patate, relance aussi `python tools/make_evolution_tree.py` pour mettre à jour l'arbre d'évolution.

Pour **régénérer les diagrammes** : ouvre un fichier `.puml` de `docs/diagrammes/` avec l'extension *PlantUML* de VS Code, ou lance `java -jar plantuml.jar -tpng docs/diagrammes/*.puml`.

---

## 6. Dépannage

| Problème | Solution |
|---|---|
| Message « Dossier 'assets' introuvable » | Lance le jeu depuis la racine du projet, ou définis la variable d'environnement `CESICHI_ASSETS` avec le chemin du dossier `assets`. Après une compilation, `assets/` est aussi copié à côté de l'exécutable. |
| CMake ne télécharge pas SFML | Vérifie la connexion Internet et que `git` est installé. Sur Linux, installe aussi les paquets `lib…-dev` listés plus haut. |
| `cmake` ou `g++` introuvable (Windows) | Ajoute `C:\msys64\ucrt64\bin` au `PATH`, puis redémarre VS Code. |
| Les accents s'affichent mal (MSVC) | Le projet compile déjà avec `/utf-8`. Garde les fichiers en UTF-8. |
| Besoin de repartir de zéro | Tâche *Nettoyer (supprimer build/)*, puis reconfigure. |
| Je veux effacer ma partie / elle ne se charge pas | Menu *Sauvegarde → Supprimer*, ou supprime `partie.sav` dans le dossier de sauvegarde (voir §3 bis). Un fichier abîmé est de toute façon ignoré. |
| Le plein écran ne marche pas | Le jeu retombe en fenêtre si l'écran refuse le mode. Essaie `F11` une 2ᵉ fois, ou décoche la synchronisation verticale dans les paramètres. |
| Le texte ne s'affiche pas avec des accents en majuscules | Normal pour la police pixel (Press Start 2P) : le jeu les affiche en minuscules accentuées. |

## 7. Crédits

- Polices **Press Start 2P** et **VT323** : licence SIL OFL (textes dans `assets/fonts/`).
- Images : générées par le script du projet, sans ressource externe.
- Bibliothèque : [SFML](https://www.sfml-dev.org/) 2.6 (licence zlib/png).
