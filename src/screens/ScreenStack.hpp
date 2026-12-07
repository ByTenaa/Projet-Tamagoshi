// ScreenStack : la pile d'écrans (la partie, la pause par-dessus...) ; seul l'écran du dessus reçoit clavier et souris.
#pragma once

#include <memory>
#include <vector>

#include "screens/Screen.hpp"

class ScreenStack {
public:
    // Ces demandes sont appliquées par applyChanges(), entre deux étapes de la boucle :
    // un écran peut donc demander sa propre fermeture sans être détruit pendant qu'il s'exécute.
    void push(std::unique_ptr<Screen> screen);
    void pop();
    void popAbove(const Screen& screen);   // ferme tout ce qui est au-dessus de cet écran
    void replaceAll(std::unique_ptr<Screen> screen);
    void applyChanges();

    bool isEmpty() const { return screens.empty(); }
    bool timeRuns() const;                      // l'écran du dessus laisse-t-il passer le temps de jeu ?
    void handleEvent(const sf::Event& event);   // à l'écran du dessus seulement
    void update(float realDt);                  // tous les écrans (les animations continuent sous un menu)
    void draw(sf::RenderTarget& target);        // depuis le dernier écran opaque jusqu'au sommet

private:
    struct Change {
        enum class Kind { Push, Pop, PopAbove, ReplaceAll } kind;
        std::unique_ptr<Screen> screen;
        const Screen* target = nullptr;
    };

    std::vector<std::unique_ptr<Screen>> screens;
    std::vector<Change> changes;
};
