#include "app/Scenario.hpp"

#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>

namespace {
bool keyFromName(const std::string& name, sf::Keyboard::Key& key) {
    if (name.size() == 1 && name[0] >= 'A' && name[0] <= 'Z') {
        key = static_cast<sf::Keyboard::Key>(sf::Keyboard::A + (name[0] - 'A'));
        return true;
    }
    if (name.size() >= 2 && name[0] == 'F') {   // F1 à F12
        const int n = std::atoi(name.c_str() + 1);
        if (n >= 1 && n <= 12) {
            key = static_cast<sf::Keyboard::Key>(sf::Keyboard::F1 + (n - 1));
            return true;
        }
    }
    static const std::map<std::string, sf::Keyboard::Key> named = {
        {"Enter", sf::Keyboard::Enter},  {"Escape", sf::Keyboard::Escape}, {"Space", sf::Keyboard::Space},
        {"Tab", sf::Keyboard::Tab},      {"Backspace", sf::Keyboard::Backspace}, {"Up", sf::Keyboard::Up},
        {"Down", sf::Keyboard::Down},    {"Left", sf::Keyboard::Left},    {"Right", sf::Keyboard::Right}};
    const auto found = named.find(name);
    if (found == named.end()) return false;
    key = found->second;
    return true;
}

sf::Event mouseButton(sf::Event::EventType type, int x, int y) {
    sf::Event event{};
    event.type = type;
    event.mouseButton.button = sf::Mouse::Left;
    event.mouseButton.x = x;
    event.mouseButton.y = y;
    return event;
}
}  // namespace

Scenario Scenario::load(const std::filesystem::path& file, std::string& error) {
    Scenario scenario;
    std::ifstream in(file);
    if (!in) {
        error = "Scénario introuvable : " + file.u8string();
        return scenario;
    }
    float at = 0.f;
    std::string line;
    for (int number = 1; std::getline(in, line); ++number) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::istringstream words(line);
        std::string command;
        words >> command;
        Step step;
        step.at = at;
        if (command.empty() || command[0] == '#') continue;
        if (command == "wait") {
            float seconds = 0.f;
            words >> seconds;
            at += seconds;
        } else if (command == "key") {
            std::string name;
            words >> name;
            const bool shift = name.rfind("shift+", 0) == 0;
            if (shift) name = name.substr(6);
            step.event.type = sf::Event::KeyPressed;
            step.event.key.shift = shift;
            if (!keyFromName(name, step.event.key.code)) {
                error = "Scénario, ligne " + std::to_string(number) + " : touche inconnue « " + name + " »";
                return scenario;
            }
            scenario.steps.push_back(step);
            step.event.type = sf::Event::KeyReleased;
            scenario.steps.push_back(step);
        } else if (command == "text") {
            std::string text;
            std::getline(words >> std::ws, text);
            for (sf::Uint32 c : sf::String::fromUtf8(text.begin(), text.end())) {
                step.event.type = sf::Event::TextEntered;
                step.event.text.unicode = c;
                scenario.steps.push_back(step);
            }
        } else if (command == "click" || command == "move") {
            int x = 0, y = 0;
            words >> x >> y;
            step.event.type = sf::Event::MouseMoved;
            step.event.mouseMove.x = x;
            step.event.mouseMove.y = y;
            scenario.steps.push_back(step);
            if (command == "click") {
                step.event = mouseButton(sf::Event::MouseButtonPressed, x, y);
                scenario.steps.push_back(step);
                step.event = mouseButton(sf::Event::MouseButtonReleased, x, y);
                scenario.steps.push_back(step);
            }
        } else if (command == "shot") {
            step.capture = true;
            words >> step.file;
            scenario.steps.push_back(step);
        } else if (command == "quit") {
            step.quit = true;
            scenario.steps.push_back(step);
        } else {
            error = "Scénario, ligne " + std::to_string(number) + " : commande inconnue « " + command + " »";
            return scenario;
        }
    }
    return scenario;
}

std::vector<Scenario::Step> Scenario::takeDue() {
    std::vector<Step> due;
    while (next < steps.size() && steps[next].at <= time) {
        due.push_back(steps[next++]);
        if (due.back().capture) break;   // la capture montre l'écran AVANT les actions suivantes
    }
    return due;
}
