# Guide du code de Cesichi : les commandes à connaître pour la soutenance

Ce guide te sert à **expliquer le code à l'oral**. Il va du plus important au plus détaillé :

1. le cœur du jeu en 4 idées ;
2. la boucle de jeu, ligne par ligne ;
3. les commandes C++ qui reviennent partout, avec un exemple pris dans **ton** code ;
4. les commandes SFML (la bibliothèque graphique) ;
5. les fonctions du jeu à savoir expliquer ;
6. le trajet complet d'un clic sur « Nourrir » (parfait pour une question piège) ;
7. les questions probables du jury, avec une réponse courte.

> Conseil : lis les parties 1, 2 et 6 en premier. Si tu sais les raconter sans regarder, tu sais expliquer le jeu.

---

## 1. Le cœur du jeu en 4 idées

| Idée | En une phrase | Où |
|---|---|---|
| **Game possède tout** | `Game` crée tous les objets (patate, horloge, porte-monnaie, interface…) et les fait travailler ensemble à chaque image. | `Game.hpp` |
| **La boucle de jeu** | 60 fois par seconde : lire le clavier/souris → mettre à jour la logique → dessiner. | `Game::run` |
| **Deux temps** | Le temps *réel* pour les animations, le temps *de jeu* (accélérable en démo) pour les jauges et l'évolution. | `Game::update`, `GameClock` |
| **Séparer logique et affichage** | Le modèle (`Creature`, `Need`) ne dessine rien ; l'affichage (`UI`) ne modifie rien : il dit à `Game` ce que le joueur veut (`UIAction`). | `model/` vs `ui/` |

---

## 2. La boucle de jeu, ligne par ligne

```cpp
void Game::run() {
    sf::Clock frameClock;
    while (window.isOpen()) {
        const float dt = std::min(frameClock.restart().asSeconds(), cfg::MaxFrameDt);
        handleEvents();
        if (!window.isOpen()) break;
        update(dt);
        render();
    }
}
```

| Ligne | Ce qu'elle fait |
|---|---|
| `sf::Clock frameClock;` | Un chronomètre SFML. |
| `while (window.isOpen())` | On tourne tant que la fenêtre n'est pas fermée : **une itération = une image**. |
| `frameClock.restart().asSeconds()` | Donne le temps écoulé depuis la dernière image (≈ 0,016 s à 60 images/s) **et** remet le chrono à zéro. C'est `dt` (« delta time »). |
| `std::min(..., cfg::MaxFrameDt)` | Si la fenêtre a été bloquée (déplacée…), `dt` serait énorme : on le plafonne à 0,1 s pour éviter un saut brutal. |
| `handleEvents()` | 1) Lire les événements (clics, touches). |
| `update(dt)` | 2) Faire avancer la logique de `dt` secondes. |
| `render()` | 3) Tout redessiner. |

**Pourquoi `dt` ?** Pour que le jeu aille à la même vitesse sur un PC rapide ou lent : les jauges baissent de `vitesse × dt` à chaque image, donc de `vitesse` par seconde quel que soit le nombre d'images.

### `update` : les deux temps

```cpp
const float gameDt = clock.update(realDt);                 // temps de jeu = temps réel × vitesse
creature.update(gameDt, boosts.getDecayFactor());          // les jauges baissent
boosts.update(gameDt);
evolution.update(creature, clock.getGameTime());           // échéance atteinte ? -> évolution
```

et dans `GameClock` :

```cpp
float GameClock::update(float realDt) {
    const float gameDt = realDt * timeScale;   // timeScale = 1 en jeu normal, jusqu'à 100 en démo
    gameSeconds += gameDt;
    return gameDt;
}
```

Si le jeu est en pause (menu ou boutique), `update` s'arrête **avant** ces lignes : le temps de jeu ne bouge plus.

### `render` : effacer, dessiner, afficher

```cpp
window.clear(sf::Color::Black);   // on efface l'image précédente
... dessin du décor, de la patate, des boutons ...
window.display();                 // on montre la nouvelle image d'un coup
```

