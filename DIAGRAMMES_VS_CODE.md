# Des diagrammes au code

Le code suit les 8 diagrammes de `docs/Diagrammes_Cesichi.pdf` : mêmes classes, mêmes attributs, mêmes méthodes, mêmes seuils.
L'extension (menus, sauvegarde, plein écran, pièces, boutique, mini-jeux, monstre agressif) **ajoute** des classes sans rien retirer : elle est décrite dans le §4 et dans deux diagrammes complémentaires.

Ce document sert à trois choses :

1. **retrouver** où se trouve chaque classe du diagramme (§1) ;
2. **connaître les écarts** entre le diagramme et le code, avec leur raison (§2), pour pouvoir les justifier à la soutenance ;
3. **situer l'extension** par rapport aux diagrammes d'origine (§4).

Légende : ✅ identique au diagramme. ➕ ajout par rapport au diagramme. ✏️ signature légèrement différente.

---

## 1. Où est quoi

| Diagramme | Classe | Fichiers | |
|---|---|---|---|
| 01 Architecture | `Game` | `src/Game.hpp/.cpp` | ✅ (boucle `handleEvents → update → render`) |
| 02 Créature | `Need` | `src/model/Need.hpp/.cpp` | ✅ ➕ |
| | `Creature` | `src/model/Creature.hpp/.cpp` | ✅ ➕ |
| | `CreatureState` (enum) | `src/model/CreatureState.hpp` | ✅ |
| | `StateResolver` | `src/model/StateResolver.hpp/.cpp` | ✅ |
| 03 États | règles 80 / 20, états combinés | `StateResolver::resolve`, `Need::isAlmostFull/Empty` | ✅ |
| 04 Temps | `GameClock` | `src/time/GameClock.hpp/.cpp` | ✅ ➕ |
| | `EvolutionManager` | `src/time/EvolutionManager.hpp/.cpp` | ✅ ➕ |
| | `EvolutionStage`, `EvolutionForm` (enums) | `src/model/Evolution.hpp` | ✅ |
| 05 Évolution | l'organigramme (score, 65, 35, dernière échéance) | `EvolutionManager::update / determineForm / evolve` | ✅ |
| 06 Actions | `ActionController` | `src/actions/ActionController.hpp/.cpp` | ✅ ✏️ ➕ |
| | `MiniGame` (abstraite) | `src/actions/MiniGame.hpp` | ✅ ✏️ ➕ |
| | `RockPaperScissors`, `Choice` | `src/actions/RockPaperScissors.hpp/.cpp` | ✅ ➕ |
| | `MiniGameResult` (enum) | `src/actions/MiniGameResult.hpp` | ✅ |
| 07 Démo | `DemoMode` | `src/demo/DemoMode.hpp/.cpp` | ✅ ✏️ ➕ |
| 08 Affichage | `UI` | `src/ui/UI.hpp/.cpp` | ✅ ✏️ ➕ |
| | `Button`, `NeedBar` | `src/ui/Button.*`, `src/ui/NeedBar.*` | ✅ ➕ |
| | `CreatureView`, `Animation` | `src/ui/CreatureView.*`, `src/ui/Animation.*` | ✅ ➕ |

---

## 2. Les écarts, un par un

### Règle de lecture
Le diagramme montre le **contrat essentiel** de chaque classe (« accesseurs triviaux omis », dit le diagramme 02). Le code ajoute ce qu'il faut pour que ça fonctionne, jamais l'inverse : **rien de ce qui est dans un diagramme n'a été retiré ni renommé.**

### Modèle (diagrammes 02, 03)

| Où | Ajout | Pourquoi |
|---|---|---|
| `Need` | `getValue()`, `getName()` | Accesseurs « triviaux » omis par le diagramme. |
| `Creature` | `hasState(state)` | Pratique pour l'affichage et les tests (« la créature est-elle Sale ? »). |
| `Creature` | `setAge(seconds)` | Le mode démo décale le temps : l'âge doit suivre. |
| `Creature` | `getNeed(NeedKind)` + enum `NeedKind {Hunger, Cleanliness, Happiness}` | Le diagramme 07 écrit `setNeed(creature, need, v)` sans dire ce qu'est `need` : c'est cet enum. |
| `Creature` | `isDead()` | **Bonus** : mort quand les 3 jauges sont à 0. |
| `Creature` | `refreshStates()` privée | Appelle `StateResolver::resolve(*this)` : les états sont recalculés dans `update()` et après chaque action, jamais périmés. |

