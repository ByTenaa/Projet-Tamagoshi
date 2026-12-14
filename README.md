# Patata

Patata est un animal virtuel en pixel art : tu t'occupes d'une patate qui vit à la ferme.
Il faut la nourrir, la laver et jouer avec elle pour qu'elle grandisse en bonne santé.
Elle devient ado, puis adulte, et sa forme dépend de la façon dont tu l'as soignée.

Le jeu est écrit en C++17 avec SFML 2.6 et se compile avec CMake.

| | | |
|---|---|---|
| ![Menu principal](docs/captures/menu.png) | ![La partie](docs/captures/partie.png) | ![La boutique](docs/captures/boutique.png) |
| ![Chifoumi](docs/captures/chifoumi.png) | ![Memory](docs/captures/memory.png) | ![Mode démo, patate agressive](docs/captures/demo_agressive.png) |

Les règles complètes sont dans [REGLES_DU_JEU.md](REGLES_DU_JEU.md), et l'organisation du code dans
[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).
Pour ajouter une créature, un mini-jeu ou un article de boutique, suivre le guide [docs/AJOUTER.md](docs/AJOUTER.md).

## Les commandes

| Touche | Action |
|---|---|
| **N** | Nourrir (coûte 5 pièces) |
| **L** | Nettoyer |
| **J** | Jouer (Chifoumi ou Memory) |
| **S** | Boutique |
| **Échap** | Pause (Reprendre, Règles, Menu principal, Quitter) |
| Clic sur la patate | Un câlin... ou une morsure si elle a faim |
| **F1** ou **Tab** | Mode démo |
| **F11** | Plein écran |

Tout se fait aussi à la souris. Dans les menus : flèches + Entrée, ou un clic.
Les raccourcis sont des lettres (pas de chiffres) : ils marchent aussi sur un clavier AZERTY.

## Compiler et lancer

### Ce qu'il faut

- **CMake 3.16** ou plus récent ;
- un **compilateur C++17** : Visual Studio 2019 ou plus récent, MinGW-w64 (g++ 9 ou plus récent), ou clang ;
- **git** : CMake télécharge SFML 2.6.2 la première fois (1 à 2 minutes) si elle n'est pas installée.
  SFML est compilée en statique, sans audio ni réseau : il n'y a pas de DLL à copier.

Sous **Linux**, SFML a besoin de quelques bibliothèques du système :

```bash
sudo apt install libx11-dev libxrandr-dev libxcursor-dev libxi-dev libudev-dev libfreetype-dev libgl1-mesa-dev
```