On dessine dans une image cachée puis `display()` l'affiche d'un coup (« double tampon ») : pas de scintillement.

---

## 3. Les commandes C++ qui reviennent partout

### 3.1 `class`, `public`, `private` : l'encapsulation

```cpp
class Wallet {
public:
    bool spend(int amount);   // ce que les autres ont le droit d'appeler
private:
    int coins;                // personne d'autre ne peut toucher directement aux pièces
};
```

- **`public`** : ce que les autres classes peuvent utiliser.
- **`private`** : les données internes, protégées.
- **Pourquoi ?** Personne ne peut écrire `coins = -50`. Il faut passer par `spend`, qui vérifie. C'est **l'encapsulation**.

### 3.2 Le constructeur et la liste d'initialisation

```cpp
Creature::Creature(std::string name)
    : name(std::move(name)),
      hunger("Faim", cfg::HungerDecayPerSecond),
      cleanliness("Propreté", cfg::CleanlinessDecayPerSecond),
      happiness("Bonheur", cfg::HappinessDecayPerSecond),
      age(0.f),
      stage(EvolutionStage::Baby),
      form(EvolutionForm::Neutral) {
    refreshStates();
}
```

- Le **constructeur** est appelé à la création de l'objet. Il porte le nom de la classe et n'a pas de type de retour.
- La partie après `:` est la **liste d'initialisation** : chaque attribut est construit directement avec sa valeur. C'est obligatoire pour `hunger`, qui est un objet `Need` sans constructeur par défaut.
- `std::move(name)` : on « déplace » la chaîne au lieu de la copier (plus rapide, même résultat).
- `0.f` : le `f` veut dire `float`.

### 3.3 Les références `&` et `const`

```cpp
void feed(Creature& creature);                 // & : on travaille sur la VRAIE patate, pas une copie
void draw(sf::RenderTarget& window, const Need& need) const;
```

| Écriture | Sens |
|---|---|
| `Creature& c` | **Référence** : `c` est un autre nom pour l'objet d'origine. Les modifications se voient dehors. Pas de copie. |
| `const Need& n` | Référence **en lecture seule** : pas de copie, et interdiction de modifier. |
| `float getValue() const` | Le `const` **après** les parenthèses : cette méthode promet de ne rien modifier dans l'objet. |

**Pourquoi c'est important chez toi :** `Game` passe ses objets en référence aux autres (`evolution.update(creature, ...)`), donc les classes n'ont pas besoin de garder des pointeurs les unes vers les autres.

### 3.4 `enum class` + `switch`

```cpp
enum class MiniGameResult { Win, Draw, Lose };

switch (result) {
    case MiniGameResult::Win:  happiness.increase(cfg::PlayHappinessWin);  break;
    case MiniGameResult::Draw: happiness.increase(cfg::PlayHappinessDraw); break;
    case MiniGameResult::Lose: happiness.increase(cfg::PlayHappinessLose); break;
}
```

- `enum class` : une liste fermée de valeurs nommées. On écrit `MiniGameResult::Win` (pas juste `Win`), ce qui évite les confusions.
- `switch` / `case` / `break` : choisir quoi faire selon la valeur. **Ne jamais oublier `break`**, sinon on « tombe » dans le cas suivant.
- Dans ton code : `CreatureState`, `EvolutionStage`, `EvolutionForm`, `UIAction`, `MenuPage`, `PurchaseResult`…

### 3.5 Les méthodes `static`

```cpp
class StateResolver {
public:
    static std::vector<CreatureState> resolve(const Creature& creature);
};
// appel : StateResolver::resolve(*this);
```

- Une méthode `static` appartient à la classe, pas à un objet. On l'appelle avec `NomClasse::methode(...)`, sans créer d'objet.
- Utilisée pour les calculs « purs » : `StateResolver::resolve`, `EvolutionManager::computeScore`, `Shop::buy`, `Catalog::find`, `ActionController::reward`.
- **Avantage :** ça se teste facilement (on donne une entrée, on vérifie la sortie).

