# Cesichi : règles du jeu

> Document court demandé dans les livrables : règles du jeu, besoins de la créature, mini-jeux et conditions d'évolution.
> Il décrit aussi les extensions : menu, sauvegarde, plein écran, pièces et boutique, mini-jeux supplémentaires, monstre agressif quand il a faim.
> Toutes les valeurs chiffrées ci-dessous sont celles de `src/Config.hpp` (on peut les modifier à cet endroit).

## 1. But du jeu

Tu adoptes un petit monstre et tu t'en occupes pour qu'il grandisse bien. Il passe par trois stades : **Bébé**, puis **Ado**, puis **Adulte**.
Selon la façon dont tu t'es occupé de lui **au moment précis de chaque évolution**, il prend une forme **favorable**, **neutre** ou **défavorable**.

Au lancement, un **menu** te propose de continuer ta partie, d'en commencer une nouvelle, de gérer la sauvegarde, de lire les règles ou de régler les paramètres (voir §12). Pour une nouvelle partie, tu peux donner un nom à ton monstre (Entrée pour valider, vide = « Cesichi »).
Tu gagnes des **pièces** en jouant et à chaque évolution, et tu les dépenses dans la **boutique** (accessoires, boosts, décors).

## 2. Les besoins

Trois jauges de 0 à 100 (100 = tout va bien). Elles baissent toutes seules avec le temps de jeu et partent à **85**.

| Besoin | Baisse | Comment la remonter |
|---|---|---|
| **Faim** (100 = rassasié) | environ 33 points par minute | **Nourrir** : +30 |
| **Propreté** | environ 21 points par minute | **Nettoyer** : +35 |
| **Bonheur** | environ 27 points par minute | **Jouer** : +35 (victoire), +22 (égalité) ou +12 (défaite) ; **Nourrir** donne aussi +4 |

Jouer fatigue un peu : −6 de faim et −8 de propreté.
Les jauges ne dépassent jamais 100 ni ne descendent sous 0. Une jauge devient **rouge et clignote** quand elle est presque vide.

## 3. Les actions

| Action | Bouton | Touche | Effet |
|---|---|---|---|
| Nourrir | orange | `N` | Faim +30, bonheur +4. Le monstre mange une pomme. |
| Nettoyer | bleu | `L` (laver) | Propreté +35. Des bulles apparaissent. |
| Jouer | violet | `J` | Ouvre le **choix du mini-jeu** (4 jeux, voir §4). Le résultat modifie le bonheur et rapporte des pièces. |
| Boutique | jaune | `S` | Ouvre la boutique (voir §10). Le temps de jeu est suspendu. |
| Menu | gris | `Échap` | Ouvre la pause : reprendre, sauvegarder, règles, paramètres, retour au menu, quitter. |
| *(clic sur le monstre)* | | | Un câlin. S'il a faim, il **mord** (voir §11). Une seconde de pause entre deux clics. |

## 4. Les mini-jeux

Le bouton **Jouer** ouvre un écran de choix : clique sur un jeu, ou tape la lettre entre crochets. `Échap` abandonne une partie en cours : ni gain, ni perte. Pendant un mini-jeu, le temps continue de s'écouler.

| Jeu | Lettre | Principe | Victoire | Égalité | Défaite |
|---|---|---|---|---|---|
| **Chifoumi** | `C` | Pierre, feuille, ciseaux contre le monstre, 3 manches | plus de manches gagnées | autant | moins |
| **Attrape-pommes** | `A` | 25 s pour rattraper les pommes dans le panier | score ≥ 18 | ≥ 10 | moins de 10 |
| **Memory** | `M` | Retrouver les 6 paires de cartes (grille 4 × 3) | ≤ 10 coups | ≤ 14 coups | plus de 14 |
| **Écho** | `E` | Répéter une suite de couleurs qui s'allonge d'une à chaque manche (8 manches au plus) | ≥ 7 manches réussies | ≥ 4 | moins de 4 |

**Chifoumi** : pierre bat ciseaux, ciseaux bat feuille, feuille bat pierre. Choix à la souris, ou au clavier : `P` pierre, `F` feuille, `C` ciseaux. Après chaque manche, les deux choix sont révélés.

**Attrape-pommes** : déplace le panier avec `←` / `→` ou la souris. Pomme rouge **+1**, pomme dorée **+3**, pomme pourrie **−2**.

**Memory** : clique sur deux cartes (ou flèches + `Entrée`). Deux cartes identiques restent visibles ; sinon elles se retournent.

**Écho** : regarde la suite de pavés qui s'allument (haut, droite, bas, gauche), puis répète-la en cliquant sur les pavés ou avec les flèches. Une erreur termine la partie : le nombre de manches réussies donne le résultat.

À la fin, le résultat agit sur le bonheur (voir §2) et rapporte des **pièces** (voir §9).

## 5. Les états de la créature

Ils se calculent à partir des jauges et **se cumulent** (une créature peut être « Repus » et « Sale » en même temps). Entre 20 et 80, une jauge ne donne aucun état.
La créature change d'animation, une bulle d'icône apparaît au-dessus d'elle et la liste complète s'affiche dans le panneau « États ».

