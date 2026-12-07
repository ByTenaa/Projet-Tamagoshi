# Architecture de Cesichi

Ce document explique comment le code est rangé et pourquoi.
Pour **ajouter** quelque chose (une créature, un mini-jeu, un article...), lire d'abord [AJOUTER.md](AJOUTER.md),
qui donne les recettes pas à pas.

Les diagrammes PlantUML et leur rendu PNG sont dans [diagrammes/](diagrammes) :

| Fichier | Contenu |
|---|---|
| `01_classes_complet` | toutes les classes et leurs liens |
| `02_classes_modele` | le modèle (règles du jeu) |
| `03_classes_sauvegarde` | la sauvegarde |
| `04_classes_affichage` | l'affichage SFML |
| `05_classes_ecrans` | les écrans, leur contexte et la boucle de jeu |
| `06_sequence_nourrir` | ce qui se passe quand on clique sur « Nourrir » |
| `07_activite_partie` | le déroulement d'une partie, du menu au game over |

## 1. Les couches

```
   main.cpp
      |
    app/      Game, GameWindow, Scenario
      |
  screens/    Screen, ScreenStack, Context, et un fichier par écran
      |
    view/     Assets, CreatureView, UI...
      |
   model/  <----  save/
```

| Dossier | Rôle | SFML ? |
|---|---|---|
| `model/` | les règles : espèces, besoins, états, évolution, actions, pièces, boutique, mini-jeux, mode démo | non |
| `save/` | lire et écrire `partie.sav` | non |
| `view/` | dessiner : polices, images, jauges, boutons, créature animée, interface | oui |
| `screens/` | un écran = une façon de lire le clavier et la souris, et de dessiner | oui |
| `app/` | la fenêtre, la boucle de jeu, les scénarios de test | oui |

**La règle de dépendance.** Une couche ne connaît que celles du dessous :
- `model/` n'inclut que la bibliothèque standard et `Config.hpp` ;
- `save/` n'inclut que `model/` ;
- `view/` lit le modèle mais ne le modifie jamais ;
- `screens/` ne connaît pas `app/` : un écran reçoit un `Context` (voir plus bas), jamais le `Game`.
  Il n'y a donc aucune dépendance circulaire.

CMake le garantit : `model/` et `save/` forment la bibliothèque `cesichi_model`, compilée sans SFML.
Les tests ne dépendent que d'elle, donc un `#include <SFML/...>` dans le modèle casserait leur compilation.

**Pensé pour être étendu.** Les ajouts les plus courants se font dans une liste, sans toucher au reste du code :

| Ajout | Où |
|---|---|
| une créature | une ligne de `AllSpecies` (`Config.hpp`) + un dossier `assets/creatures/<id>/` |
| un mini-jeu | une ligne de `miniGames()` (`screens/MiniGames.cpp`) + ses deux classes |
| un article de boutique | une ligne du constructeur de `Shop` (`model/Shop.cpp`) |
| un réglage | une constante de `Config.hpp` |

CMake trouve tout seul les nouveaux `.cpp` (`file(GLOB ... CONFIGURE_DEPENDS)`) et recopie `assets/`
à côté du jeu à chaque compilation.

**Les autres règles.**
- Pas de singleton ni de variable globale modifiable :
  - `Assets`, `SaveManager` et `Scenario` sont créés dans `main` et passés à `Game` ;
  - les écrans reçoivent `Context&`.
- Toutes les valeurs du jeu (vitesses, seuils, prix, durées, espèces) sont dans `src/Config.hpp`, espace de
  noms `cfg`. Seules les positions à l'écran restent dans les fichiers de `view/` et `screens/` qui les utilisent :
  ce sont des choix de mise en page, pas des règles.
- RAII partout : `std::unique_ptr` pour les écrans, objets SFML possédés par valeur, aucun `new` ni `delete`.
- Chaque `.hpp` commence par une ligne qui dit son rôle. Aucun fichier ne dépasse 300 lignes.

## 2. Les classes, dossier par dossier

### `model/` (sans SFML)

