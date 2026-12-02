#include "actions/EchoGame.hpp"

#include <algorithm>
#include <cmath>
#include <string>

#include "actions/MiniGameUI.hpp"
#include "ui/DrawUtils.hpp"

namespace {

using draw::Align;
using Font = Resources::FontId;

sf::Color padColor(int pad, bool lit) {
    static const sf::Color bright[4] = {sf::Color(90, 220, 100), sf::Color(250, 80, 80), sf::Color(255, 226, 70),
                                        sf::Color(90, 160, 255)};
    static const sf::Color dim[4] = {sf::Color(46, 112, 56), sf::Color(130, 44, 50), sf::Color(150, 128, 40),
                                     sf::Color(46, 84, 150)};
    return lit ? bright[pad] : dim[pad];
}

}  // namespace

EchoGame::EchoGame() : rng(std::random_device{}()) { extendSequence(); }

EchoGame::EchoGame(unsigned seed) : rng(seed) { extendSequence(); }

MiniGameResult EchoGame::resultForRounds(int completedRounds) {
    if (completedRounds >= WinRounds) return MiniGameResult::Win;
    if (completedRounds >= DrawRounds) return MiniGameResult::Draw;
    return MiniGameResult::Lose;
}

void EchoGame::extendSequence() { sequence.push_back(std::uniform_int_distribution<int>(0, 3)(rng)); }

sf::FloatRect EchoGame::padRect(int pad) {
    switch (pad) {
        case Up: return {420.f, 160.f, 120.f, 90.f};
        case Right: return {550.f, 255.f, 120.f, 90.f};
        case Down: return {420.f, 350.f, 120.f, 90.f};
        default: return {290.f, 255.f, 120.f, 90.f};
    }
}

int EchoGame::padAt(const sf::Vector2f& p) const {
    for (int i = 0; i < 4; ++i) {
        if (padRect(i).contains(p)) return i;
    }
    return -1;
}

void EchoGame::press(int pad) {
    if (phase != Phase::Waiting || pad < 0 || pad > 3) return;
    pressedPad = pad;
    pressTimer = PressGlow;
    if (pad == sequence[static_cast<std::size_t>(inputIndex)]) {
        ++inputIndex;
        if (inputIndex == static_cast<int>(sequence.size())) {          // toute la suite est répétée
            completed = static_cast<int>(sequence.size());
            if (completed >= MaxRounds) {
                phase = Phase::ShowFinal;
            } else {
                phase = Phase::Success;
                timer = 0.f;
            }
        }
    } else {                                                            // erreur : fin de partie
        failed = true;
        wrongPad = sequence[static_cast<std::size_t>(inputIndex)];
        phase = Phase::Failed;
        timer = 0.f;
    }
}

void EchoGame::handleEvent(const sf::Event& event) {
    switch (event.type) {
        case sf::Event::MouseMoved:
            mouse = {static_cast<float>(event.mouseMove.x), static_cast<float>(event.mouseMove.y)};
            break;
        case sf::Event::MouseButtonPressed:
            if (event.mouseButton.button != sf::Mouse::Left) break;
            if (phase == Phase::ShowFinal) finished = true;
            else press(padAt({static_cast<float>(event.mouseButton.x), static_cast<float>(event.mouseButton.y)}));
            break;
        case sf::Event::KeyPressed:
            switch (event.key.code) {
                case sf::Keyboard::Up: press(Up); break;
                case sf::Keyboard::Right: press(Right); break;
                case sf::Keyboard::Down: press(Down); break;
                case sf::Keyboard::Left: press(Left); break;
                case sf::Keyboard::Enter:
                case sf::Keyboard::Space:
                    if (phase == Phase::ShowFinal) finished = true;
                    break;
                default: break;
            }
            break;
        default: break;
    }
}

int EchoGame::litPad() const {
    if (phase == Phase::Showing) {
        const int idx = static_cast<int>(timer / StepPeriod);
        if (idx < static_cast<int>(sequence.size()) && std::fmod(timer, StepPeriod) < StepOn)
            return sequence[static_cast<std::size_t>(idx)];
        return -1;
    }
    if (phase == Phase::Failed) return wrongPad;       // on montre la bonne réponse
    if (pressTimer > 0.f) return pressedPad;
    return -1;
}

