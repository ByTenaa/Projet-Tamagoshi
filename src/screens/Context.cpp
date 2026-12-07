#include "screens/Context.hpp"

#include <iostream>

void Context::save() {
    if (!saves.save(session.toSaveData()))
        std::cerr << "Sauvegarde impossible dans " << saves.getFile().u8string() << '\n';
}
