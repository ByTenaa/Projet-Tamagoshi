// GameEvent : ce qui s'est passé tout seul pendant une mise à jour, pour que l'écran puisse le montrer.
#pragma once

struct GameEvent {
    enum class Type {
        Evolved,            // la patate a grandi (coins = pièces offertes)
        BecameAggressive,   // elle vient de devenir agressive
        Died
    };
    Type type;
    int coins = 0;
};