**Écart avec l'énoncé (à connaître).** L'énoncé écrit « Malade = plus de deux jauges presque vides ». Le diagramme 03 précise **« exactement 2 jauges ≤ 20 »**, et Moribonde = 3 jauges ≤ 20. Le code suit le **diagramme**. Avec « plus de deux », on obtiendrait « 3 jauges », c'est-à-dire exactement Moribonde, et Malade n'existerait jamais.

### Temps et évolution (diagrammes 04, 05)

| Où | Ajout | Pourquoi |
|---|---|---|
| `GameClock` | `getTimeScale()` | Le mode démo doit lire la vitesse actuelle pour passer à la suivante. |
| `EvolutionManager` | `static computeScore(creature)` | Le score (moyenne des 3 jauges) est un calcul pur : isolé, il se teste et s'affiche seul. |
| `EvolutionManager` | `hasNextDeadline()`, `getNextDeadline()` | L'interface affiche le compte à rebours « prochaine évolution dans… ». |
| `EvolutionManager` | `evolve(creature)` privée | Corps commun à `update` (échéance atteinte) et `forceEvolution` (mode démo), pour ne pas écrire deux fois la même logique. |
| `EvolutionManager` | 2ᵉ constructeur `EvolutionManager(vector<float>)` | Les tests peuvent choisir leurs propres échéances. Le constructeur par défaut lit `Config.hpp`. |

Comportement précisé : **une seule évolution par appel d'`update`**. Si le mode démo saute de 0 à 400 s d'un coup, la créature passe d'abord Ado, puis Adulte à l'image suivante : on ne saute jamais un stade.

### Actions et mini-jeu (diagramme 06)

| Où | Écart | Pourquoi |
|---|---|---|
| `Game::miniGame` | `std::unique_ptr<MiniGame>` au lieu de `MiniGame*` | Même rôle (0..1 partie en cours), mais la mémoire est libérée toute seule. Pas de `new` / `delete` à écrire ni à oublier. `startPlay()` renvoie donc un `unique_ptr` (le diagramme dit `MiniGame∗`). |
| `MiniGame::draw` | prend `sf::RenderTarget&` au lieu de `window` | `sf::RenderWindow` est une `RenderTarget` : ça accepte la fenêtre et permet de dessiner ailleurs (capture). |
| `MiniGameResult` | fichier à part | Évite que `Creature` (qui reçoit le résultat dans `play`) inclue tout le mini-jeu. |
| `RockPaperScissors` | `static compare(player, ai)`, `TotalRounds = 3`, accesseurs, constructeur avec graine | Règle du chifoumi testable seule ; tirages reproductibles dans les tests. |
| `RockPaperScissors` | état privé `phase`, `timer`, `playerScore`, `aiScore`… | Le diagramme ne montre que `playerChoice`, `aiChoice`, `round` : il faut aussi savoir où on en est (choix, révélation, résultat final). |

### Mode démo (diagramme 07)

| Où | Écart | Pourquoi |
|---|---|---|
| `DemoMode::speedUp` | prend `GameClock&` | Le diagramme écrit `speedUp()` sans paramètre ; or le mode démo **ne possède pas** l'horloge (flèche « accélère, règle le temps » vers `GameClock`). Il agit sur ce qu'on lui passe. |
| `DemoMode::handleEvent` | prend aussi `clock`, `creature`, `manager` | Même raison : `DemoMode` ne garde aucun pointeur vers les objets du jeu. |
| `DemoMode::setNeed` | `NeedKind` | Voir `Creature::getNeed`. |
| `DemoMode` | `shiftTime`, `adjustNeed` privées | Évitent la répétition dans `handleEvent` (+10 s / −60 s, etc.). |

### Affichage (diagramme 08)

