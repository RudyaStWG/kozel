#pragma once
#include <iostream>
#include <SFML/Graphics.hpp>
#include <vector>
#include <memory>
#include <array>
#include "Card.h"
#include "Player.h"
#include "Deck.h"
#include "HvalenkaSystem.h"

// Предварительное объявление класса Renderer
class Renderer;

// Состояния игры
enum class GameState {
    MainMenu,
    HvalenkaSelection,
    TrumpSelection,
    FirstDistribution,
    CardDistribution,
    RoundInProgress,
    PartyOver
};

// Счет партии
struct PartyScore {
    int team1Old;
    int team2Old;
    int team1New;
    int team2New;
};

namespace GameConfig {
    enum class PlayerPosition { Bottom, Left, Top, Right };

    struct PlayerConfig {
        PlayerPosition position;
        bool vertical;
        float baseX;
        float baseY;
    };

    constexpr float CARD_WIDTH = 100.0f;
    constexpr float CARD_HEIGHT = 150.0f;
    constexpr float CARD_OVERLAP = 30.0f;
    constexpr float MARGIN = 70.0f;
    constexpr int PARTY_WIN_SCORE = 12;
}

class Game {
public:
    Game();
    ~Game();

    void run();

    // Геттеры
    sf::RenderWindow& getWindow() { return window; }
    const std::vector<Player>& getPlayers() const { return players; }
    GameState getGameState() const { return gameState; }
    size_t getCurrentPlayerIndex() const { return currentPlayerIndex; }
    size_t getHvalenkaPlayerIndex() const { return hvalenkaPlayerIndex; }
    const PartyScore& getCurrentParty() const { return currentParty; }
    const std::vector<Card>& getTableCards() const { return tableCards; }
    Suit getCurrentTrump() const { return currentTrump; }
    int getCurrentRound() const { return currentRound; }
    float getFrameTime() const { return clock.restart().asSeconds(); }
    const sf::RectangleShape& getStartButton() const { return startButton; }

    // Методы проверки карт
    bool playerHasSuit(Suit suit) const;
    bool isValidMove(const Card& card, bool silent = false) const;
    bool playerHasTrump() const;
    bool playerHasPlainSuit(Suit suit) const;
    bool playerHasAnyTrump() const;
    bool playerHasPlainCardsOfSuit(Suit suit) const;
    bool isStartButtonClicked(const sf::Vector2i& mousePos) const;

    // Игровые действия
    void playCard(Player& player, size_t cardIndex);
    void handleSpecialCombination(Player& player, size_t cardIndex);
    void transferHvalenka();
    void resetGame();
    void resetAfterSpecialCombo();

private:
    // Вспомогательные методы
    void initResources();
    void setupPlayerCardPositions();
    void updateTrump();
    void debugPrintTurnOrder() const;

    // Методы для первой раздачи
    void playFirstDistributionCard(Player& player, size_t cardIndex);
    void prepareFirstDistribution();
    void handleFirstDistributionRound();
    void finishFirstDistributionRound();
    void completeFirstDistribution();

    void startGame();

    // Обработка ввода
    void processInput();
    void handleMouseClick(const sf::Vector2i& mousePos);
    void handleHvalenkaSelection(const sf::Vector2i& mousePos);
    void handleCardSelection(const sf::Vector2i& mousePos);
    void handleTrumpSelection(const sf::Vector2i& mousePos);
    void handleFirstDistributionCardSelection(const sf::Vector2i& mousePos);

    // Логика игры
    void startNewDistribution(HvalenkaSystem::Type type);
    void prepareDistribution();
    void finishRound();
    void finishDistribution();
    void updateGameState();

    // Вспомогательные расчеты
    int calculateRoundPoints() const;
    int determineRoundWinner() const;
    bool isPartyOver() const;
    bool checkDistributionComplete() const;
    int getDistributionsCount() const;
    int getCardsPerDistribution() const;

    // Методы обработки результатов
    void handle60Draw();
    void handleTeamWin(int teamIndex);
    void resetForNewHvalenka();
    void endParty();
    void prepareForHvalenkaSelection();
    void resetBonusPoints();
    int calculateWinPoints(int teamIndex) const;
    bool isTeam1(int playerIndex) const;

    // Члены класса
    mutable sf::Clock clock;
    sf::RectangleShape startButton;
    sf::RenderWindow window;
    std::vector<Player> players;
    Deck deck;
    std::unique_ptr<Renderer> renderer;

    GameState gameState;
    Suit currentTrump;
    int currentRound;
    int currentDistribution;
    size_t hvalenkaPlayerIndex;
    size_t currentPlayerIndex;
    PartyScore currentParty;
    HvalenkaSystem::Type currentHvalenka;

    std::vector<Card> tableCards;
    std::vector<Card> usedCards;

    struct {
        int team1Bonus = 0;
        int team2Bonus = 0;
    } bonusPoints;

    bool isFirstMoveInRound;
    bool wasSpecialCombination = false;
    bool isFirstDistribution = true;
};

inline std::string suitToString(Suit suit) {
    static const std::vector<std::string> names = { "Diamonds", "Hearts", "Spades", "Clubs" };
    return names[static_cast<int>(suit)];
}