### 3.6 Héritage, `virtual`, `override` : le polymorphisme

```cpp
class MiniGame {                                   // classe ABSTRAITE (on ne peut pas en créer)
public:
    virtual ~MiniGame() = default;
    virtual void update(float dt) = 0;             // "= 0" : méthode virtuelle PURE, chaque jeu DOIT l'écrire
    virtual bool isFinished() const = 0;
    virtual MiniGameResult getResult() const = 0;
    ...
};

class CatchGame : public MiniGame {                // CatchGame HÉRITE de MiniGame
public:
    void update(float dt) override;                // "override" : je remplace la version de MiniGame
    ...
};
```

- **Héritage** (`: public MiniGame`) : `CatchGame` *est un* `MiniGame`.
- **`virtual`** : au moment de l'appel, C++ choisit la version de la **vraie** classe de l'objet.
- **`= 0`** : la méthode n'a pas de code dans `MiniGame`, donc `MiniGame` est **abstraite**.
- **`override`** : le compilateur vérifie qu'on remplace bien une méthode existante (protection contre les fautes de frappe).
- **Destructeur virtuel** : obligatoire pour qu'un `CatchGame` soit bien détruit quand on le manipule comme un `MiniGame`.

**La phrase à dire au jury :** « `Game` ne connaît que `MiniGame`. Il appelle `miniGame->update(dt)` sans savoir si c'est le chifoumi ou le memory. J'ai ajouté 3 jeux sans toucher à la boucle de `Game` : c'est le polymorphisme. »

### 3.7 `std::unique_ptr` : un pointeur qui se libère tout seul

```cpp
std::unique_ptr<MiniGame> miniGame;                 // dans Game : 0 ou 1 partie en cours

return std::make_unique<CatchGame>();               // crée le jeu (ActionController::startPlay)
if (miniGame) { miniGame->update(realDt); }         // y a-t-il une partie ?
miniGame.reset();                                   // fin de partie : l'objet est détruit
```

- Un **pointeur** contient l'adresse d'un objet ; `->` sert à appeler une méthode à travers lui.
- `unique_ptr` est un pointeur « intelligent » : quand on fait `reset()` (ou quand `Game` disparaît), l'objet est **détruit automatiquement**. Il n'y a pas de `new`/`delete` à gérer, donc pas de fuite mémoire.
- `if (miniGame)` est vrai si une partie existe.
- C'est grâce au pointeur qu'on peut ranger **n'importe quel** mini-jeu dans la même variable (polymorphisme).

### 3.8 `std::vector` : le tableau qui grandit

```cpp
std::vector<CreatureState> states;
states.push_back(CreatureState::Hungry);           // ajoute à la fin

std::vector<Button> buttons;
buttons.emplace_back("Jouer", "ui/action_play.png", "J", rect, couleur);   // construit directement dedans

std::find(states.begin(), states.end(), s) != states.end();    // "s est-il dans la liste ?"
```

| Commande | Rôle |
|---|---|
| `push_back(x)` | Ajoute `x` à la fin. |
| `emplace_back(args...)` | Construit l'objet directement dans le vecteur (évite une copie). |
| `size()` | Nombre d'éléments. |
| `std::find(debut, fin, x)` | Cherche `x` ; renvoie `end()` s'il n'y est pas (utilisé dans `Creature::hasState`). |
| `for (const auto& b : buttons)` | Parcourt chaque élément (voir 3.11). |

### 3.9 `std::map` : un dictionnaire clé → valeur

```cpp
static std::map<std::string, sf::Texture> textures;     // "ui/coin.png" -> l'image chargée
auto it = textures.find(relativePath);
if (it == textures.end()) {                             // pas encore chargée ?
    ... charger depuis le disque ...
    it = textures.emplace(relativePath, std::move(t)).first;
}
return it->second;                                      // second = la valeur (first = la clé)
```

C'est le **cache d'images** de `Resources::texture` : chaque image est lue sur le disque **une seule fois**, puis réutilisée. Le mot `static` dans la fonction veut dire que la `map` survit entre deux appels.

