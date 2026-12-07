// NameScreen : on choisit l'espèce (s'il y en a plusieurs) et le nom de la nouvelle créature, puis la partie commence.
#pragma once

#include <SFML/System/String.hpp>
#include <cstddef>

#include "model/Creature.hpp"
#include "screens/Screen.hpp"
#include "view/CreatureView.hpp"

class NameScreen : public Screen {
public:
    // fullReset : « Nouvelle partie » confirmée (pièces et décors remis à zéro) ; sinon on les garde
    NameScreen(Context& ctx, bool fullReset);

    void handleEvent(const sf::Event& event) override;
    void update(float realDt) override;
    void draw(sf::RenderTarget& target) override;

private:
    void start();
    void changeSpecies(int delta);   // flèches gauche / droite, en boucle
    const Species& chosen() const;
    void drawSpeciesPicker(sf::RenderTarget& target);
    static bool isAllowed(sf::Uint32 c);

    bool fullReset;
    sf::String name;
    std::size_t speciesIndex;
    float time = 0.f;
    Creature hatchling;   // aperçu de l'espèce choisie
    CreatureView view;
};
