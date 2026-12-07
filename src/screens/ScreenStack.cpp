#include "screens/ScreenStack.hpp"

#include <utility>

void ScreenStack::push(std::unique_ptr<Screen> screen) {
    changes.push_back({Change::Kind::Push, std::move(screen)});
}

void ScreenStack::pop() {
    changes.push_back({Change::Kind::Pop, nullptr});
}

void ScreenStack::popAbove(const Screen& screen) {
    changes.push_back({Change::Kind::PopAbove, nullptr, &screen});
}

void ScreenStack::replaceAll(std::unique_ptr<Screen> screen) {
    changes.push_back({Change::Kind::ReplaceAll, std::move(screen)});
}

void ScreenStack::applyChanges() {
    // Les écrans retirés sont détruits seulement à la fin, une fois toutes les demandes appliquées
    std::vector<std::unique_ptr<Screen>> removed;
    for (Change& change : std::exchange(changes, {})) {
        switch (change.kind) {
            case Change::Kind::Push: screens.push_back(std::move(change.screen)); break;
            case Change::Kind::Pop:
                if (!screens.empty()) {
                    removed.push_back(std::move(screens.back()));
                    screens.pop_back();
                }
                break;
            case Change::Kind::PopAbove:
                while (!screens.empty() && screens.back().get() != change.target) {
                    removed.push_back(std::move(screens.back()));
                    screens.pop_back();
                }
                break;
            case Change::Kind::ReplaceAll:
                for (auto& screen : screens) removed.push_back(std::move(screen));
                screens.clear();
                screens.push_back(std::move(change.screen));
                break;
        }
    }
}

bool ScreenStack::timeRuns() const {
    return !screens.empty() && screens.back()->letsTimeRun();
}

void ScreenStack::handleEvent(const sf::Event& event) {
    if (!screens.empty()) screens.back()->handleEvent(event);
}

void ScreenStack::update(float realDt) {
    for (const auto& screen : screens) screen->update(realDt);
}

void ScreenStack::draw(sf::RenderTarget& target) {
    if (screens.empty()) return;
    std::size_t first = screens.size() - 1;
    while (first > 0 && screens[first]->isOverlay()) --first;
    for (std::size_t i = first; i < screens.size(); ++i) screens[i]->draw(target);
}