| État | Condition |
|---|---|
| Repus | faim ≥ 80 |
| Propre | propreté ≥ 80 |
| Heureuse | bonheur ≥ 80 |
| **En pleine forme** | les 3 jauges ≥ 80 |
| Affamée | faim ≤ 20 |
| Sale | propreté ≤ 20 |
| Triste | bonheur ≤ 20 |
| **Malade** | exactement 2 jauges ≤ 20 |
| **Moribonde** | les 3 jauges ≤ 20 |

## 6. Le temps et l'évolution

Le temps de jeu est compté depuis la naissance. Il y a **deux échéances** :

| Échéance | Temps de jeu | Passage |
|---|---|---|
| 1 | 2 min (120 s) | Bébé → Ado |
| 2 | 5 min (300 s) | Ado → Adulte |

À chaque échéance, le jeu **regarde les jauges à cet instant précis** et calcule le **score = moyenne des 3 jauges** :

| Score | Forme obtenue | Aspect |
|---|---|---|
| **≥ 65** | **Favorable** (besoins élevés) | vert vif, cornes dorées, grand sourire, joues roses |
| **entre 35 et 65** | **Neutre** (besoins moyens) | vert classique, cornes ivoire, visage calme |
| **< 35** | **Défavorable** (besoins faibles) | vert-bleu sombre, cornes violettes, piques magenta, yeux jaunes, sourcils en colère, crocs |

La forme de l'Adulte ne dépend que du score à la 2ᵉ échéance (un Ado favorable peut devenir un Adulte défavorable si on le néglige ensuite).
Après la 2ᵉ échéance, la créature est sous sa **forme finale**.

Exemples avec les vitesses du jeu : une créature **totalement négligée** a un score d'environ 31 à 2 minutes (forme défavorable). Une créature nourrie, lavée et distraite régulièrement reste au-dessus de 65 (forme favorable).