| Classe | Rôle |
|---|---|
| `Species` (`Config.hpp`) et `species::` | une espèce de créature : identifiant, nom, genre grammatical, vitesses des besoins, description. `species::` donne le catalogue (`at`, `byId`...) et les accords (`agree`, `pronoun`, `capitalized`) |
| `Need` | une jauge de 0 à 100 qui baisse toute seule |
| `CreatureState.hpp` | les énumérations `CreatureState` (9 états), `EvolutionStage`, `EvolutionForm` |
| `StateResolver` | calcule les états à partir des 3 jauges (fonction pure) |
| `Creature` | la créature : espèce, nom, 3 jauges, étape, forme, états ; agressive ? morte ? |
| `GameClock` | le temps de jeu et sa vitesse (x1 en jeu normal) |
| `EvolutionManager` | décide quand et vers quelle forme évoluer |
| `ActionController` | nourrir, nettoyer, fin de jeu, clic sur la créature (câlin ou morsure) |
| `MiniGame` | l'interface commune aux mini-jeux et `MiniGameResult` |
| `RockPaperScissors` | le Chifoumi : 3 manches contre une main au hasard |
| `MemoryGame` | le Memory : 6 paires mélangées, coups comptés |
| `Shop` | les 9 articles, les décors possédés, le décor choisi |
| `SaveData` | ce qui est sauvegardé, en simple structure |
| `GameEvent` | ce que la partie signale à l'écran : évolution, agressivité, mort |
| `GameSession` | la façade : tout ce qu'un écran peut demander au modèle |
| `DemoMode` | les triches du mode démo (vitesse, temps, jauges, pièces, évolution) |

### `save/` (sans SFML)

| Classe | Rôle |
|---|---|
| `SaveManager` | choisit le dossier, convertit `SaveData` en texte et inversement, écrit sans risque |

### `view/`

| Classe | Rôle |
|---|---|
| `Assets` | trouve le dossier `assets/`, charge les polices et les images (une seule fois chacune) |
| `draw::` (`Draw.hpp`) | couleurs et petites fonctions de dessin : texte, panneau, fond, horloge, noms d'états accordés |
| `Animation` | une suite d'images qui défilent |
| `Button` | un bouton pixel art avec icône, texte et raccourci |
| `NeedBar` | une jauge (clignote si presque vide) |
| `CreatureView` | la créature animée : choisit ses images selon l'espèce, la forme et l'état, la fait marcher et réagir |
| `effects::` (`CreatureEffects.hpp`) | les effets autour d'elle : anneaux d'évolution, aura de colère, crocs, grognement, bulle d'état |
| `UI` | l'interface de la partie : jauges, boutons, pièces, messages, particules, panneau démo |

### `screens/`

| Classe | Rôle |
|---|---|
| `Screen` | l'interface d'un écran : `handleEvent`, `update`, `draw` ; `letsTimeRun`, `isOverlay` |
| `ScreenStack` | la pile d'écrans (voir 3) |
| `Context` | ce qu'un écran a le droit d'utiliser : `session`, `assets`, `demo`, `screens`, `save()`, `notify()`, `quit()` |
| `MenuScreen` | un menu vertical. Ses fabriques (`MenuFactories.cpp`) créent le menu principal, la pause, la confirmation, le choix du mini-jeu et le game over |
| `NameScreen` | la saisie du nom, et le choix de l'espèce s'il y en a plusieurs |
| `PlayScreen` | l'écran de partie |
| `RulesScreen` | les 4 pages de règles, accordées à l'espèce |
| `ShopScreen` | la boutique, avec aperçu du décor |
| `MiniGameScreen` | la base des mini-jeux : cadre, abandon, écran de résultat, gains |
| `RpsScreen` / `MemoryScreen` | l'affichage et les commandes de chaque mini-jeu |
| `miniGames()` (`MiniGames.hpp`) | la liste des mini-jeux : nom, raccourci, et comment ouvrir l'écran |

### `app/`

| Classe | Rôle |
|---|---|
| `Game` | crée la partie, la fenêtre, la pile d'écrans et le contexte ; fait tourner la boucle ; sauvegarde automatique |
| `GameWindow` | la fenêtre : image logique de 960 × 600 avec bandes noires, plein écran (F11), coordonnées de la souris, captures |
| `Scenario` | rejoue un fichier d'actions pour les tests à l'écran |

`main.cpp` trouve les assets, charge les polices et lance `Game`. Il affiche un message clair en cas d'erreur.

## 3. Une image de la boucle

`Game::run()` fait, à chaque image :

1. **dt** : le temps réel écoulé, limité à 0,1 s. Une fenêtre déplacée ne fait donc pas sauter le jeu de 3 secondes.
2. **Évènements.**
   - La fermeture est traitée par `Game`.
   - F11 et le redimensionnement sont traités par `GameWindow::prepare`, qui ramène aussi la souris dans
     l'image logique de 960 × 600.
   - Le reste va **seulement à l'écran du dessus**.
3. **Mise à jour** :
   - le temps de jeu avance si l'écran du dessus le permet (`letsTimeRun()`) ;
   - puis **tous** les écrans font leur `update` (les animations continuent sous un menu) ;
   - puis la sauvegarde automatique, toutes les 20 s.
4. **Dessin** : depuis le dernier écran opaque jusqu'au sommet. Les écrans `isOverlay()` (pause, mini-jeux,
   confirmation...) se dessinent par-dessus celui du dessous.

