# Soutenance : 25 minutes pour tout dire

L'énoncé le répète : le temps est très court. Il faut **expliquer et justifier l'architecture** et **faire la démo**, puis il y a des questions. Voici un plan chronométré, le script exact de la démo et les questions probables.

---

## 1. Avant d'entrer dans la salle (5 minutes de préparation)

- [ ] Le projet est **déjà compilé** : `cmake --build build` a réussi, le jeu se lance avec `Ctrl+F5`.
- [ ] VS Code est ouvert sur le dossier, avec ces onglets prêts : `Game.cpp`, `EvolutionManager.cpp`, `StateResolver.cpp`, `DemoMode.cpp`, `MiniGame.hpp`, `Config.hpp`.
- [ ] Le PDF des diagrammes (`docs/Diagrammes_Cesichi.pdf`) est ouvert à côté.
- [ ] Le jeu est lancé **une première fois** pour vérifier que la fenêtre s'ouvre (et qu'il n'y a pas de message d'erreur).
- [ ] **Ta vraie sauvegarde est à l'abri** : lance la démo avec une sauvegarde vide en définissant `CESICHI_SAVE_DIR` sur un dossier de test (ex. `export CESICHI_SAVE_DIR=/tmp/demo`), ou supprime la sauvegarde dans le menu avant de commencer.
- [ ] Tu sais passer en plein écran (`F11`) et en revenir : certains vidéoprojecteurs changent la résolution.
- [ ] Onglets de code en plus : `MenuScreens.cpp`, `Shop.cpp`, `Catalog.cpp`, `SaveManager.cpp`.
- [ ] Les diagrammes d'extension (`docs/extension_classes.png`, `docs/extension_navigation.png`) sont ouverts.
- [ ] Les tests passent : `ctest --test-dir build --output-on-failure`.
- [ ] Tu sais où est chaque touche du mode démo (voir §3). Imprime-les ou garde `REGLES_DU_JEU.md` ouvert.

---

## 2. Déroulé conseillé

| Minutes | Quoi | Support |
|---|---|---|
| 0 – 1 | Présente le jeu en 2 phrases : un monstre à nourrir, laver, amuser ; 3 stades ; la forme finale dépend des soins. Lance le jeu. | la fenêtre |
| 1 – 8 | **Architecture** : suis les diagrammes dans l'ordre (voir §2.1). | PDF + code |
| 8 – 10 | **Règles** : besoins, seuils 80 / 20, états cumulés, score = moyenne, seuils 65 / 35. | `REGLES_DU_JEU.md` ou l'arbre d'évolution |
| 10 – 12 | **L'extension en 2 minutes** : menu, pièces et boutique, 4 mini-jeux, monstre agressif, sauvegarde, plein écran (voir §2.2). | `extension_classes.png` |
| 12 – 21 | **Démo** : menu, partie, boutique et essayage, agressivité, mini-jeux, évolutions, sauvegarde (voir §3). | le jeu |
| 21 – 23 | **Choix et bonus** : nom, mort / game over, mode démo, tests. | le code |
| 23 – 25 | Marge, puis questions. | |

### 2.1 L'architecture en 7 minutes

1. **Diagramme 01 (≈ 1 min).** « `Game` possède tout et fait tourner la boucle `handleEvents → update → render`. Cinq modules : temps et évolution, actions et mini-jeu, mode démo, affichage, modèle. »
   *Montre `Game::run` et `Game::update`.* Insiste sur les **deux temps** : `realDt` pour l'interface, `gameDt = realDt × vitesse` pour les besoins et l'évolution.
2. **Diagrammes 02 et 03 (≈ 2 min).** « `Creature` possède 3 `Need`. `StateResolver` lit les jauges et produit une liste d'états. Les états **se cumulent**. »
   *Montre `StateResolver::resolve` : une boucle sur les 3 jauges, puis le comptage pour Malade (exactement 2) et Moribonde (3).*
3. **Diagrammes 04 et 05 (≈ 2 min).** « `GameClock` donne le temps de jeu. `EvolutionManager` regarde s'il a atteint une échéance (120 s, 300 s). À ce moment-là, il calcule le score (moyenne des 3 jauges) et choisit la forme. »
   *Montre `EvolutionManager::update`, `determineForm` et `evolve`.*