![Arbre d'évolution](docs/arbre_evolution.png)

## 7. Bonus : mort et nouvelle partie

Si les **3 jauges tombent à 0**, la créature meurt : écran « Game over », puis `Entrée` pour adopter un nouveau monstre (tu **gardes** tes pièces, tes accessoires et tes décors) ou `Échap` pour retourner au menu.
(Une négligence totale mène à cette fin au bout d'environ 4 minutes.)

## 8. Mode démo (pour tester et présenter)

`F1` (ou `Tab`) active / désactive le mode démo. Un panneau à gauche rappelle les touches. En mode démo, la créature ne peut pas mourir.
En quittant la démo, la vitesse du temps revient à ×1 : le jeu normal n'est pas affecté.

| Touche | Effet |
|---|---|
| `T` | **Accélérer le temps** : ×1 → ×5 → ×20 → ×100 → ×1 |
| `←` / `→` | Temps de jeu −10 s / +10 s (l'âge suit) |
| `↓` / `↑` | Temps de jeu −60 s / +60 s |
| `F`, `P`, `B` | **Faim**, **Propreté**, **Bonheur** : +10 (avec `Maj` : −10) |
| `I`, `M`, `C` | Tout à 100 (**I**déal), tout à 50 (**M**oyen), tout à 10 (**C**ritique) |
| `E` | **Forcer l'évolution** maintenant (la forme dépend des jauges à cet instant) |
| `R` | **Réinitialiser** le scénario : nouvelle créature, temps à 0, vitesse ×1 |
| `G` | **+100 pièces** (avec `Maj` : −100), pour tester la boutique sans jouer |

## 9. Les pièces

| Source | Pièces |
|---|---|
| Au départ d'une nouvelle partie | 30 |
| Mini-jeu : victoire / égalité / défaite | 10 / 5 / 2, multipliées par le facteur du jeu |
| Évolution : forme favorable / neutre / défavorable | 40 / 25 / 10 |

Facteur par jeu : chifoumi ×1, attrape-pommes ×1,2, memory ×1,5, écho ×1,5. Une victoire rapporte donc 10, 12, 15 ou 15 pièces. Le **trèfle porte-bonheur** (boutique) double les pièces des mini-jeux pendant 3 minutes de temps de jeu. Le compteur est affiché sous le panneau du nom.

## 10. La boutique

Bouton **Boutique** ou touche `S`. Trois onglets (flèches `←` / `→` ou clic) ; `↑` / `↓` pour choisir un objet ; `Entrée` ou le grand bouton vert pour valider ; `Échap` ou `S` pour fermer. **Le monstre essaie l'objet choisi** avant l'achat : un accessoire apparaît sur lui, un décor remplace le fond.

**Accessoires** (un par emplacement : tête, visage, cou). Acheté, l'objet est porté tout de suite ; ensuite le même bouton sert à le **porter** ou l'**enlever**. Ils suivent le monstre dans toutes ses animations et à chaque stade.

| Emplacement | Objet | Prix |
|---|---|---|
| Tête | Chapeau de fête | 30 |
| Tête | Casquette | 45 |
| Tête | Chapeau de sorcier | 90 |
| Tête | Couronne | 150 |
| Visage | Lunettes rondes | 40 |
| Visage | Lunettes de soleil | 70 |
| Cou | Nœud papillon | 35 |
| Cou | Écharpe | 55 |

**Boosts** (utilisés tout de suite, rachetables à volonté).

| Boost | Effet | Prix |
|---|---|---|
| Festin royal | Faim +60 | 40 |
| Bain moussant | Propreté +60 | 35 |
| Grande fête | Bonheur +60 | 45 |
| Potion de lenteur | Les jauges baissent 2 fois moins vite pendant 3 min de jeu | 90 |
| Trèfle porte-bonheur | Pièces des mini-jeux ×2 pendant 3 min de jeu | 70 |

Un boost de jauge est refusé (rien n'est débité) si la jauge visée est déjà à 95 ou plus. Les deux boosts temporaires se **cumulent** : en racheter un ajoute 3 minutes ; les pastilles sous le compteur de pièces montrent le temps restant.

**Décors** : la prairie est offerte ; nuit étoilée 80, plage 100, neige 100, pays des bonbons 120, espace 150. Un décor acheté s'applique tout de suite et se change gratuitement à volonté.

Si tu n'as pas assez de pièces, l'achat est refusé et rien n'est débité.

## 11. Faim et agressivité

Quand la **faim tombe à 20 ou moins** (état « Affamée »), le monstre devient **agressif** : il fume, ses yeux deviennent rouges, un halo rouge pulse sous lui, il montre les crocs et fait régulièrement un **bond menaçant** avec une bulle « GRRR ! ». Un message te prévient la première fois.

- Si tu **cliques sur lui** à ce moment-là, il te **mord** : le bonheur baisse de 4. Une seconde de pause entre deux clics.
- Quand il n'a pas faim, un clic sur lui est un simple câlin.
- Il redevient calme dès que la faim remonte au-dessus de 20 (**Nourrir**, ou le Festin royal de la boutique).
- S'il est aussi **malade** (deux jauges à 20 ou moins) ou **moribond**, il est trop faible pour être agressif et reprend son animation de malade.

## 12. Menu, sauvegarde et plein écran

**Menu principal** : Continuer (reprend la partie en cours ou sauvegardée), Nouvelle partie (avec confirmation si une partie existe : elle efface monstre, pièces et achats), Sauvegarde, Règles (4 pages, flèches `←` `→`), Paramètres, Quitter.

**Sauvegarde** : la page « Sauvegarde » montre le monstre sauvegardé (nom, stade, âge, pièces, achats) et permet de **charger**, **sauvegarder maintenant** ou **supprimer**. Pendant la partie, « Sauvegarder la partie » est aussi dans la pause. La sauvegarde automatique (activée par défaut) écrit le fichier toutes les 20 secondes et à chaque moment important : évolution, achat, fin de mini-jeu, retour au menu, mort, fermeture du jeu.

Fichiers (texte lisible) dans le dossier de sauvegarde : `partie.sav` (la partie) et `reglages.cfg` (les paramètres, conservés même si on supprime la partie).

| Système | Dossier |
|---|---|
| Windows | `%APPDATA%\Cesichi` |
| macOS | `~/Library/Application Support/Cesichi` |
| Linux | `~/.local/share/Cesichi` (ou `$XDG_DATA_HOME/Cesichi`) |

La variable d'environnement `CESICHI_SAVE_DIR` remplace ce dossier. Un fichier abîmé est ignoré : le jeu démarre normalement.

**Paramètres** : plein écran (aussi **`F11`** partout dans le jeu), synchronisation verticale, sauvegarde automatique. Chaque changement est enregistré tout de suite. En plein écran, le jeu est agrandi sans déformation (barres noires si l'écran n'a pas les mêmes proportions) et la souris reste précise.

Dans les menus, la boutique et la pause, **le temps de jeu est suspendu**.

## 13. Toutes les commandes

| Touche / souris | Action |
|---|---|
| Clic gauche sur un bouton ou `N` / `L` / `J` | Nourrir / Nettoyer / Jouer |
| `S` | Boutique (la touche ferme aussi la boutique) |
| `Échap` | Menu de pause ; retour dans les menus ; abandonne un mini-jeu |
| Clic sur le monstre | Câlin, ou morsure s'il a faim |
| `F11` | Plein écran / fenêtre |
| `↑` `↓` `Entrée`, ou la souris | Se déplacer et valider dans les menus |
| `←` `→` | Pages des règles, onglets de la boutique |
| `C` / `A` / `M` / `E` (choix du jeu) | Chifoumi / Attrape-pommes / Memory / Écho |
| `P` / `F` / `C` (pendant le chifoumi) | Pierre / Feuille / Ciseaux |
| `Entrée` | Valider le nom, fermer la fin du mini-jeu, adopter un nouveau monstre après un game over |
| `F1` ou `Tab` | Mode démo |