Sous **Windows avec MSYS2** (terminal UCRT64) :

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake
```

### Avec VS Code

Le dossier `.vscode` contient cinq tâches (menu *Terminal > Exécuter la tâche*) :

| Tâche | Ce qu'elle fait |
|---|---|
| **Configurer** | `cmake -S . -B build` |
| **Compiler** | `cmake --build build` (aussi Ctrl+Maj+B) |
| **Lancer** | compile puis lance le jeu |
| **Tests** | compile puis lance tous les tests (CTest) |
| **Test soutenance : nourrir** | compile puis lance seulement le test de soutenance |

### En ligne de commande

```bash
cmake -S . -B build
cmake --build build -j
cmake --build build --target run      # lance le jeu
ctest --test-dir build -C Debug --output-on-failure
```

Après la compilation, le dossier `assets/` est copié à côté de l'exécutable :
on peut alors lancer `patata` d'un double-clic.

Pour ne compiler que le modèle et ses tests, sans SFML : `cmake -S . -B build -DPATATA_BUILD_GAME=OFF`.
Pour forcer le téléchargement de SFML 2.6.2 même si une autre SFML est installée :
`-DPATATA_FETCH_SFML=ON`.

## Les fichiers du jeu

**Les images et les polices** (`assets/`) sont cherchées, dans l'ordre :

1. dans le dossier donné par la variable d'environnement `PATATA_ASSETS` ;
2. dans `./assets` (le dossier courant) ;
3. dans `../assets` ;
4. dans le dossier `assets/` du projet (chemin écrit par CMake à la compilation).

S'il n'est nulle part, le jeu ne plante pas. Il affiche
« Dossier 'assets' introuvable. Chemins essayés : ... » et s'arrête proprement.
S'il manque une seule image, le jeu continue sans elle.

**La sauvegarde** est automatique. Le fichier `partie.sav` est un texte lisible, au format `clé=valeur`.
Le jeu sauvegarde :
- toutes les 20 secondes ;
- au début d'une partie ;
- à chaque évolution, achat et fin de mini-jeu ;
- au retour au menu, à la mort de la patate et à la fermeture.

Le fichier est rangé dans :

| Système | Dossier |
|---|---|
| Windows | `%APPDATA%\Patata` |
| macOS | `~/Library/Application Support/Patata` |
| Linux | `$XDG_DATA_HOME/Patata`, sinon `~/.local/share/Patata` |

La variable d'environnement `PATATA_SAVE_DIR` remplace ce dossier.
Le jeu écrit d'abord `partie.sav.tmp`, puis le renomme : une coupure ne laisse jamais un fichier à moitié écrit.
Un fichier abîmé ne fait pas planter le jeu : chaque valeur illisible reprend sa valeur par défaut.

## Les tests

- **Tests du modèle** (`tests/`, 58 tests) : espèces, besoins, états, évolutions, actions, pièces, boutique,
  mini-jeux, sauvegarde et mode démo. Ils tournent sans fenêtre et sans SFML.
  Le petit framework de test est fait maison (`tests/check.hpp`).
- **Test de soutenance** (`tests/soutenance/test_nourrir.cpp`) : un seul test unitaire, avec `assert`,
  dans un programme à part : nourrir sans assez de pièces est refusé et ne change rien.
  `./build/test_nourrir` (ou la tâche VS Code « Test soutenance : nourrir »).
- **Tests à l'écran** (`tests/scenarios/`) : un scénario est un fichier texte qui joue à ta place
  (touches, clics, texte, captures d'écran). Pendant un scénario, la vraie souris et le vrai clavier sont ignorés.

  ```bash
  PATATA_SAVE_DIR=/tmp/essai PATATA_SCENARIO=tests/scenarios/tour_complet.txt ./build/patata
  ```

  Les commandes possibles (`wait`, `key`, `text`, `click`, `move`, `shot`, `quit`) sont décrites
  en tête de `src/app/Scenario.hpp`.

## Organisation du code

```
src/
  Config.hpp      toutes les valeurs du jeu (vitesses, seuils, prix, durées, espèces)
  main.cpp        point d'entrée : trouve les assets, prévient s'il en manque
  app/            la boucle de jeu (Game), la fenêtre (GameWindow), les scénarios de test
  model/          les règles du jeu, en C++ pur (sans SFML)
  save/           la sauvegarde sur le disque (sans SFML)
  view/           l'affichage SFML (polices, images, jauges, boutons, créature animée)
  screens/        les écrans (menus, partie, boutique, règles, mini-jeux), leur pile et leur contexte
tests/            tests du modèle et scénarios
assets/           images (pixel art, une créature par dossier de creatures/) et polices
tools/            scripts Python qui ont généré les images
docs/             architecture, guide « comment ajouter », diagrammes PlantUML, captures
```

Les diagrammes (PlantUML, avec leur rendu en PNG) sont dans [docs/diagrammes](docs/diagrammes) :

- le diagramme de classes complet, puis un diagramme par module (modèle, sauvegarde, affichage, écrans) ;
- la séquence d'un clic sur « Nourrir » ;
- l'activité d'une partie.

## Polices

- *Press Start 2P* (titres et boutons), par CodeMan38 ;
- *VT323* (texte), par Peter Hull.

Les deux sont sous licence SIL Open Font License.