4. **Diagramme 06 (≈ 1 min).** « `MiniGame` est abstraite. `RockPaperScissors` en hérite. `Game` ne connaît que `MiniGame` : on peut ajouter un 2ᵉ mini-jeu sans toucher à `Game`. C'est le polymorphisme. »
5. **Diagrammes 07 et 08 (≈ 1 min).** « Le mode démo agit sur l'horloge, la créature et le gestionnaire d'évolution qu'on lui passe : il ne change pas le code du jeu normal. L'affichage lit le modèle, il ne le modifie pas. »

Phrase de conclusion : « Les écarts avec les diagrammes sont listés et justifiés dans `DIAGRAMMES_VS_CODE.md`. »

### 2.2 L'extension en 2 minutes

Montre **`docs/extension_classes.png`** et dis, dans cet ordre :

1. « **Rien n'a été retiré** des 8 diagrammes ; l'extension ajoute des classes. `Game` en possède de nouvelles : `Wallet`, `Inventory`, `ActiveBoosts` (pièces et boutique), `SaveManager` et `Settings` (sauvegarde), `MenuScreens` et `ShopScreen` (affichage). »
2. « **Les mini-jeux prouvent le diagramme 06** : j'ai ajouté `CatchGame`, `MemoryGame` et `EchoGame` en héritant de `MiniGame`, sans changer la boucle de `Game`. C'est le polymorphisme. »
3. « **Les pièces et les achats appartiennent au joueur, pas au monstre** : ils survivent à sa mort. D'où `Wallet` et `Inventory` séparés de `Creature`. »
4. « **Les menus ne modifient rien** : `MenuScreens::handleEvent` renvoie un `MenuChoice`, et `Game::handleMenuChoice` décide. C'est le même principe que `UI` et `UIAction`. »
5. « **Dans les menus et la boutique, le temps de jeu est suspendu** : `Game::update` ne calcule pas `gameDt`. »

Puis ouvre **`extension_navigation.png`** si on te demande comment on passe d'un écran à l'autre.

---

## 3. Script de la démo (≈ 9 à 10 minutes)

Touches dans la fenêtre du jeu. `F1` ouvre / ferme le mode démo ; le panneau de gauche rappelle les touches.

### A. Montrer le jeu normal (≈ 1 min 30)
1. Lance le jeu : le **menu** s'ouvre. Montre en 10 secondes : *Règles* (4 pages, `←` `→`), *Paramètres* (plein écran, synchro, sauvegarde auto), puis *Nouvelle partie*.
2. Saisis un nom, `Entrée`. Dis : « Je commence avec 30 pièces. »
3. `N` : la créature mange, la faim monte. `L` : bulles, la propreté monte.
4. `F11` : **plein écran** (la souris reste juste). `F11` pour revenir.

### A bis. Boutique, pièces et mini-jeux (≈ 3 min)
| Touche / geste | Ce qui se passe |
|---|---|
| `F1`, `G` `G` `G`, `F1` | Mode démo : +300 pièces pour pouvoir tout essayer, puis on quitte la démo. |
| `S` | La **boutique** s'ouvre (le temps est suspendu). Onglet *Accessoires* : navigue avec `↓` : le monstre **essaie** chaque objet sans l'acheter. |
| `Entrée` sur la couronne | Achat : les pièces baissent, le monstre la porte. `Entrée` encore = l'enlever (gratuit). |
| `→` *Boosts* | Festin royal, Bain moussant, Grande fête, Potion de lenteur, Trèfle. Dis : « Un boost de jauge est refusé si la jauge est déjà presque pleine. » |
| `→` *Décors* | Nuit étoilée : `Entrée` : le fond change tout de suite. `Échap` pour sortir. |
| `J` | Le **choix du mini-jeu** : chaque ligne montre le gain d'une victoire. |
| `A` (attrape-pommes) puis `Échap` | Montre le jeu 5 s puis abandonne : « Ni gain, ni perte. » |
| `J`, `C` | Le chifoumi : joue les 3 manches (`P`, `F`, `C`). Le message dit les pièces gagnées. |
| *(si le temps le permet)* `J`, `M` / `E` | Memory et Écho. |

Dis : « Chaque jeu est une classe qui hérite de `MiniGame`. `ActionController::reward` calcule les pièces : base 10 / 5 / 2 selon le résultat, multipliée par un facteur propre au jeu. »