### La pile d'écrans

`ScreenStack` est une classe à part, utilisée par `Game` et, à travers `Context`, par les écrans.
`push`, `pop`, `popAbove(écran)` et `replaceAll` ne changent pas la pile tout de suite : ils notent une demande.
`applyChanges()` applique ces demandes :
- après chaque évènement, pour que la touche suivante aille au nouvel écran du dessus ;
- après la mise à jour.

Les écrans retirés sont détruits à la fin d'`applyChanges()`. Un écran peut donc demander sa propre fermeture
depuis une de ses méthodes, sans se détruire pendant qu'il s'exécute.

Exemples :
- **Échap en partie** : `ctx.screens.push(pauseMenu)` ;
- **« Menu principal »** : `ctx.save()` puis `ctx.screens.replaceAll(mainMenu)` ;
- **mort pendant un mini-jeu** : `ctx.screens.popAbove(partie)` puis `push(gameOver)`.

## 4. Le temps et la pause

Le modèle ne lit jamais d'horloge. On lui donne un `dt` réel, et `GameClock` le multiplie par la vitesse :
x1 en jeu normal, de x5 à x100 en démo. Le reste du modèle n'utilise que ce temps de jeu.
Les tests peuvent ainsi simuler 5 minutes en un appel.

| Écran du dessus | Le temps avance ? |
|---|---|
| Partie | oui |
| Mini-jeu | oui : la créature a toujours faim pendant qu'on joue |
| Menus, pause, règles, boutique, saisie du nom, game over | non |

`EvolutionManager` ne garde aucun état : la prochaine échéance se déduit de l'étape (Bébé : 120 s, Ado : 300 s).
Reculer le temps en mode démo n'annule donc pas une évolution, et un chargement n'a rien de plus à restaurer.

## 5. Comment l'information circule

**Écran → modèle.** Les écrans appellent `ctx.session` (`feed`, `clean`, `poke`, `buy`, `finishMiniGame`...)
ou `ctx.demo`. Les réponses sont des valeurs simples, que l'écran traduit en message :
`bool`, `PokeResult`, `PurchaseResult`, pièces gagnées.

**Modèle → écran.** Ce qui arrive tout seul pendant `update` (évolution, créature qui devient agressive, mort)
est rangé dans une file de `GameEvent`. `PlayScreen::update` vide la file à chaque image :

| Évènement | Réaction de l'écran |
|---|---|
| `Evolved` | flash, pièces qui volent, message, sauvegarde |
| `BecameAggressive` | message d'alerte |
| `Died` | sauvegarde, fermeture des écrans du dessus, écran de game over |

**Écran → écran.** Un mini-jeu terminé ou une nouvelle créature doit laisser un message sur l'écran de partie.
Cet écran n'existe peut-être pas encore (après `replaceAll`). L'écran écrit donc `ctx.notify(message)`,
et `PlayScreen` le récupère avec `ctx.takeNotice()` à sa prochaine mise à jour.

Le diagramme `06_sequence_nourrir` montre le chemin complet d'un clic, de SFML jusqu'à la jauge.

## 6. Les espèces

Une espèce est une simple structure de données (`cfg::Species`), rangée dans le tableau `cfg::AllSpecies`.
Le reste du code ne cite jamais une espèce par son nom :
- **`Creature`** garde un pointeur vers son espèce et lui prend ses vitesses de besoins ;
- **`CreatureView`** cherche les images dans `assets/creatures/<id>/<forme>/<animation>_<n>.png`.
  Une animation absente est remplacée par `idle` de la même forme, puis par celle du bébé. Le seul fichier
  obligatoire est donc `baby/idle_0.png` ;
- **les textes** passent par `species::agree(espèce, masculin, féminin)` : « Ton nouveau navet est né ! »,
  « Ta nouvelle patate est née ! » ;
- **l'écran du nom** montre le choix de l'espèce seulement quand le tableau en contient plusieurs ;
- **la sauvegarde** écrit l'identifiant (`species=potato`). Un identifiant inconnu ou absent (ancienne sauvegarde)
  donne la première espèce du tableau.

## 7. La sauvegarde

- `GameSession::toSaveData()` et `loadSaveData()` font le lien entre la partie et une `SaveData` (une simple structure).
- `SaveManager` convertit cette structure en texte `clé=valeur`. Les nombres sont écrits avec la locale « classique »
  (point décimal), quel que soit le réglage du PC.
- L'écriture se fait dans `partie.sav.tmp`, puis le fichier est renommé. Si le renommage échoue (par exemple quand
  le fichier est ouvert ailleurs), l'ancien fichier est supprimé puis le renommage est retenté.
