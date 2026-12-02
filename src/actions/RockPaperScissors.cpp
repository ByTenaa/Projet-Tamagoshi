#include "actions/RockPaperScissors.hpp"

#include <algorithm>
#include <string>
#include "model/Creature.hpp"
#include "ui/DrawUtils.hpp"

namespace {

using draw::Align;
using Font = Resources::FontId;

constexpr float RevealDuration = 1.5f;

const char* choiceFile(Choice c) {
    switch (c) {
        case Choice::Rock: return "ui/rps_rock.png";
        case Choice::Paper: return "ui/rps_paper.png";
        default: return "ui/rps_scissors.png";
    }
}

const char* choiceName(Choice c) {
    switch (c) {
        case Choice::Rock: return "Pierre";
        case Choice::Paper: return "Feuille";
        default: return "Ciseaux";
    }
}

const char* choiceKey(Choice c) {
    switch (c) {
        case Choice::Rock: return "P";
        case Choice::Paper: return "F";
        default: return "C";
    }
}

constexpr Choice AllChoices[3] = {Choice::Rock, Choice::Paper, Choice::Scissors};

}  // namespace

RockPaperScissors::RockPaperScissors() : rng(std::random_device{}()) {}

RockPaperScissors::RockPaperScissors(unsigned seed) : rng(seed) {}

int RockPaperScissors::compare(Choice player, Choice ai) {
    if (player == ai) return 0;
    const bool wins = (player == Choice::Rock && ai == Choice::Scissors) ||
                      (player == Choice::Paper && ai == Choice::Rock) ||
                      (player == Choice::Scissors && ai == Choice::Paper);
    return wins ? 1 : -1;
}

sf::FloatRect RockPaperScissors::choiceRect(int index) {
    return {260.f + 150.f * static_cast<float>(index), 244.f, 140.f, 190.f};
}

void RockPaperScissors::play(Choice choice) {
    playerChoice = choice;
    aiChoice = AllChoices[std::uniform_int_distribution<int>(0, 2)(rng)];
    lastOutcome = compare(playerChoice, aiChoice);
    if (lastOutcome > 0) ++playerScore;
    if (lastOutcome < 0) ++aiScore;
    phase = Phase::Reveal;
    timer = 0.f;
}

void RockPaperScissors::handleEvent(const sf::Event& event) {
    if (event.type == sf::Event::MouseMoved) mouse = {static_cast<float>(event.mouseMove.x), static_cast<float>(event.mouseMove.y)};
    if (phase == Phase::WaitingChoice) {
        if (event.type == sf::Event::KeyPressed) {
            if (event.key.code == sf::Keyboard::P) play(Choice::Rock);
            if (event.key.code == sf::Keyboard::F) play(Choice::Paper);
            if (event.key.code == sf::Keyboard::C) play(Choice::Scissors);
        } else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
            const sf::Vector2f p(static_cast<float>(event.mouseButton.x), static_cast<float>(event.mouseButton.y));
            for (int i = 0; i < 3; ++i) {
                if (choiceRect(i).contains(p)) {
                    play(AllChoices[i]);
                    break;
                }
            }
        }
    } else if (phase == Phase::ShowFinal) {
        const bool click = event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left;
        const bool key = event.type == sf::Event::KeyPressed &&
                         (event.key.code == sf::Keyboard::Enter || event.key.code == sf::Keyboard::Space);
        if (click || key) finished = true;
    }
}

void RockPaperScissors::update(float dt) {
    if (phase != Phase::Reveal) return;
    timer += dt;
    if (timer < RevealDuration) return;

    if (round < TotalRounds) {
        ++round;
        phase = Phase::WaitingChoice;
    } else {
        // Fin de partie : on compare les manches gagnées.
        if (playerScore > aiScore) result = MiniGameResult::Win;
        else if (playerScore < aiScore) result = MiniGameResult::Lose;
        else result = MiniGameResult::Draw;
        phase = Phase::ShowFinal;
    }
}

// ---------------------------------------------------------------------------------------------
//  Affichage
// ---------------------------------------------------------------------------------------------

