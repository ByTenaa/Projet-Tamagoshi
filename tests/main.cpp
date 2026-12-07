// Point d'entrée des tests : lance chaque groupe de tests du modèle, puis affiche le bilan.
#include "check.hpp"

void testCreature(TestRunner& t);
void testTime(TestRunner& t);
void testSession(TestRunner& t);
void testShop(TestRunner& t);
void testMiniGames(TestRunner& t);
void testSave(TestRunner& t);
void testDemo(TestRunner& t);
void testSpecies(TestRunner& t);

int main() {
    TestRunner t;
    testCreature(t);
    testTime(t);
    testSession(t);
    testShop(t);
    testMiniGames(t);
    testSave(t);
    testDemo(t);
    testSpecies(t);
    return t.finish();
}
