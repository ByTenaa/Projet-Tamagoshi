# Règles du jeu

Ta patate vient de germer à la ferme. Ton but : qu'elle grandisse heureuse et en bonne santé.
Toutes les valeurs ci-dessous viennent de `src/Config.hpp`.

## 1. Commencer

- **Nouvelle partie** : tu choisis son nom (12 caractères au plus ; vide = « Cesichi »).
  Si une patate est déjà en vie, le jeu demande d'abord « Écraser la partie ? » (la réponse par défaut est *Non*).
  Si tu réponds *Oui*, tes pièces et tes décors repartent de zéro.
- **Continuer** : reprend la partie sauvegardée. Le bouton est grisé s'il n'y a pas de patate en vie.
- Tu commences avec **30 pièces**.

## 2. Ses trois besoins

Trois jauges, de 0 à 100. Une nouvelle patate démarre à **85** partout.
Les jauges baissent toutes seules, à chaque seconde de jeu :

| Jauge | Perte par seconde |
|---|---|
| Faim | 0,55 |
| Propreté | 0,35 |
| Bonheur | 0,45 |

Une jauge est **presque pleine** à 80 ou plus, et **presque vide** à 20 ou moins
(elle clignote alors en rouge).

## 3. Ses états

| État | Quand ? |
|---|---|
| Repue / Propre / Heureuse | la jauge correspondante est presque pleine |
| Affamée / Sale / Triste | la jauge correspondante est presque vide |
| En pleine forme | les 3 jauges sont presque pleines |
| Malade | exactement 2 jauges sont presque vides |
| Moribonde | les 3 jauges sont presque vides |

La bulle au-dessus de sa tête montre l'état le plus important :
- d'abord Moribonde, puis Malade ;
- puis la plus basse des jauges vides (Affamée, Sale ou Triste) ;
- puis les états positifs.

**Agressive.** Une patate affamée (mais pas encore malade ni moribonde) devient agressive :
- elle rougit, fume, montre les crocs et grogne « GRRR ! » ;
- elle fait un bond menaçant toutes les 4,5 secondes ;
- si tu cliques dessus, elle **mord** : Bonheur -4.

Pour la calmer, nourris-la.

**La mort.** Quand les 3 jauges tombent à 0, la patate meurt : c'est le GAME OVER.
Tes pièces et tes décors sont gardés.
Entrée : tu adoptes une nouvelle patate. Échap : retour au menu.

## 4. Prendre soin d'elle

| Action | Touche | Effet |
|---|---|---|
| Nourrir | N | coûte 5 pièces ; Faim +30, Bonheur +4 |
| Nettoyer | L | Propreté +35 |
| Jouer | J | un mini-jeu (voir plus bas) |
| Clic sur la patate | souris | un câlin ; ou une morsure si elle est agressive (Bonheur -4) |

- Sans assez de pièces, rien n'est débité et le jeu te le dit :
  « Pas assez de pièces ! Un repas coûte 5 pièces : gagne-en avec Jouer. »
- On ne peut pas cliquer sur la patate plus d'une fois toutes les 1,2 secondes.

## 5. Le temps

- Le temps de jeu avance comme le temps réel (sauf en mode démo).
- Il **s'arrête** dans les menus, les règles et la boutique.
- Il **continue** pendant un mini-jeu : la patate peut même mourir pendant que tu joues.

## 6. Grandir

| Étape | Quand ? |
|---|---|
| Bébé | à la naissance |
| Ado | à 2 minutes de jeu |
| Adulte | à 5 minutes de jeu (forme finale) |

Au moment d'évoluer, sa forme dépend de la **moyenne de ses 3 jauges** :

| Moyenne | Forme | Pièces offertes |
|---|---|---|
| 65 ou plus | favorable | +40 |
| entre 35 et 65 | neutre | +25 |
| moins de 35 | défavorable | +10 |

## 7. Les mini-jeux

Après un mini-jeu, la patate gagne du bonheur, mais jouer lui donne faim et la salit :

| Résultat | Bonheur | Faim | Propreté | Pièces (Chifoumi) | Pièces (Memory, x1,5) |
|---|---|---|---|---|---|
| Victoire | +35 | -6 | -8 | 10 | 15 |
| Égalité | +22 | -6 | -8 | 5 | 8 |
| Défaite | +12 | -6 | -8 | 2 | 3 |

- **Chifoumi** : 3 manches contre la patate. P = pierre, F = feuille, C = ciseaux, ou un clic sur la carte.
  Les deux mains restent visibles 1,5 seconde. Le score final décide du résultat.
- **Memory** : 12 cartes, soit 6 paires. Clique sur 2 cartes (ou flèches + Entrée).
  Une paire ratée reste visible 0,8 seconde.
  10 coups ou moins pour gagner, 14 ou moins pour l'égalité, au-delà c'est perdu.
- **Échap** pendant un mini-jeu : partie abandonnée, ni gain ni perte.
- Les gains arrivent quand tu quittes l'écran de résultat (Entrée ou clic).

## 8. La boutique (S)

| Article | Prix | Effet |
|---|---|---|
| Festin royal | 40 | Faim +60 |
| Bain moussant | 35 | Propreté +60 |
| Grande fête | 45 | Bonheur +60 |
| Ferme | gratuit | décor de départ |
| Nuit étoilée | 80 | décor |
| Plage | 100 | décor |
| Neige | 100 | décor |
| Pays des bonbons | 120 | décor |
| Espace | 150 | décor |

- Un boost est refusé si la jauge visée est déjà à 95 ou plus (rien n'est débité).
- Un décor s'achète une fois et se garde pour toujours, même après la mort de la patate.
  En choisissant un décor déjà acheté, tu le remets.
- Un décor est montré en aperçu quand tu le sélectionnes.
- Commandes : flèches haut et bas, Entrée pour acheter, Échap ou S pour fermer.
  À la souris : un clic pour choisir, un deuxième clic pour acheter.

## 9. Le mode démo (F1 ou Tab)

Le mode démo sert à montrer tout le jeu en quelques minutes. Un panneau à gauche rappelle les touches :

| Touche | Effet |
|---|---|
| T | vitesse du temps : x1, x5, x20, x100, puis x1 |
| Gauche / Droite | -10 s / +10 s de jeu (l'âge suit) |
| Bas / Haut | -60 s / +60 s de jeu |
| F / P / B | Faim / Propreté / Bonheur +10 (avec Maj : -10) |
| I / M / C | les 3 jauges à 100 / 50 / 10 |
| E | évolution immédiate (avec ses pièces) |
| R | nouvelle patate, même nom (pièces et décors gardés) |
| G | +100 pièces (avec Maj : -100) |

Il y a quelques règles particulières :
- En mode démo, la patate **ne peut pas mourir**.
- Revenir en arrière dans le temps n'annule pas une évolution.
- En quittant le mode démo, la vitesse revient à x1.

## 10. Divers

- **F11** : plein écran. L'image garde ses proportions, avec des bandes noires si besoin.
- La partie est **sauvegardée toute seule** (voir le README pour l'emplacement du fichier).