void EchoGame::update(float dt) {
    if (pressTimer > 0.f) pressTimer -= dt;
    timer += dt;
    switch (phase) {
        case Phase::Intro:
            if (timer >= IntroTime) {
                phase = Phase::Showing;
                timer = 0.f;
            }
            break;
        case Phase::Showing:
            if (timer >= StepPeriod * static_cast<float>(sequence.size())) {
                phase = Phase::Waiting;
                inputIndex = 0;
                timer = 0.f;
            }
            break;
        case Phase::Success:
            if (timer >= SuccessTime) {
                extendSequence();
                phase = Phase::Showing;
                timer = 0.f;
            }
            break;
        case Phase::Failed:
            if (timer >= FailTime) phase = Phase::ShowFinal;
            break;
        case Phase::Waiting:
        case Phase::ShowFinal: break;
    }
}

void EchoGame::draw(sf::RenderTarget& window) {
    minigame_ui::frame(window, {160.f, 70.f, 640.f, 460.f}, "ÉCHO");

    if (phase == Phase::ShowFinal) {
        const MiniGameResult r = getResult();
        minigame_ui::resultScreen(window, r, std::to_string(completed) + " manche(s) réussie(s) sur " + std::to_string(MaxRounds),
                                  r == MiniGameResult::Win ? "Une oreille de champion !"
                                  : r == MiniGameResult::Draw ? "Pas mal, elle s'est bien amusée."
                                                             : "Perdu, mais elle s'est quand même amusée.",
                                  150.f);
        return;
    }

    std::string status;
    switch (phase) {
        case Phase::Intro: status = "Regarde bien..."; break;
        case Phase::Showing: status = "Regarde la suite..."; break;
        case Phase::Waiting: status = "À toi !  " + std::to_string(inputIndex) + " / " + std::to_string(sequence.size()); break;
        case Phase::Success: status = "Bravo !"; break;
        default: status = "Raté !"; break;
    }
    draw::text(window, status, Font::Text, 36, draw::col::Ink, 480.f, 108.f, Align::Center);

    const int lit = litPad();
    for (int i = 0; i < 4; ++i) {
        sf::FloatRect r = padRect(i);
        const bool on = i == lit;
        const bool hover = phase == Phase::Waiting && r.contains(mouse);
        draw::panel(window, r, padColor(i, on || hover), on ? sf::Color::White : draw::col::Ink, 4.f);
        // flèche dans le pavé
        sf::ConvexShape arrow(3);
        const sf::Vector2f c(r.left + r.width / 2.f, r.top + r.height / 2.f);
        switch (i) {
            case Up: arrow.setPoint(0, {c.x, c.y - 16.f}); arrow.setPoint(1, {c.x - 16.f, c.y + 12.f}); arrow.setPoint(2, {c.x + 16.f, c.y + 12.f}); break;
            case Down: arrow.setPoint(0, {c.x, c.y + 16.f}); arrow.setPoint(1, {c.x - 16.f, c.y - 12.f}); arrow.setPoint(2, {c.x + 16.f, c.y - 12.f}); break;
            case Left: arrow.setPoint(0, {c.x - 16.f, c.y}); arrow.setPoint(1, {c.x + 12.f, c.y - 16.f}); arrow.setPoint(2, {c.x + 12.f, c.y + 16.f}); break;
            default: arrow.setPoint(0, {c.x + 16.f, c.y}); arrow.setPoint(1, {c.x - 12.f, c.y - 16.f}); arrow.setPoint(2, {c.x - 12.f, c.y + 16.f}); break;
        }
        arrow.setFillColor(sf::Color(255, 255, 255, on ? 255 : 150));
        window.draw(arrow);
    }
    draw::text(window, "Manche", Font::Text, 26, sf::Color(110, 100, 150), 480.f, 262.f, Align::Center);
    draw::text(window, std::to_string(sequence.size()) + "/" + std::to_string(MaxRounds), Font::Pixel, 18, draw::col::Ink, 480.f,
               306.f, Align::Center);
    minigame_ui::hint(window, "Clique ou flèches.   Échap : abandonner", 488.f);
}