Autres `map` : `CreatureView::sprites` (`"teen_favorable"` → ses animations).

### 3.10 `std::clamp`, `std::min`, `std::max` : borner une valeur

```cpp
void Need::setValue(float v) { value = std::clamp(v, 0.f, cfg::NeedMax); }   // toujours entre 0 et 100
```

- `std::clamp(v, min, max)` : ramène `v` dans l'intervalle.
- `std::min(a, b)` / `std::max(a, b)` : le plus petit / le plus grand.
- **C'est pour ça qu'une jauge ne dépasse jamais 100 ni ne descend sous 0** : toutes les modifications (`increase`, `decrease`, `update`) passent par `setValue`.

### 3.11 La boucle « pour chaque » et `auto`

```cpp
for (const Need* n : {&hunger, &cleanliness, &happiness}) {
    if (n->isAlmostFull()) ++full;
    if (n->isAlmostEmpty()) ++empty;
}
```

- `for (x : liste)` parcourt chaque élément.
- `&hunger` = l'adresse de `hunger` ; `n->` appelle une méthode à travers ce pointeur.
- `auto` laisse le compilateur deviner le type : `for (const auto& b : buttons)`.
- `++full` ajoute 1.

### 3.12 `constexpr` et le `namespace cfg` : toutes les constantes au même endroit

```cpp
namespace cfg {
constexpr float FeedHungerGain = 30.f;
constexpr int   FeedCost = 5;          // nourrir coûte 5 pièces
constexpr float FavorableScore = 65.f;
}
// utilisation : cfg::FeedCost
```