### A ter. Le monstre agressif (≈ 1 min)
| Touche / geste | Ce qui se passe |
|---|---|
| `F1`, `Maj`+`F` plusieurs fois (jusqu'à 20 ou moins), `F1` | La **faim** tombe à 0 : état Affamée. |
| *(regarder)* | Halo rouge, vapeur, yeux rouges, **bonds menaçants** avec « GRRR ! ». Message : « Il a faim... et il devient agressif ! » |
| clic sur le monstre | Il **mord** : « Il a faim et il mord ! (Bonheur −4) ». |
| `N` | Une fois nourri, il se calme et un clic redevient un câlin. |

Dis : « `Creature::provoke()` décide de la morsure ; l'interface se contente de la montrer. Le monstre n'est agressif que s'il est Affamé et ni Malade ni Moribond : trop faible pour s'énerver. »

### A quater. Sauvegarde (≈ 30 s)
`Échap` → *Sauvegarder la partie*, puis *Retour au menu* → *Sauvegarde* : le résumé (nom, stade, âge, pièces, achats). *Continuer* reprend. Dis : « Les pièces et les achats sont dans la sauvegarde même si le monstre meurt. »

### B. Évolution FAVORABLE (≈ 1 min 30)
| Touche | Ce qui se passe |
|---|---|
| `F1` | Le mode démo s'active. |
| `R` | Scénario réinitialisé : Bébé, temps à 0. |
| `I` | Les 3 jauges passent à 100 (« Idéal »). État : **En pleine forme**. |
| `↑` `↑` | +120 s : l'échéance 1 est atteinte, flash, **Ado favorable** (cornes dorées). |
| `↑` `↑` `↑` | +180 s : échéance 2, **Adulte favorable**. |

Dis : « Le score est de 100, donc ≥ 65 : forme favorable. C'est `determineForm` qui décide, d'après les jauges **à cet instant**. »

### C. Évolution DÉFAVORABLE (≈ 1 min 30)
| Touche | Ce qui se passe |
|---|---|
| `R` | Nouveau Bébé. |
| `C` | Les 3 jauges à 10 (« Critique »). État : **Moribonde**. (En démo elle ne meurt pas.) |
| `↑` `↑` | **Ado défavorable** (cornes violettes, crocs). Score 10 < 35. |
| `↑` `↑` `↑` | **Adulte défavorable**. |

### D. Montrer l'accélération du temps pour de vrai (≈ 1 min, ou à sauter si le temps manque)
| Touche | Ce qui se passe |
|---|---|
| `R`, puis `T` | Vitesse ×5 (affichée dans le panneau). `T` encore : ×20, etc. |
| *(ne rien faire)* | Les jauges baissent vite : on voit les états apparaître (Affamée, Sale, Triste, puis Malade, Moribonde). |
| *(vers 120 s de jeu)* | Évolution **toute seule**, défavorable parce que la créature est négligée (score ≈ 31). |
| *(vers 300 s de jeu)* | 2ᵉ évolution toute seule : Adulte défavorable. |

Variante : pendant que ça tourne, appuie sur `N`, `L`, `J` pour montrer qu'en s'en occupant, la forme est meilleure.

### E. Évolution NEUTRE et réglages fins (≈ 1 min)
- `R`, `M` (tout à 50), `↑` `↑` : **Ado neutre**.
- `F`, `P`, `B` (avec `Maj` pour baisser) : montre un état qui apparaît / disparaît en franchissant 80 ou 20.
- `E` : force l'évolution tout de suite (utile pour rattraper une démo).

### F. Sortir (≈ 5 s)
`F1` : le mode démo se ferme et la vitesse revient à ×1.

> **Si quelque chose se passe mal** : `R` remet la démo à zéro en une touche. Ne cherche pas à réparer en direct. Si la démo a abîmé ta partie : menu → *Nouvelle partie* (efface tout après confirmation).
> **Ordre conseillé si tu manques de temps** : A, A bis (boutique + chifoumi), A ter (agressif), B, puis C. D et E sont facultatifs.

---

## 4. Questions probables et réponses

**Pourquoi `Game` possède tout ?**
Pour qu'il y ait un seul endroit où on voit le flux : `Game::update` appelle l'horloge, la créature, l'évolution, le mini-jeu. Les autres classes ne se connaissent pas entre elles : on leur passe l'objet en paramètre. Chacune se teste seule.

**Quelle est la différence entre temps réel et temps de jeu ?**
`realDt` est mesuré par la fenêtre. `GameClock::update(realDt)` le multiplie par `timeScale` et renvoie `gameDt`. Les animations et l'interface utilisent `realDt` (elles ne s'emballent pas à ×100). Les besoins et l'évolution utilisent `gameDt`.