- La lecture est tolérante :
  - une ligne inconnue est ignorée ;
  - une valeur illisible, infinie ou hors limites garde sa valeur par défaut ;
  - les décors inconnus sont oubliés, et une espèce inconnue devient l'espèce par défaut.
- Sous Windows, le dossier est lu avec `_wgetenv` pour accepter les accents dans le nom d'utilisateur.
  Pour la même raison, `Assets` lit les fichiers en octets puis utilise `loadFromMemory`.

## 8. Le mode démo

`DemoMode` appartient à `Game`, pas à la partie, et n'est jamais sauvegardé.
C'est une classe amie de `GameSession` : elle seule peut changer l'horloge, les jauges ou les pièces
sans passer par les règles normales. Le reste du code ne peut pas tricher par erreur.

Pendant le mode démo, la créature est immortelle. En le quittant, la vitesse revient à x1.
« Remettre à zéro » garde l'espèce de la créature.

## 9. Les tests

**Tests du modèle** (`tests/`, exécutable `cesichi_tests`, enregistré dans CTest sous le nom `modele`).
- 58 tests répartis en 8 fichiers. Le petit framework fait maison est dans `check.hpp`.
- Un nouveau fichier de tests est compilé tout seul. Il faut seulement appeler sa fonction dans `tests/main.cpp`.
- Le hasard des mini-jeux utilise `std::mt19937` avec `rng() % n` et un mélange de Fisher-Yates écrit à la main.
  Une même graine donne donc la même partie sur tous les compilateurs. Ce n'est pas garanti avec
  `std::uniform_int_distribution` ni `std::shuffle`.

**Tests à l'écran** (`Scenario`). La variable `CESICHI_SCENARIO` donne un fichier d'actions :
`wait`, `key`, `text`, `click`, `move`, `shot`, `quit`.
- Chaque action devient un vrai `sf::Event`, qui suit le même chemin qu'une touche du clavier.
- Les captures sont prises juste avant `display()`.
- Pendant un scénario, la vraie souris et le vrai clavier sont ignorés.

Les scénarios de `tests/scenarios/` ont servi à vérifier toutes les fonctions du jeu et à produire les captures du README.

## 10. Écarts avec le plan de départ, et pourquoi

| Plan | Réalisé | Raison |
|---|---|---|
| `SaveData` dans `save/` | dans `model/` | `GameSession` la produit et la lit ; `save/` dépend du modèle, pas l'inverse |
| `EvolutionManager` qui retient la prochaine échéance | sans état, échéance déduite de l'étape | rien à sauvegarder, et le recul du temps en démo reste simple |
| évènement `PlayedMiniGame` | `Context::notify` / `takeNotice` | le résultat arrive quand l'écran de mini-jeu se ferme, pas pendant `update` |
| `SceneStack` avec `pop` / `push` | `ScreenStack`, avec en plus `popAbove` et `replaceAll` | une mort pendant un mini-jeu doit fermer tout ce qui est au-dessus de la partie |
| les écrans reçoivent `Game&` | ils reçoivent `Context&` | pas de dépendance circulaire ; un écran ne voit que ce dont il a besoin |
| une classe par menu | un seul `MenuScreen` et des fabriques | les 5 menus ne diffèrent que par le titre et les options |
| une seule créature, la patate | un catalogue d'espèces (`AllSpecies`) | ajouter une créature sans écrire de code |
| — | `GameWindow` | la gestion de la fenêtre (plein écran, bandes noires) sort de `Game` |
| — | `Scenario` | tester l'interface sans cliquer à la main |
| — | `view/Draw`, `view/CreatureEffects` | les petites fonctions de dessin partagées, et les effets autour de la créature |
| — | `UIButton`, `Particle` | énumérations des boutons et des particules de l'interface |

## 11. Choix faits quand la consigne n'était pas claire

- **Malade** : exactement 2 jauges presque vides. Avec 3, la créature est **Moribonde**.
- **Agressive** : affamée, mais ni malade ni moribonde (une créature mourante n'a plus la force de mordre).
- **Morte** : les 3 jauges à 0 exactement.
- **Une seule évolution par mise à jour** : en vitesse x100, on voit bien Bébé → Ado puis Ado → Adulte.
- **Les gains d'un mini-jeu** sont versés à la fermeture de l'écran de résultat. Un abandon (Échap) ne rapporte rien
  et ne coûte rien.
- **Un boost refusé** (jauge déjà à 95 ou plus) ne coûte rien.
- **Après une mort**, les pièces et les décors restent : « Nouvelle patate » garde la boutique.
  Seule « Nouvelle partie », après confirmation, remet tout à zéro.
- **Press Start 2P** n'a pas de majuscules accentuées : `draw` les remplace par la lettre simple dans les titres
  (« ÉGALITÉ » s'affiche « EGALITE »). Le texte en VT323 garde ses accents.
