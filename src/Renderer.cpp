#include "Renderer.h"
#include "Game.h"
#include "Card.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>

Renderer::Renderer(Game& game) : game(game) {
    if (!font.loadFromFile("../../assets/fonts/arial.ttf")) {
        throw std::runtime_error("Failed to load font file");
    }

    // Инициализация фона
    if (!backgroundTexture.loadFromFile("../../assets/background/background.png")) {
        throw std::runtime_error("Failed to load background image");
    }
    backgroundSprite.setTexture(backgroundTexture);

    // Масштабирование фона под размер окна
    auto windowSize = game.getWindow().getSize();
    auto textureSize = backgroundTexture.getSize();
    backgroundSprite.setScale(
        static_cast<float>(windowSize.x) / textureSize.x,
        static_cast<float>(windowSize.y) / textureSize.y
    );

    restartButton.setSize(sf::Vector2f(200, 50));
    restartButton.setFillColor(sf::Color::Green);
    restartButton.setOutlineThickness(2);
    restartButton.setOutlineColor(sf::Color::White);
}

void Renderer::render() {
    game.getWindow().clear(sf::Color(0, 100, 0));

    // Отрисовка фона
    game.getWindow().draw(backgroundSprite);

    try {
        renderPartyInfo();

        switch (game.getGameState()) {
        case GameState::MainMenu:
            renderMainMenu();
            break;

        case GameState::TrumpSelection:
            renderTrumpSelection();
            break;

        case GameState::HvalenkaSelection:
            renderHvalenkaSelection();
            break;

        case GameState::CardDistribution:

        case GameState::FirstDistribution:

        case GameState::RoundInProgress:
            renderRoundInfo();
            renderTrumpIndicator();
            if (!game.getTableCards().empty()) {
                renderTableCards();
            }
            for (size_t i = 0; i < game.getPlayers().size(); ++i) {
                game.getPlayers()[i].render(
                    game.getWindow(),
                    i == game.getCurrentPlayerIndex(),
                    i == game.getHvalenkaPlayerIndex()
                );
            }
            break;

        case GameState::PartyOver:
            renderPartyResult();
            break;
        }
    }
    catch (const std::exception& e) {
        sf::Text errorText("Render Error: " + std::string(e.what()), font, 20);
        errorText.setPosition(50, 50);
        errorText.setFillColor(sf::Color::Red);
        game.getWindow().draw(errorText);
    }

    renderDebugInfo();
    game.getWindow().display();
}

void Renderer::renderMainMenu() {
    // Отрисовка фона
    game.getWindow().draw(backgroundSprite);

    // Отрисовка кнопки
    game.getWindow().draw(game.getStartButton());

    // Текст на кнопке
    sf::Text startText("Start Game", font, 40);
    startText.setPosition(700, 415);
    startText.setFillColor(sf::Color::Black);
    game.getWindow().draw(startText);
}

void Renderer::renderTrumpSelection() {
    // Отрисовываем фон с картами игроков
    game.getWindow().draw(backgroundSprite);

    // Отрисовываем карты всех игроков
    for (size_t i = 0; i < game.getPlayers().size(); ++i) {
        game.getPlayers()[i].render(
            game.getWindow(),
            i == game.getCurrentPlayerIndex(),
            i == game.getHvalenkaPlayerIndex()
        );
    }

    // Затемнение фона для меню выбора
    sf::RectangleShape overlay(sf::Vector2f(game.getWindow().getSize()));
    overlay.setFillColor(sf::Color(0, 0, 0, 150));
    game.getWindow().draw(overlay);

    // Отрисовываем текст выбора козыря
    sf::Text text("Choose Trump Suit:", font, 40);
    text.setPosition(400, 150);
    text.setFillColor(sf::Color::White);
    game.getWindow().draw(text);

    // Отрисовываем кнопки выбора масти
    std::vector<std::pair<sf::FloatRect, std::string>> trumpButtons = {
        {sf::FloatRect(400, 250, 200, 60), "Hearts"},
        {sf::FloatRect(400, 330, 200, 60), "Diamonds"},
        {sf::FloatRect(400, 410, 200, 60), "Clubs"},
        {sf::FloatRect(400, 490, 200, 60), "Spades"}
    };

    for (const auto& [bounds, suit] : trumpButtons) {
        renderButton(bounds, suit);
    }
}

void Renderer::renderDebugInfo() const {
    sf::Text debugText;
    debugText.setFont(font);
    debugText.setCharacterSize(16);
    debugText.setFillColor(sf::Color::White);
    debugText.setPosition(5, 50);

    debugText.setString(
        "FPS: " + std::to_string(1.f / game.getFrameTime()) +
        "\nState: " + std::to_string(static_cast<int>(game.getGameState())) +
        "\nCards: " + std::to_string(game.getTableCards().size())
    );
    game.getWindow().draw(debugText);
}

void Renderer::renderPartyInfo() const {
    const auto& party = game.getCurrentParty();

    // Очки партии
    sf::Text partyScoreText(
        "Party: " + std::to_string(party.team1New) +
        " - " + std::to_string(party.team2New),
        font, 32
    );
    partyScoreText.setPosition(50, 20);
    game.getWindow().draw(partyScoreText);

    // Очки раздачи
    sf::Text distributionScoreText(
        "Round: " + std::to_string(party.team1Old) +
        " - " + std::to_string(party.team2Old),
        font, 24
    );
    distributionScoreText.setPosition(50, 60);
    game.getWindow().draw(distributionScoreText);
}

