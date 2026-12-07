# Ajouter quelque chose au jeu

Ce guide s'adresse à quelqu'un qui découvre le code. Chaque recette dit **quels fichiers toucher**, dans l'ordre,
et comment vérifier le résultat. Pour comprendre l'organisation générale, voir [ARCHITECTURE.md](ARCHITECTURE.md).

| Je veux... | Fichiers à toucher | Difficulté |
|---|---|---|
| [changer une valeur](#1-changer-une-valeur) (vitesse, prix, durée...) | `src/Config.hpp` | 1 ligne |
| [ajouter une créature](#2-ajouter-une-créature) | `src/Config.hpp` + un dossier d'images | 1 ligne + images |
| [ajouter un article à la boutique](#3-ajouter-un-article-à-la-boutique) | `src/Config.hpp`, `src/model/Shop.cpp` (+ une image) | 2 lignes |
| [ajouter un mini-jeu](#4-ajouter-un-mini-jeu) | 2 nouvelles classes + 1 ligne dans `src/screens/MiniGames.cpp` | une petite classe |
| [ajouter un écran](#5-ajouter-un-écran) | 1 nouvelle classe + l'endroit qui l'ouvre | une petite classe |
| [ajouter une action](#6-ajouter-une-action-du-joueur) (un 5e bouton) | modèle, interface, écran de partie | plusieurs fichiers |

Quelques règles valent pour toutes les recettes :

- **Les fichiers `.cpp` sont trouvés tout seuls** par CMake. Un nouveau fichier dans `src/model`, `src/screens`...
  est compilé sans toucher à `CMakeLists.txt`.
- **Les images** de `assets/` sont recopiées à côté du jeu à chaque compilation.
- **Les règles du jeu vont dans `src/model/`**, sans SFML. L'affichage va dans `src/view/` et `src/screens/`.
- **Pas de nombre en dur dans le code** : une valeur de jeu va dans `src/Config.hpp`.
- **Avant de rendre ton travail** : la compilation ne doit donner aucun avertissement, `ctest` doit passer,
  et une partie lancée avec ta nouveauté doit marcher.

---

## 1. Changer une valeur

Tout est dans [`src/Config.hpp`](../src/Config.hpp) (espace de noms `cfg`), rangé par thème et commenté :
- les besoins et les espèces ;
- les actions, l'évolution et les pièces ;
- les mini-jeux, la boutique et le mode démo ;
- l'affichage et la sauvegarde.

Change la valeur, recompile, c'est tout.
Pense à mettre à jour [REGLES_DU_JEU.md](../REGLES_DU_JEU.md) si la règle change pour le joueur.
L'écran des règles, lui, lit directement `Config.hpp`.

---

## 2. Ajouter une créature

Une créature, c'est **une ligne de données** et **un dossier d'images**. Aucun autre code à écrire.

### Étape 1 : la déclarer

Dans [`src/Config.hpp`](../src/Config.hpp), ajoute une ligne à `AllSpecies` :

```cpp
inline constexpr Species AllSpecies[] = {
    {"potato", "patate", true, 0.55f, 0.35f, 0.45f, "Gourmande et câline, elle grandit vite."},
    {"turnip", "navet", false, 0.90f, 0.30f, 0.30f, "Toujours affamé, mais très propre."},   // <- nouvelle
};
```

| Champ | Exemple | Rôle |
|---|---|---|
| `id` | `"turnip"` | nom du dossier d'images ; minuscules, sans espace ni accent ; ne plus le changer ensuite (il est écrit dans les sauvegardes) |
| `name` | `"navet"` | nom commun en minuscules, utilisé dans les phrases (« Ton nouveau navet... ») |
| `feminine` | `false` | accorde toutes les phrases : « il est né », « Affamé », « Prends bien soin de lui » |
| `hungerDecay`, `cleanlinessDecay`, `happinessDecay` | `0.90f`... | ce que perd chaque jauge par seconde de jeu (la patate : 0,55 / 0,35 / 0,45) |
| `description` | `"..."` | une phrase montrée quand on choisit l'espèce |

Dès qu'il y a deux espèces, l'écran du nom propose de choisir (flèches gauche et droite, ou clic sur les flèches).
La première ligne reste l'espèce par défaut.

### Étape 2 : ses images

Crée le dossier `assets/creatures/<id>/` (ici `assets/creatures/turnip/`), avec un sous-dossier par forme :

```
assets/creatures/turnip/
  baby/                idle_0.png, idle_1.png, ..., happy_0.png, ...
  teen_neutral/        (ado, forme neutre)
  teen_favorable/      (ado bien soigné)
  teen_unfavorable/    (ado mal soigné)
  adult_neutral/   adult_favorable/   adult_unfavorable/
```

Dans chaque dossier, une animation est une suite d'images `<nom>_0.png`, `<nom>_1.png`... sans trou dans les
numéros. Elle défile à 0,22 s par image. Les noms possibles :

| Animation | Quand elle est jouée |
|---|---|
| `idle` | au repos (**la seule obligatoire**) |
| `happy`, `content`, `shiny`, `thriving` | heureuse, repue, propre, en pleine forme |
| `hungry`, `dirty`, `sad`, `sick`, `dying` | affamée, sale, triste, malade, moribonde |
| `eat`, `clean`, `play` | juste après Nourrir, Nettoyer, un câlin |
| `bite` | quand elle mord (patate agressive) |
| `dead` | morte (écran de game over) |

**Format des images :**
- PNG avec fond transparent, **56 × 56 pixels** ;
- le milieu des pieds au point (28, 52) ;
- le jeu les agrandit 5 fois, sans lissage : c'est du pixel art.

**Il n'est pas nécessaire de tout dessiner.** Une animation qui manque est remplacée par `idle` de la même forme,
et une forme qui manque par `baby`. Avec le seul fichier `baby/idle_0.png`, la créature marche déjà, à toutes les
étapes. Tu peux ensuite ajouter les images une par une. Si même `baby/idle_0.png` manque, le jeu écrit dans
la console quel fichier il attend.

### Étape 3 : vérifier

1. Compile, puis lance le jeu.
2. Choisis *Nouvelle partie*. Sur l'écran du nom, passe à ta créature avec la flèche droite.
3. En partie, le **mode démo** (F1) montre vite toutes les animations :
   - Maj+F (plusieurs fois) : elle a faim ;
   - C : tout à 10 ;
   - E : elle évolue.

Si ta créature est beaucoup plus grande ou plus petite que la patate, il faudra peut-être régler deux fonctions de
[`src/view/CreatureView.cpp`](../src/view/CreatureView.cpp) :
- `headTop()` : où placer la bulle d'état ;
- `contains()` : la zone où le clic la touche.

> Les images de la patate sont dessinées par le script [`tools/make_assets.py`](../tools/make_assets.py)
> (Python + Pillow). On peut s'en inspirer, ou dessiner à la main dans n'importe quel logiciel de pixel art.

---

## 3. Ajouter un article à la boutique

1. **Le prix** dans [`src/Config.hpp`](../src/Config.hpp), section « Boutique » :
   `constexpr int ForestPrice = 90;`.
2. **L'article** dans le constructeur de `Shop` ([`src/model/Shop.cpp`](../src/model/Shop.cpp)) :
   ```cpp
   decorItem("forest", "Forêt", cfg::ForestPrice),              // un décor
   boost("snack", "Goûter", cfg::SnackPrice, NeedKind::Hunger),  // ou un boost : +60 sur une jauge
   ```
3. **Pour un décor, son image** : `assets/backgrounds/<id>.png` (ici `forest.png`), en **192 × 120** pixels.
   Elle sert de fond au jeu et de vignette dans la boutique. Un boost prend l'icône de la jauge qu'il remplit.

L'ordre des lignes est l'ordre d'affichage. Les décors achetés sont sauvegardés par leur `id`.
Une sauvegarde qui contient un décor disparu le perd sans planter.

---

## 4. Ajouter un mini-jeu

Un mini-jeu, c'est deux classes et une ligne :
- **la règle**, dans `src/model/` : elle hérite de `MiniGame` et se teste sans fenêtre ;
- **l'écran**, dans `src/screens/` : il hérite de `MiniGameScreen` ;
- **la ligne** dans la liste `miniGames()`.

L'écran de base `MiniGameScreen` s'occupe déjà :
- du cadre ;
- de l'abandon avec Échap ;
- de l'écran VICTOIRE / ÉGALITÉ / DÉFAITE ;
- des gains (bonheur, faim, propreté, pièces).

Exemple complet : un « Pile ou face » en un coup.

**`src/model/CoinFlip.hpp`** : la règle.

```cpp
// CoinFlip : pile ou face en un coup contre la créature (règle seule, sans affichage).
#pragma once

#include <random>

#include "Config.hpp"
#include "model/MiniGame.hpp"

class CoinFlip : public MiniGame {
public:
    explicit CoinFlip(unsigned seed) : rng(seed) {}   // même graine = même partie (pour les tests)

    void guess(bool heads) {
        if (done) return;
        won = (rng() % 2 == 0) == heads;
        done = true;
    }

    void update(float) override {}
    bool isOver() const override { return done; }
    MiniGameResult result() const override { return won ? MiniGameResult::Win : MiniGameResult::Lose; }
    float coinFactor() const override { return cfg::CoinFlipCoinFactor; }   // à ajouter dans Config.hpp

private:
    std::mt19937 rng;
    bool done = false;
    bool won = false;
};
```

**`src/screens/CoinFlipScreen.hpp`** : l'écran, qui traduit les touches en appels à la règle.

```cpp
// CoinFlipScreen : le pile ou face à l'écran (P : pile, F : face).
#pragma once

#include <random>

#include "model/CoinFlip.hpp"
#include "screens/Context.hpp"
#include "screens/MiniGameScreen.hpp"
#include "view/Draw.hpp"

class CoinFlipScreen : public MiniGameScreen {
public:
    explicit CoinFlipScreen(Context& ctx) : MiniGameScreen(ctx, "PILE OU FACE"), game(std::random_device{}()) {}

protected:
    MiniGame& miniGame() override { return game; }
    void handleGameEvent(const sf::Event& event) override {
        if (event.type != sf::Event::KeyPressed) return;
        if (event.key.code == sf::Keyboard::P) game.guess(true);
        if (event.key.code == sf::Keyboard::F) game.guess(false);
    }
    void drawGame(sf::RenderTarget& target) override {
        draw::text(target, ctx.assets, FontId::Text, "P : pile    F : face", 40, draw::col::Ink, 480.f, 260.f,
                   draw::Align::Center);
    }
    std::string statLine() const override { return "Un seul coup !"; }

private:
    CoinFlip game;
};
```

**La ligne**, dans [`src/screens/MiniGames.cpp`](../src/screens/MiniGames.cpp) (ajoute aussi l'`#include`) :

```cpp
{"Pile ou face", 'P', open<CoinFlipScreen>},
```

Il reste à :
- ajouter `CoinFlipCoinFactor` dans `Config.hpp` ;
- écrire un test dans `tests/test_minigames.cpp` (avec une graine fixe, le résultat est toujours le même) ;
- dire un mot du jeu dans l'écran des règles ([`src/screens/RulesScreen.cpp`](../src/screens/RulesScreen.cpp))
  et dans `REGLES_DU_JEU.md`.

Le menu « À quoi jouer ? » affiche le nouveau jeu avec son raccourci.

---

## 5. Ajouter un écran

Un écran hérite de `Screen` ([`src/screens/Screen.hpp`](../src/screens/Screen.hpp)) et écrit trois méthodes :

| Méthode | Rôle |
|---|---|
| `handleEvent(event)` | le clavier et la souris ; seul l'écran du dessus les reçoit |
| `update(realDt)` | les animations ; appelée à chaque image |
| `draw(target)` | le dessin, dans une image logique de 960 × 600 |

Deux méthodes facultatives :
- `isOverlay()` : `true` pour se dessiner par-dessus l'écran du dessous, comme une fenêtre ;
- `letsTimeRun()` : `true` si le temps de jeu continue quand cet écran est ouvert. Par défaut, il est arrêté.

Dans un écran, `ctx` donne tout ce dont on a besoin ([`src/screens/Context.hpp`](../src/screens/Context.hpp)) :

| Écrire... | pour... |
|---|---|
| `ctx.session` | lire la partie ou agir dessus (`feed()`, `buy(...)`, `getCreature()`...) |
| `ctx.assets` | les polices et les images |
| `ctx.screens.push(...)`, `ctx.screens.pop()` | ouvrir ou fermer un écran |
| `ctx.save()`, `ctx.notify("message")` | sauvegarder ; laisser un message à l'écran de partie |

Pour l'ouvrir : `ctx.screens.push(std::make_unique<MonEcran>(ctx));` depuis un autre écran, par exemple
depuis une option d'un menu dans [`src/screens/MenuFactories.cpp`](../src/screens/MenuFactories.cpp).
Pour un simple menu à options, pas besoin de nouvelle classe : écris une fabrique de `MenuScreen` dans ce fichier.

---

## 6. Ajouter une action du joueur

Une action comme « Dormir », avec son bouton, touche plusieurs couches. C'est voulu : la règle reste testable
sans fenêtre.

1. **La règle.**
   - Ajoute ses valeurs dans `Config.hpp`.
   - Ajoute une méthode à `ActionController` ([`src/model/ActionController.hpp`](../src/model/ActionController.hpp)),
     par exemple `sleep(Creature&)`.
   - Expose-la dans `GameSession` : `void sleep();`. C'est la seule porte d'entrée des écrans vers les règles.
2. **Un test**, dans `tests/test_session.cpp`.
3. **Le bouton.**
   - Ajoute une valeur à `UIButton` ([`src/view/UI.hpp`](../src/view/UI.hpp)).
   - Ajoute le bouton dans le constructeur de `UI` ([`src/view/UI.cpp`](../src/view/UI.cpp)), **dans le même
     ordre**. Il faut sans doute réduire la largeur des boutons pour qu'ils tiennent à 6.
4. **L'écran de partie.**
   - Ajoute le `case` dans `PlayScreen::doAction` ([`src/screens/PlayScreen.cpp`](../src/screens/PlayScreen.cpp)).
     Il appelle `ctx.session.sleep()`, puis montre une réaction (`view.react("sleep")`, un message...).
   - Ajoute la touche dans `PlayScreen::onKey`.
5. **Optionnel** : une animation `sleep_<n>.png` dans les dossiers des créatures. Sans elle, c'est `idle`.

---

## Vérifier son travail

```bash
cmake --build build                                   # aucun avertissement
ctest --test-dir build -C Debug --output-on-failure   # tous les tests passent
```

Pour vérifier un écran sans cliquer à la main, un **scénario** joue à ta place et prend des captures
(voir le README et `tests/scenarios/`) :

```bash
CESICHI_SAVE_DIR=/tmp/essai CESICHI_SCENARIO=tests/scenarios/tour_complet.txt ./build/cesichi
```