| Où | Écart | Pourquoi |
|---|---|---|
| `UI::handleEvent` | renvoie un `UIAction {None, Feed, Clean, Play, OpenShop, OpenMenu, Poke}` (les 3 derniers viennent de l'extension) | `UI` ne modifie **pas** la créature : elle dit ce que le joueur a demandé, `Game` appelle `ActionController`. Séparation affichage / logique. |
| `UI::update` | `update(dt, creature)` | Les barres et la créature se mettent à jour d'après le modèle. |
| `UI` | `onAction`, `onEvolution`, `showMessage`, `setNextEvolution`, `setActionsEnabled`, `setDemoActive`, `drawNameScreen`, `drawGameOverScreen`, `drawDemoPanel`, `drawMessage` | Panneaux, messages, écrans de nom / fin de partie et panneau du mode démo. Ce sont les éléments d'interface que les diagrammes ne détaillent pas. |
| `Button`, `NeedBar` | icône, raccourci clavier, survol, couleur | Habillage. `isClicked(mousePos)` et `draw(...)` sont ceux du diagramme. |
| `Animation` | `loadFrames(prefix)`, `reset`, `isFinished`, option `loop` | Chargement des images `<préfixe>N.png` ; les réactions (manger, laver) ne bouclent pas. Le diagramme montre `frames`, `frameTime`, `update`, `getCurrentFrame`. |
| `CreatureView` | `current` est un `Animation*` ; `sprites` est une `map<string, AnimationSet>` (clé de forme, par exemple `"teen_favorable"` → ses animations) | Le diagramme dit `Animation current` et `map sprites`. Un pointeur évite de copier les images à chaque changement. 7 formes × 15 animations (dont « bite », la morsure du monstre affamé). |
| `CreatureView` | `triggerReaction`, `triggerEvolutionFlash`, `getFeetPosition`, `setWanderRange`, `dominantState`, `animationFor` | Réactions aux actions, flash d'évolution, promenade de la créature, et le choix de l'animation quand plusieurs états coexistent (`chooseAnimation`). |

### Fichiers sans classe dans les diagrammes

| Fichier | Rôle |
|---|---|
| `src/Config.hpp` | Toutes les constantes d'équilibrage : un seul endroit à modifier. |
| `src/ui/Resources.*` | Cache des images et des polices (chargées une seule fois) et recherche du dossier `assets/`. |
| `src/ui/DrawUtils.*` | Fonctions de dessin partagées (panneaux, textes, icônes, couleurs). |

### Bonus ajoutés hors diagrammes

| Bonus | Où |
|---|---|
| Choisir le nom de sa créature | `Game::Screen::NameEntry`, `Game::handleNameEvent`, `UI::drawNameScreen` |
| Mort + game over + nouvelle créature | `Creature::isDead`, `Game::Screen::GameOver`, `Game::adoptAnother` (ex-`restart`), `UI::drawGameOverScreen` |

---

## 3. Bien comprendre un point que l'on te demandera

**Pourquoi `Game` possède tout, et pourquoi les autres classes ne se connaissent pas ?**
`Game` crée `GameClock`, `Creature`, `EvolutionManager`, `ActionController`, `DemoMode` et `UI`, puis les fait travailler ensemble à chaque image. Les autres classes ne gardent **pas** de pointeur les unes vers les autres : on leur passe l'objet dont elles ont besoin en paramètre (`manager.update(creature, gameTime)`, `demo.handleEvent(event, clock, creature, manager)`). Résultat : chaque classe se teste seule (`tests/test_logic.cpp`) et on voit tout le flux de données au même endroit, dans `Game::update`.

---

## 4. L'extension : ce qui s'ajoute aux diagrammes

Deux diagrammes complémentaires (générés avec Graphviz) accompagnent le PDF d'origine :

![Classes de l'extension](docs/extension_classes.png)

![Navigation entre les écrans](docs/extension_navigation.png)

### 4.1 Où est quoi

| Fonction | Classe | Fichiers |
|---|---|---|
| Pièces | `Wallet` (`add`, `spend` refusé sans débit si pas assez) | `src/economy/Wallet.*` |
| Boutique : le catalogue | `Catalog`, `ShopItem`, `ItemCategory`, `AccessorySlot`, `BoostEffect` (8 accessoires, 5 boosts, 6 décors) | `src/shop/Catalog.*` |
| Boutique : les achats | `Shop::buy` / `Shop::toggle`, `PurchaseResult` | `src/shop/Shop.*` |
| Ce qu'on possède | `Inventory`, `Equipped` (tête, visage, cou), thème actif | `src/shop/Inventory.*` |
| Boosts temporaires | `ActiveBoosts` (potion de lenteur, trèfle) | `src/shop/ActiveBoosts.*` |
| Mini-jeux en plus | `CatchGame`, `MemoryGame`, `EchoGame`, `MiniGameKind`, `MiniGameUI` (dessin commun des écrans de fin) | `src/actions/*` |
| Sauvegarde | `SaveManager`, `SaveData`, `Settings`, format texte `clé=valeur` | `src/save/*` |
| Menus | `MenuList` (liste de choix souris / clavier), `MenuScreens` (pages `MenuPage`, résultats `MenuChoice`) | `src/ui/Menu.*`, `src/ui/MenuScreens.*` |
| Boutique (affichage) | `ShopScreen` (3 onglets, essayage, `Command`) | `src/ui/ShopScreen.*` |
| Accessoires dessinés | `Accessories` (suivent les images de la créature grâce aux ancres) | `src/ui/Accessories.*` |
| Plein écran | `Game::setFullscreen`, `updateView`, `remapMouse` | `src/Game.cpp` |
| Agressivité | `Creature::provoke`, `UI::isCreatureAggressive` | `src/model/Creature.*`, `src/ui/UI.*` |

### 4.2 Les choix de conception, un par un

| Choix | Pourquoi |
|---|---|
| **`MiniGame` ne change pas de forme** : 3 jeux de plus = 3 classes qui en héritent, plus `getKind()` et `ActionController::startPlay(kind)`. | C'est le but du diagramme 06 : `Game` ne connaît que l'interface. On a ajouté 3 jeux **sans modifier la boucle de `Game`** (sauf pour afficher le choix du jeu). |
| **`getKind()` dans `MiniGame`** | Les gains en pièces dépendent du jeu (facteur ×1, ×1,2, ×1,5, ×1,5). `Game` demande au jeu fini ce qu'il est au lieu de garder à part un `MiniGameKind`. |
| **Monnaie séparée de la créature** (`Wallet`, `Inventory`) | Les pièces et les achats **survivent à la mort** du monstre : ce sont ceux du joueur, pas de la créature. La sauvegarde les range dans une partie « profil ». |
| **`Creature::update(dt, decayFactor = 1)`** | La potion de lenteur ralentit la baisse des jauges. Le facteur est un paramètre : `Creature` ne connaît pas la boutique. Valeur par défaut = les anciens appels et les tests ne changent pas. |
| **`Shop` et `Catalog` sans état** (fonctions statiques) | Les règles d'achat se testent sans fenêtre ni fichier. `Shop::buy` ne débite rien si le résultat n'est pas `Ok`. |
| **Boutique = données, pas du code** | Ajouter un objet = une ligne dans `Catalog.cpp` (+ une image dans `assets/`). |
| **`MenuScreens` renvoie un `MenuChoice`, ne modifie rien** | Même principe que `UI::handleEvent → UIAction` : l'affichage dit ce que le joueur veut, `Game::handleMenuChoice` décide. |
| **Jeu en pause dans les menus et la boutique** | `Game::update` ne calcule pas `gameDt` quand un menu est ouvert : les jauges et le chronomètre d'évolution ne bougent plus. |
| **Vue logique 960×600** | Tout le dessin se fait dans un repère fixe ; le plein écran agrandit cette vue avec des barres noires si besoin. Les clics de souris sont convertis par `Game::remapMouse`, donc **les mini-jeux et les menus ne savent pas** qu'on est en plein écran. |
| **Plein écran = recréer la fenêtre** (mode du bureau) | Méthode portable avec SFML 2.6 ; si la création échoue, on retombe sur le mode fenêtré. |
| **Sauvegarde texte `clé=valeur`** | Lisible, déboguable, tolérante : une clé absente ou illisible prend sa valeur par défaut, un fichier abîmé est ignoré. Dossier propre à chaque système (`CESICHI_SAVE_DIR` pour le changer). |
| **Agressif = Affamée et ni Malade ni Moribonde** | Un monstre très affaibli n'a pas la force de s'énerver. C'est écrit dans les règles (page 4) pour que le comportement ne surprenne pas. |

### 4.3 Écarts par rapport aux signatures d'origine

| Où | Écart | Pourquoi |
|---|---|---|
| `ActionController::startPlay` | surcharge `startPlay(MiniGameKind)` ; `startPlay()` reste le chifoumi | Compatibilité avec le diagramme et les tests. |
| `ActionController` | `static reward(kind, result)` | Calcul des pièces isolé et testable. |
| `DemoMode::handleEvent` | surcharge avec `Wallet&` | La touche `G` donne des pièces sans que `DemoMode` possède le portefeuille. |
| `Creature` | `provoke()` (renvoie vrai si le monstre mord) | L'effet (bonheur −4) reste dans le modèle ; l'interface ne fait que le montrer. |
| `UI` | `SceneLayout` (Normal / Demo / Menu / Shop), `HudData`, `drawHudExtras` | Le décor et l'emplacement de la créature changent selon l'écran (menu, boutique avec essayage). |
| `Game::restart` | renommé `Game::adoptAnother` | Le nom dit ce que ça fait : nouveau monstre, **pièces et achats conservés**. Une « nouvelle partie » depuis le menu efface tout. |