void Renderer::renderHvalenkaSelection() const {
    // Заголовок выбора режима игры
    sf::Text title("Select game mode:", font, 40);
    title.setPosition(350, 150);
    title.setFillColor(sf::Color::White);
    game.getWindow().draw(title);

    // Варианты выбора режима
    std::vector<std::pair<std::string, HvalenkaSystem::Type>> options = {
        {"Siski (2 cards)", HvalenkaSystem::Type::Siski2},
        {"Big Siski (4 cards)", HvalenkaSystem::Type::BigSiski4},
        {"Standart (8 cards)", HvalenkaSystem::Type::Standard8}
    };

    // Отрисовка кнопок выбора
    float yPos = 250.f;
    for (const auto& [text, type] : options) {
        renderButton(sf::FloatRect(400, yPos, 300, 60), text);
        yPos += 80.f;
    }
}

void Renderer::renderRoundInfo() const {
    sf::Text roundText(
        "Round " + std::to_string(game.getCurrentRound() + 1),
        font, 30
    );
    roundText.setPosition(game.getWindow().getSize().x - 250, 50);
    roundText.setFillColor(sf::Color::White);
    game.getWindow().draw(roundText);
}

void Renderer::renderTrumpIndicator() const {
    std::string trumpName = suitToString(game.getCurrentTrump());

    // Отрисовка индикатора козыря
    sf::Text trumpText("Trump: " + trumpName, font, 30);
    trumpText.setPosition(50, 50);
    trumpText.setFillColor(sf::Color::Green);
    game.getWindow().draw(trumpText);
}

void Renderer::renderTableCards() const {
    const auto& cards = game.getTableCards();
    const float centerX = game.getWindow().getSize().x / 2 - 50.f;
    const float centerY = game.getWindow().getSize().y / 2 - 75.f;

    // Расположение карт на столе для каждого игрока
    for (size_t i = 0; i < cards.size(); ++i) {
        sf::Sprite card = cards[i].getSprite();
        card.setRotation(0.f);

        float x = centerX, y = centerY;
        switch ((game.getHvalenkaPlayerIndex() + i) % 4) {
        case 0: y += 100; break;  // Нижний игрок
        case 1: x -= 100; break;  // Левый игрок
        case 2: y -= 100; break;  // Верхний игрок
        case 3: x += 100; break;  // Правый игрок
        }

        card.setPosition(sf::Vector2f(x, y));
        game.getWindow().draw(card);
    }
}

void Renderer::renderPartyResult() const {
    // Затемнение фона
    sf::RectangleShape overlay(sf::Vector2f(game.getWindow().getSize()));
    overlay.setFillColor(sf::Color(0, 0, 0, 200));
    game.getWindow().draw(overlay);

    // Текст "Game Over!"
    sf::Text gameOverText("Game Over!", font, 80);
    gameOverText.setPosition(
        game.getWindow().getSize().x / 2 - gameOverText.getLocalBounds().width / 2,
        300
    );
    game.getWindow().draw(gameOverText);

    // Текст победителя
    sf::Text winnerText;
    const auto& party = game.getCurrentParty();
    winnerText.setString(
        (party.team1New >= PARTY_WIN_SCORE) ? "Team 1 Wins!" : "Team 2 Wins!"
    );
    winnerText.setFont(font);
    winnerText.setCharacterSize(40);
    winnerText.setPosition(
        game.getWindow().getSize().x / 2 - winnerText.getLocalBounds().width / 2,
        400
    );
    game.getWindow().draw(winnerText);

    // Кнопка перезапуска
    sf::RectangleShape button = restartButton;
    button.setPosition(
        game.getWindow().getSize().x / 2 - 100,
        500
    );
    game.getWindow().draw(button);

    // Текст на кнопке
    sf::Text restartText("New Game", font, 30);
    restartText.setPosition(
        button.getPosition().x + button.getSize().x / 2 - restartText.getLocalBounds().width / 2,
        button.getPosition().y + button.getSize().y / 2 - restartText.getLocalBounds().height / 2
    );
    restartText.setFillColor(sf::Color::Black);
    game.getWindow().draw(restartText);
}

bool Renderer::isRestartButtonClicked(const sf::Vector2i& mousePos) const {
    sf::RectangleShape button = restartButton;
    button.setPosition(
        game.getWindow().getSize().x / 2 - 100,
        500
    );
    return button.getGlobalBounds().contains(static_cast<sf::Vector2f>(mousePos));
}

void Renderer::renderButton(const sf::FloatRect& bounds, const std::string& text) const {
    // Фон кнопки
    sf::RectangleShape bg(sf::Vector2f(bounds.width, bounds.height));
    bg.setPosition(bounds.left, bounds.top);
    bg.setFillColor(sf::Color(70, 70, 100));
    bg.setOutlineThickness(2);
    bg.setOutlineColor(sf::Color::White);
    game.getWindow().draw(bg);

    // Текст кнопки
    sf::Text option(text, font, 24);
    option.setPosition(bounds.left + 20, bounds.top + 15);
    option.setFillColor(sf::Color::White);
    game.getWindow().draw(option);
}