- `constexpr` : une constante connue **à la compilation**, impossible à modifier.
- `namespace cfg` : un « dossier » de noms ; on écrit `cfg::` devant.
- **Argument pour le jury :** pour rééquilibrer le jeu (prix du repas, vitesse des jauges, seuils d'évolution), on ne modifie **que** `Config.hpp`.

### 3.13 Les nombres aléatoires

```cpp
std::mt19937 rng;                                                   // générateur ("Mersenne Twister")
aiChoice = AllChoices[std::uniform_int_distribution<int>(0, 2)(rng)];  // nombre entre 0 et 2 inclus
```

- `mt19937` produit des nombres pseudo-aléatoires de qualité.
- `uniform_int_distribution<int>(0, 2)` : tirage équitable entre 0 et 2.
- Les mini-jeux ont un **second constructeur avec une graine** (`RockPaperScissors(unsigned seed)`) : avec la même graine, les tirages sont toujours les mêmes, donc **les tests sont reproductibles**.

### 3.14 Les erreurs : `throw`, `try`, `catch`

```cpp
// Resources.cpp : une image manque -> on lance une erreur
if (!t.loadFromFile(path(relativePath))) throw std::runtime_error("Image introuvable : " + relativePath);

// main.cpp : on attrape toute erreur et on l'affiche proprement
try {
    Game game;
    game.run();
} catch (const std::exception& e) {
    std::cerr << "Erreur : " << e.what() << std::endl;
    return 1;
}
```

- `throw` interrompt le programme et remonte jusqu'au premier `catch` qui correspond.
- `e.what()` donne le message. `return 1` signale un échec au système.

### 3.15 Les petits mots qu'on te demandera peut-être

| Mot | Sens | Exemple chez toi |
|---|---|---|
| `#pragma once` | N'inclure ce fichier `.hpp` qu'une fois par compilation. | en tête de chaque `.hpp` |
| `#include "..."` | Copier le contenu d'un autre fichier (souvent un `.hpp`). | `#include "model/Creature.hpp"` |
| `.hpp` / `.cpp` | Le `.hpp` **déclare** (ce que la classe sait faire), le `.cpp` **définit** (comment). | `Need.hpp` / `Need.cpp` |
| `Classe::methode` | « la méthode `methode` de la classe `Classe` », pour l'écrire dans le `.cpp`. | `void Need::update(float dt)` |
| `*this` | L'objet courant lui-même. | `StateResolver::resolve(*this)` |
| `static_cast<int>(x)` | Conversion de type explicite. | `static_cast<int>(creature.getStage())` |
| `std::to_string(5)` | Nombre → texte. | `"Nourrir (" + std::to_string(cfg::FeedCost) + ")"` |
| `std::optional<T>` | « une valeur, ou rien ». | `dominantState` renvoie un état, ou rien si tout va bien |
| `nullptr` | Pointeur vide. | `Catalog::find` renvoie `nullptr` si l'objet n'existe pas |
| `= default` | « le compilateur écrit ce code pour moi ». | `virtual ~MiniGame() = default;` |
| `explicit` | Empêche une conversion automatique cachée. | `explicit Wallet(int initialCoins = 0)` |
| valeur par défaut | Paramètre facultatif. | `update(float dt, float decayFactor = 1.f)` |

---

## 4. Les commandes SFML (graphismes, clavier, souris)

| Commande | Rôle |
|---|---|
| `sf::RenderWindow window` | La fenêtre du jeu. |
| `window.pollEvent(event)` | Récupère **un** événement en attente (clic, touche, fermeture). On l'appelle dans un `while` pour tous les traiter. |
| `event.type == sf::Event::Closed` | L'utilisateur a cliqué sur la croix. |
| `sf::Event::KeyPressed` + `event.key.code == sf::Keyboard::N` | La touche N a été pressée (raccourci Nourrir). |
| `sf::Event::MouseButtonPressed` + `event.mouseButton.x/y` | Clic de souris et sa position. |
| `sf::Clock` / `restart()` | Chronomètre (mesure de `dt`). |
| `sf::Texture` + `loadFromFile(...)` | Une image chargée en mémoire (carte graphique). |
| `setSmooth(false)` | Pas de lissage : garde l'effet **pixel art** net quand on agrandit ×5. |
| `sf::Sprite` + `setScale(5, 5)` | Un dessin qui affiche une texture, ici agrandie 5 fois. |
| `sf::FloatRect` + `contains(point)` | Rectangle ; « la souris est-elle dans ce bouton ? » (`Button::isClicked`). |
| `sf::Vector2f` | Un couple (x, y) de `float` : position, vitesse. |
| `sf::Color(r, g, b)` | Une couleur. |
| `window.clear()` / `window.draw(x)` / `window.display()` | Effacer / dessiner / afficher l'image. |
| `sf::View` | La « caméra » : le jeu dessine toujours en 960×600, la vue l'agrandit en plein écran. |

---

## 5. Les fonctions du jeu à savoir expliquer

### `Need` : une jauge (Faim, Propreté, Bonheur)

```cpp
void Need::update(float dt)          { decrease(decayPerSecond * dt); }   // baisse avec le temps
void Need::increase(float amount)    { setValue(value + amount); }
void Need::decrease(float amount)    { setValue(value - amount); }
void Need::setValue(float v)         { value = std::clamp(v, 0.f, cfg::NeedMax); }
bool isAlmostFull()  const { return value >= 80; }
bool isAlmostEmpty() const { return value <= 20; }
```

À dire : « Tout passe par `setValue`, qui borne entre 0 et 100. »

### `Creature` : la patate

| Méthode | Effet |
|---|---|
| `update(dt, decayFactor)` | Les 3 jauges baissent (`decayFactor` = 0,5 avec la potion de lenteur), l'âge augmente, les états sont recalculés. |
| `feed()` | Faim +30, bonheur +4. **Le prix (5 pièces) est payé avant, dans `Game`.** |
| `clean()` | Propreté +35. |
| `play(result)` | Bonheur +35 / +22 / +12 selon victoire, nul ou défaite ; faim −6 et propreté −8. |
| `provoke()` | Si elle est affamée : elle mord, bonheur −4, renvoie `true`. |
| `isDead()` | Vrai si les 3 jauges sont à 0. |
| `refreshStates()` | `states = StateResolver::resolve(*this)` : appelé après **chaque** changement, donc les états ne sont jamais périmés. |

### `StateResolver::resolve` : jauges → états

1. Pour chaque jauge : `>= 80` → Repue / Propre / Heureuse ; `<= 20` → Affamée / Sale / Triste.
2. On **compte** : 3 pleines → En pleine forme ; **exactement 2** vides → Malade ; 3 vides → Moribonde.
3. Les états **se cumulent** (on peut être Sale ET Triste).

### `EvolutionManager` : grandir

```cpp
void EvolutionManager::update(Creature& creature, float gameTime) {
    if (!hasNextDeadline()) return;                      // déjà adulte : plus rien
    if (gameTime >= getNextDeadline()) evolve(creature); // 120 s puis 300 s
}
EvolutionForm EvolutionManager::determineForm(const Creature& creature) const {
    const float score = computeScore(creature);          // moyenne des 3 jauges
    if (score >= 65) return EvolutionForm::Favorable;
    if (score < 35)  return EvolutionForm::Unfavorable;
    return EvolutionForm::Neutral;
}
```

`evolve` passe Bébé → Ado → Adulte avec la forme calculée **à cet instant**, puis passe à l'échéance suivante (`++nextDeadline`).

### `Wallet::spend` : payer

```cpp
bool Wallet::spend(int amount) {
    if (amount < 0 || amount > coins) return false;   // pas assez : RIEN n'est débité
    coins -= amount;
    return true;
}
```

Le `bool` renvoyé permet à l'appelant de savoir si l'achat a réussi. C'est utilisé par la boutique **et** par le repas.

### `Shop::buy` : la boutique

Dans l'ordre :
1. l'objet existe ? ;
2. déjà possédé ? ;
3. boost inutile (jauge déjà pleine) ? ;
4. `wallet.spend(prix)` ;
5. selon la catégorie : accessoire (ajouter + porter), thème (ajouter + sélectionner) ou boost (appliquer).

Chaque échec renvoie un `PurchaseResult` différent, et l'interface affiche le message adapté.

### `Game::finishMiniGame` : fin d'un mini-jeu

```cpp
actions.endPlay(creature, result);                                    // bonheur selon le résultat
const int coins = ActionController::reward(kind, result) * boosts.getCoinMultiplier();
wallet.add(coins);                                                    // pièces gagnées (x2 avec le trèfle)
miniGame.reset();                                                     // la partie est détruite
```

### `Animation::update` et `CreatureView::chooseAnimation` : l'affichage de la patate

- `Animation` garde une liste d'images. `update(dt)` accumule le temps, et toutes les 0,22 s passe à l'image suivante (retour à 0 si l'animation boucle).
- `chooseAnimation` choisit **quoi** jouer, par priorité : morte → morsure → réaction (manger, laver) → état le plus grave → `idle` (au repos).

### `SaveData::toText` / `SaveManager::save` : la sauvegarde

La partie est écrite dans un fichier texte `clé=valeur` (`coins=42`, `theme=meadow`…). C'est lisible, et une ligne abîmée reprend sa valeur par défaut. Les pièces et les achats sont dans le « profil », qui survit à la mort de la patate.

---

## 6. Le trajet complet d'un clic sur « Nourrir (5) »

C'est **l'exemple idéal** à dérouler si le jury demande « montrez-moi comment ça marche » : il traverse toutes les couches.

1. **SFML** : le joueur clique, `window.pollEvent(event)` renvoie un `MouseButtonPressed` (dans `Game::handleEvents`).
2. **Affichage → intention** : `UI::handleEvent` teste chaque bouton avec `isClicked(position)`. Le bouton 0 est touché, donc il renvoie `UIAction::Feed`. *L'UI ne touche pas à la patate.* (La touche `N` donne le même résultat.)
3. **Décision** : `Game::performAction(UIAction::Feed)`.
4. **Paiement** : `wallet.spend(cfg::FeedCost)`. S'il renvoie `false`, on affiche « Pas assez de pièces ! » et on s'arrête : rien n'est débité, la patate ne mange pas.
5. **Logique** : `actions.feed(creature)` appelle `creature.feed()`, donc `hunger.increase(30)` (borné à 100 par `setValue`), `happiness.increase(4)` et `refreshStates()`.
6. **États** : `StateResolver::resolve` recalcule la liste. Si la faim dépasse 20, « Affamée » disparaît, et avec lui l'agressivité.
7. **Retour visuel** : `ui.onAction(UIAction::Feed)` lance l'animation `eat` et des pommes en particules.
8. **Image suivante** : `render()` redessine la jauge plus pleine et le compteur de pièces diminué.

---

## 7. Questions probables du jury (et réponse courte)

| Question | Réponse |
|---|---|
| Pourquoi `dt` ? | Pour que la vitesse du jeu ne dépende pas du nombre d'images par seconde. |
| À quoi sert `GameClock` ? | Séparer temps réel et temps de jeu, pour accélérer le jeu en mode démo sans accélérer les animations. |
| Pourquoi `MiniGame` est abstraite ? | Pour le polymorphisme : `Game` manipule n'importe quel mini-jeu de la même façon ; ajouter un jeu ne demande pas de modifier `Game`. |
| Pourquoi `unique_ptr` et pas `new`/`delete` ? | Libération automatique de la mémoire : pas de fuite possible. |
| Pourquoi les classes ne gardent pas de pointeurs entre elles ? | `Game` leur passe les objets en paramètre (par référence). Chaque classe se teste seule et tout le flux est visible dans `Game::update`. |
| Pourquoi `Wallet` est séparé de `Creature` ? | Les pièces appartiennent au **joueur** : elles survivent à la mort de la patate. Et nourrir doit vérifier le solde avant d'agir sur la patate. |
| Comment as-tu rendu la nourriture payante ? | Une constante `cfg::FeedCost = 5`, et dans `Game::performAction` un `wallet.spend` avant `actions.feed` ; si le paiement échoue, message et rien ne se passe. |
| Que se passe-t-il si on n'a plus de pièces ? | On ne peut plus nourrir, mais un mini-jeu rapporte toujours au moins 2 pièces, même perdu : le joueur n'est jamais bloqué. |
| Malade = « plus de deux jauges » ? | Le code suit le diagramme : **exactement 2** jauges ≤ 20 = Malade, 3 = Moribonde (sinon « Malade » n'existerait jamais). |
| Comment changer l'équilibrage ? | Uniquement dans `Config.hpp`. |
| Comment as-tu fait la patate ? | Les images sont générées par un script Python (`tools/make_assets.py`) : j'ai changé la forme, les couleurs et les détails (pousse, germes), puis relancé le script. Le code C++ n'a pas changé, il charge les images par leur nom. |
| Comment est-ce testé ? | `tests/test_logic.cpp` teste la logique sans fenêtre (jauges, états, évolution, boutique, mini-jeux avec graine fixe). Lancement : `ctest --test-dir build --output-on-failure`. |

---

## 8. Mini-lexique

- **Classe / objet** : la classe est le plan (`Creature`), l'objet est une patate précise créée à partir de ce plan.
- **Attribut / méthode** : une donnée de l'objet (`coins`) / une fonction de l'objet (`spend`).
- **Encapsulation** : cacher les données (`private`) et n'y accéder que par des méthodes qui vérifient.
- **Héritage** : une classe reprend une autre et la complète (`CatchGame : public MiniGame`).
- **Polymorphisme** : un même appel (`miniGame->update`) exécute un code différent selon le vrai type de l'objet.
- **Composition** : un objet en contient d'autres et les fait vivre (`Creature` contient 3 `Need`, `Game` contient tout).
- **Référence (`&`)** : un autre nom pour un objet existant, sans copie.
- **Pointeur (`*`, `->`)** : une variable qui contient l'adresse d'un objet.
- **`dt`** : le temps écoulé depuis l'image précédente.
- **Boucle de jeu** : événements → mise à jour → dessin, répété à chaque image.