void RockPaperScissors::draw(sf::RenderTarget& window) {
    sf::RectangleShape dim({static_cast<float>(cfg::WindowWidth), static_cast<float>(cfg::WindowHeight)});
    dim.setFillColor(draw::col::Dim);
    window.draw(dim);

    draw::panel(window, {180.f, 90.f, 600.f, 400.f}, draw::col::Cream, draw::col::Border, 5.f);
    draw::text(window, "CHIFOUMI", Font::Pixel, 28, draw::col::Ink, 480.f, 108.f, Align::Center);

    const int shownRound = std::min(round, TotalRounds);
    draw::text(window, "Manche " + std::to_string(shownRound) + " / " + std::to_string(TotalRounds) + "      Toi " +
                           std::to_string(playerScore) + " - " + std::to_string(aiScore) + " Patate",
               Font::Text, 32, sf::Color(110, 100, 150), 480.f, 156.f, Align::Center);

    switch (phase) {
        case Phase::WaitingChoice: drawChoiceButtons(window); break;
        case Phase::Reveal: drawReveal(window); break;
        case Phase::ShowFinal: drawFinal(window); break;
    }
}

void RockPaperScissors::drawChoiceButtons(sf::RenderTarget& window) {
    draw::text(window, "Fais ton choix !", Font::Text, 34, draw::col::Ink, 480.f, 200.f, Align::Center);
    for (int i = 0; i < 3; ++i) {
        const sf::FloatRect r = choiceRect(i);
        const bool hover = r.contains(mouse);
        sf::FloatRect shown = r;
        if (hover) shown.top -= 4.f;
        draw::panel(window, shown, hover ? sf::Color(255, 240, 200) : sf::Color(238, 232, 250), draw::col::Ink, 4.f);
        draw::icon(window, Resources::texture(choiceFile(AllChoices[i])), shown.left + (shown.width - 24.f * 4.f) / 2.f,
                   shown.top + 14.f, 4.f);
        draw::text(window, choiceName(AllChoices[i]), Font::Text, 30, draw::col::Ink, shown.left + shown.width / 2.f,
                   shown.top + 108.f, Align::Center);
        draw::text(window, std::string("[") + choiceKey(AllChoices[i]) + "]", Font::Text, 24, sf::Color(130, 120, 160),
                   shown.left + shown.width / 2.f, shown.top + 148.f, Align::Center);
    }
}

void RockPaperScissors::drawReveal(sf::RenderTarget& window) {
    draw::text(window, "Toi", Font::Text, 34, draw::col::Ink, 330.f, 196.f, Align::Center);
    draw::text(window, "Patate", Font::Text, 34, draw::col::Ink, 630.f, 196.f, Align::Center);
    draw::text(window, "VS", Font::Pixel, 24, sf::Color(190, 60, 60), 480.f, 306.f, Align::Center);

    const float shake = timer < 0.5f ? std::sin(timer * 60.f) * 4.f : 0.f;   // suspense : les mains tremblent
    draw::icon(window, Resources::texture(choiceFile(playerChoice)), 330.f - 48.f, 250.f + shake, 4.f);
    draw::icon(window, Resources::texture(choiceFile(aiChoice)), 630.f - 48.f, 250.f - shake, 4.f);

    if (timer >= 0.5f) {
        const char* text = lastOutcome > 0 ? "Gagné !" : lastOutcome < 0 ? "Perdu..." : "Égalité";
        const sf::Color c = lastOutcome > 0 ? sf::Color(40, 150, 70) : lastOutcome < 0 ? sf::Color(190, 50, 50) : sf::Color(110, 100, 150);
        draw::text(window, text, Font::Text, 52, c, 480.f, 394.f, Align::Center);
    }
}

void RockPaperScissors::drawFinal(sf::RenderTarget& window) {
    std::string title, sub;
    sf::Color c;
    switch (result) {
        case MiniGameResult::Win:
            title = "VICTOIRE !"; sub = "Ta patate est ravie : gros bonus de bonheur !"; c = sf::Color(40, 150, 70); break;
        case MiniGameResult::Draw:
            title = "ÉGALITÉ"; sub = "Match nul : bonheur en hausse."; c = sf::Color(110, 100, 150); break;
        default:
            title = "DÉFAITE"; sub = "Perdu, mais elle s'est quand même amusée."; c = sf::Color(190, 50, 50); break;
    }
    draw::text(window, title, Font::Text, 72, c, 480.f, 206.f, Align::Center);
    draw::text(window, "Score final : Toi " + std::to_string(playerScore) + " - " + std::to_string(aiScore) + " Patate",
               Font::Text, 34, draw::col::Ink, 480.f, 300.f, Align::Center);
    draw::text(window, sub, Font::Text, 30, draw::col::Ink, 480.f, 345.f, Align::Center);
    draw::text(window, "Clique ou appuie sur Entrée pour continuer", Font::Text, 28, sf::Color(110, 100, 150), 480.f, 425.f, Align::Center);
}