**Comment fonctionne un état « cumulé » ?**
`StateResolver::resolve` parcourt chaque jauge : ≥ 80 donne un état positif, ≤ 20 un état négatif, entre les deux rien. Il compte ensuite les jauges ≥ 80 (3 → En pleine forme) et ≤ 20 (exactement 2 → Malade, 3 → Moribonde). Tous les états trouvés vont dans la même liste.

**Que se passe-t-il quand 3 jauges sont ≤ 20 : Malade ou Moribonde ?**
Moribonde seulement. Malade veut dire *exactement* 2 jauges (diagramme 03).

**Comment l'évolution est-elle déclenchée ?**
`EvolutionManager::update(creature, gameTime)` compare le temps de jeu à `deadlines[nextDeadline]`. Si atteint, `evolve` calcule la forme avec `determineForm`, appelle `creature.evolveTo(stadeSuivant, forme)` et passe à l'échéance suivante. Une seule évolution par image.

**Pourquoi la moyenne des jauges, et pourquoi 65 / 35 ?**
La moyenne est simple à expliquer et à tester. Les seuils sont des constantes (`Config.hpp`) : avec les vitesses de baisse choisies, une créature totalement négligée est à environ 31 à 2 minutes (défavorable), une créature soignée reste au-dessus de 65.

**Que se passe-t-il si on recule le temps en mode démo ?**
L'évolution est irréversible : l'indice `nextDeadline` ne recule pas. On peut revenir en arrière dans le temps, mais pas redevenir Bébé, sauf avec `R` (qui appelle aussi `EvolutionManager::reset`).

**Comment le mode démo évite-t-il de casser le jeu normal ?**
Il n'agit que par les objets qu'on lui passe (`GameClock`, `Creature`, `EvolutionManager`). Il est inactif tant qu'on n'appuie pas sur `F1`. En le quittant, la vitesse revient à ×1.

**Où est le polymorphisme ?**
`MiniGame` est une classe abstraite (méthodes virtuelles pures). `Game` garde un `std::unique_ptr<MiniGame>` et appelle `handleEvent`, `update`, `draw`, `isFinished` sans savoir si c'est un chifoumi, un attrape-pommes, un memory ou un écho. C'est ce qu'on a vérifié en ajoutant 3 jeux : seule `ActionController::startPlay(kind)` a appris à les fabriquer.

**Comment ajouter un 5ᵉ mini-jeu ?**
Une classe qui hérite de `MiniGame` (6 méthodes dont `getKind()`), une valeur dans `MiniGameKind` (+ icône et description), un `case` dans `startPlay`, un facteur de gain dans `Config.hpp`. `Game` ne change pas.

**Comment marche la boutique ?**
`Catalog` est une liste d'objets (nom, prix, catégorie). `Shop::buy(id, wallet, inventory, creature, boosts)` vérifie (objet connu ? déjà possédé ? boost utile ? assez de pièces ?) **avant** de débiter, puis range l'objet dans `Inventory` ou applique l'effet. Si le résultat n'est pas `Ok`, rien n'a changé. Les prix sont dans `Catalog.cpp`, pas dans l'interface.

**Pourquoi les pièces ne sont-elles pas dans `Creature` ?**
Elles appartiennent au joueur : quand le monstre meurt, on garde les pièces, les accessoires et les décors. `Game` les possède à côté de la créature (`Wallet`, `Inventory`, `ActiveBoosts`).

**Comment l'accessoire suit-il le monstre ?**
Chaque image de la créature a une **ancre** (tête, visage, cou) dans `assets/creature/anchors.txt` ; chaque accessoire a un **pivot** (`assets/accessories/pivots.txt`). `Accessories` pose le pivot sur l'ancre de l'image **en cours**, donc l'objet suit toutes les animations et change avec le stade.

