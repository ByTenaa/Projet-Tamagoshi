// Screen : un écran du jeu (menu, partie, boutique, mini-jeu...) ; la pile d'écrans ne parle qu'à celui du dessus.
#pragma once

#include <SFML/Graphics.hpp>

class Context;

// Pour créer un écran : hériter de Screen, écrire les 3 méthodes, puis l'ouvrir avec ctx.screens.push(...).
class Screen {
public:
    explicit Screen(Context& ctx) : ctx(ctx) {}
    virtual ~Screen() = default;
    Screen(const Screen&) = delete;
    Screen& operator=(const Screen&) = delete;

    virtual void handleEvent(const sf::Event& event) = 0;   // seulement l'écran du dessus
    virtual void update(float realDt) = 0;                   // tous les écrans, chaque image
    virtual void draw(sf::RenderTarget& target) = 0;

    virtual bool letsTimeRun() const { return false; }   // le temps de jeu avance-t-il quand il est dessus ?
    virtual bool isOverlay() const { return false; }     // se dessine-t-il par-dessus l'écran du dessous ?

protected:
    Context& ctx;   // la partie, les images, la pile d'écrans... (voir Context.hpp)
};
