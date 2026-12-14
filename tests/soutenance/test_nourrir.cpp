// Test unitaire présenté à la soutenance : l'action « Nourrir » (GameSession::feed, dans GameSession.cpp).
//
// La règle testée (voir REGLES_DU_JEU.md) :
//   un repas coûte 5 pièces ; sans 5 pièces, nourrir est refusé et rien ne change
//   (ni les pièces, ni la jauge de faim).
//
// Le test suit le plan classique : 1. Préparer  2. Agir  3. Vérifier (avec assert).
// Lancer : ./build/test_nourrir   (ou la tâche VS Code « Test soutenance : nourrir »)

#undef NDEBUG   // les assert restent actifs même en Release
#include <cassert>
#include <cmath>
#include <iostream>

#include "model/GameSession.hpp"

int main() {
    std::cout << "Test unitaire de GameSession::feed() (bouton « Nourrir »)" << std::endl;

    // 1. Préparer : une partie neuve (30 pièces), on dépense tout en 6 repas de 5 pièces,
    //    puis on laisse passer 60 s pour que la créature ait de nouveau faim
    GameSession session;
    session.newGame("Patate");
    for (int meal = 0; meal < 6; ++meal) session.feed();
    session.update(60.f);
    assert(session.getCoins() == 0);
    const float hungerBefore = session.getCreature().getNeed(NeedKind::Hunger);

    // 2. Agir : on essaie de nourrir sans argent
    const bool fed = session.feed();

    // 3. Vérifier : c'est refusé, et rien n'a bougé
    assert(!fed);                                    // feed() répond « non »
    assert(session.getCoins() == 0);                 // aucune pièce débitée
    const float hungerAfter = session.getCreature().getNeed(NeedKind::Hunger);
    assert(std::fabs(hungerAfter - hungerBefore) < 0.001f);   // la faim n'a pas bougé (float : à 0,001 près)

    std::cout << "  [OK] sans assez de pièces, nourrir est refusé et rien ne change" << std::endl;
    std::cout << "Test réussi" << std::endl;
    return 0;
}