**Comment fonctionne le plein écran ?**
Tout le jeu est dessiné dans une vue logique de 960 × 600. En plein écran, on recrée la fenêtre au mode du bureau et la vue est agrandie avec des barres noires si les proportions diffèrent. `Game::remapMouse` convertit les clics avec `mapPixelToCoords`, donc menus et mini-jeux n'ont rien à savoir. Si le plein écran échoue, on retombe en fenêtre.

**Comment est faite la sauvegarde ?**
Un fichier texte `clé=valeur` (`partie.sav`) avec un numéro de version : profil (pièces, achats, décor) et, s'il y en a un, la créature (jauges, âge, stade, forme, prochaine échéance, boosts). `SaveManager` écrit, lit et efface ; `Game::makeSaveData` / `applySaveData` font le lien avec les objets. Une clé absente prend sa valeur par défaut ; un fichier illisible est ignoré (le jeu démarre normalement). Les réglages ont leur propre fichier (`reglages.cfg`).

**Quand le jeu sauvegarde-t-il ?**
Toutes les 20 s (`AutosaveInterval`) et aux moments importants : évolution, achat, fin d'un mini-jeu, retour au menu, mort, fermeture. Désactivable dans les paramètres ; dans ce cas, quitter demande une confirmation.

**Comment le monstre devient-il agressif ?**
`aggressive = !dead && Affamée && !Malade && !Moribonde` (calculé à partir de la liste d'états, donc il suit les mêmes seuils 80 / 20). L'affichage ajoute halo rouge, vapeur, bonds périodiques et la bulle « GRRR ! ». Un clic sur le monstre appelle `Creature::provoke()` : s'il est Affamé, il mord (bonheur −4), avec une seconde de pause entre deux clics.

**Les menus arrêtent-ils le temps ?**
Oui : tant qu'une page de menu ou la boutique est ouverte, `Game::update` ne calcule pas `gameDt`. Les jauges et le chronomètre d'évolution sont figés ; l'animation de l'interface continue (`realDt`).

**Pourquoi `unique_ptr` et pas `MiniGame*` comme dans le diagramme ?**
Même rôle (0 ou 1 partie en cours) mais la mémoire est libérée automatiquement : pas de `delete`, pas de fuite.

**Comment l'animation est-elle choisie quand plusieurs états coexistent ?**
`CreatureView::dominantState` suit une priorité : Moribonde, Malade, puis le besoin le plus bas parmi Affamée / Sale / Triste, puis En pleine forme, Heureuse, Repus, Propre. Une réaction (manger, laver, jouer) passe avant, pendant 1,3 s.

**Comment as-tu testé ?**
`tests/test_logic.cpp` (lancé par `ctest`, plus de 2 200 contrôles) vérifie la logique sans fenêtre : bornes des jauges, états, horloge, actions, évolution négligée contre soignée avec les vraies valeurs de `Config.hpp`, mode démo, les 4 mini-jeux, les gains de pièces, les achats (refus sans débit), les boosts, l'agressivité, la sauvegarde (écriture, relecture, fichier abîmé) et même les menus (clavier et souris simulés). J'ai aussi lancé le jeu pour de vrai, avec fenêtre, pour vérifier l'affichage.

**Où règle-t-on la difficulté ?**
Dans `Config.hpp` : vitesses de baisse, gains des actions, échéances, seuils.

**Qu'est-ce qui n'est pas fait ?**
Les **sons** (aucun son dans le jeu), le **sommeil** (pas de jauge d'énergie) et les sauvegardes multiples (un seul emplacement). Tout le reste des idées est fait : menu, sauvegarde, plein écran, pièces et boutique (accessoires, boosts, décors), 4 mini-jeux, monstre agressif quand il a faim, plus le choix du nom et la mort avec game over.

**Peux-tu ajouter une feature en direct ? (par exemple : un 4ᵉ besoin, un changement de seuil)**
Seuils et vitesses : modifier `Config.hpp`, recompiler (quelques secondes). Un nouvel objet en boutique : une ligne dans `Catalog.cpp` (+ une image). Un nouveau besoin : ajouter un `Need` dans `Creature` (+ son `NeedKind`), un état dans `StateResolver`, une barre dans `UI`. Dis-le calmement, montre où tu irais.
