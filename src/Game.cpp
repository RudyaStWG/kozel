#include "Game.h"
#include "Renderer.h"
#include <filesystem>
#include <iostream>
#include <random>
#include <stdexcept>
#include <algorithm>
#include <utility>

namespace fs = std::filesystem;

namespace {
    constexpr float CARD_WIDTH = 100.0f;
    constexpr float CARD_HEIGHT = 150.0f;
    constexpr float CARD_OVERLAP = 30.0f;
    constexpr float MARGIN = 70.0f;
    constexpr int CARDS_IN_DECK = 32;

    enum class PlayerPosition { Bottom, Left, Top, Right };

    struct PlayerConfig {
        PlayerPosition position;
        bool vertical;
        float baseX;
        float baseY;
    };
}

Game::Game() :
    window(sf::VideoMode(1600, 900), "Kozel"),
    gameState(GameState::MainMenu),
    currentTrump(Suit::Hearts),
    currentRound(0),
    currentDistribution(0),
    hvalenkaPlayerIndex(0),
    currentPlayerIndex(0),
    currentParty({ 0, 0, 0, 0 }),
    currentHvalenka(HvalenkaSystem::Type::Standard8),
    renderer(std::make_unique<Renderer>(*this)),
    isFirstDistribution(true)
{
    for (int i = 0; i < 4; ++i) {
        players.emplace_back();
    }

    startButton.setSize(sf::Vector2f(300, 80));
    startButton.setPosition(650, 400);
    startButton.setFillColor(sf::Color(100, 250, 100));
    startButton.setOutlineThickness(2);
    startButton.setOutlineColor(sf::Color::White);

    if (!window.isOpen()) {
        throw std::runtime_error("Failed to create window");
    }

    try {
        initResources();
    }
    catch (const std::exception& e) {
        throw std::runtime_error(std::string("Game initialization failed: ") + e.what());
    }
}

Game::~Game() = default;

void Game::initResources() {
    try {
        deck.initialize("../../assets/cards");
        deck.shuffle();
    }
    catch (const std::exception& e) {
        throw std::runtime_error(std::string("Deck initialization failed: ") + e.what());
    }
}

void Game::run() {
    while (window.isOpen()) {
        processInput();
        updateGameState();
        renderer->render();
    }
}

void Game::processInput() {
    sf::Event event;
    while (window.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window.close();
        }
        if (event.type == sf::Event::Resized) {
            setupPlayerCardPositions();
        }
        if (event.type == sf::Event::MouseButtonPressed &&
            event.mouseButton.button == sf::Mouse::Left) {
            handleMouseClick({ event.mouseButton.x, event.mouseButton.y });
        }
    }
}

void Game::handleMouseClick(const sf::Vector2i& mousePos) {
    switch (gameState) {
    case GameState::MainMenu:
        if (isStartButtonClicked(mousePos)) {
            startGame();
        }
        break;
    case GameState::TrumpSelection:
        handleTrumpSelection(mousePos);
        break;
    case GameState::FirstDistribution:
        handleFirstDistributionCardSelection(mousePos);
        break;
    case GameState::HvalenkaSelection:
        handleHvalenkaSelection(mousePos);
        break;
    case GameState::RoundInProgress:
        handleCardSelection(mousePos);
        break;
    case GameState::PartyOver:
        if (renderer->isRestartButtonClicked(mousePos)) {
            resetGame();
        }
        break;
    default:
        break;
    }
}

void Game::handleHvalenkaSelection(const sf::Vector2i& mousePos) {
    const std::vector<std::pair<sf::FloatRect, HvalenkaSystem::Type>> buttons = {
        {sf::FloatRect(400, 250, 300, 60), HvalenkaSystem::Type::Siski2},
        {sf::FloatRect(400, 330, 300, 60), HvalenkaSystem::Type::BigSiski4},
        {sf::FloatRect(400, 410, 300, 60), HvalenkaSystem::Type::Standard8}
    };

    for (const auto& [bounds, type] : buttons) {
        if (bounds.contains(static_cast<float>(mousePos.x), static_cast<float>(mousePos.y))) {
            startNewDistribution(type);
            return;
        }
    }
}

void Game::startNewDistribution(HvalenkaSystem::Type type) {
    currentHvalenka = type;

    // Всегда сбрасываем очки текущей раздачи
    currentParty.team1Old = 0;
    currentParty.team2Old = 0;
    currentDistribution = 0;

    // Очищаем карты
    tableCards.clear();
    usedCards.clear();
    for (auto& player : players) {
        player.clearHand();
    }

    deck.shuffle();

    if (isFirstDistribution) {
        prepareFirstDistribution();
    }
    else {
        prepareDistribution(); // Обычная раздача
    }

    // После подготовки раздачи сбрасываем флаг
    isFirstDistribution = false;
}

void Game::startGame() {
    isFirstDistribution = true;
    prepareFirstDistribution();
    gameState = GameState::TrumpSelection;
}

void Game::prepareFirstDistribution() {
    deck.shuffle();
    tableCards.clear();
    usedCards.clear();

    // Раздача по 8 карт каждому
    for (auto& player : players) {
        player.clearHand();
        for (int i = 0; i < 8; ++i) {
            player.addCard(deck.drawCard());
        }
    }

    // Находим игрока с тузом бубей
    bool found = false;
    for (size_t i = 0; i < players.size(); ++i) {
        for (size_t j = 0; j < players[i].handSize(); ++j) {
            const Card& card = players[i].getCardPosition(j).card;
            if (card.getValue() == 14 && card.getSuit() == Suit::Diamonds) {
                hvalenkaPlayerIndex = i;
                currentPlayerIndex = i;
                found = true;
                break;
            }
        }
        if (found) break;
    }

    // Если туз бубей не найден, выбираем случайного игрока
    if (!found) {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        std::uniform_int_distribution<> dist(0, 3);
        hvalenkaPlayerIndex = dist(gen);
        currentPlayerIndex = hvalenkaPlayerIndex;
    }

    gameState = GameState::TrumpSelection;
    setupPlayerCardPositions();
}

void Game::handleTrumpSelection(const sf::Vector2i& mousePos) {
    const std::vector<std::pair<sf::FloatRect, Suit>> trumpButtons = {
        {sf::FloatRect(400, 250, 200, 60), Suit::Hearts},
        {sf::FloatRect(400, 330, 200, 60), Suit::Diamonds},
        {sf::FloatRect(400, 410, 200, 60), Suit::Clubs},
        {sf::FloatRect(400, 490, 200, 60), Suit::Spades}
    };

    for (const auto& [bounds, suit] : trumpButtons) {
        if (bounds.contains(static_cast<float>(mousePos.x),
            static_cast<float>(mousePos.y))) {
            currentTrump = suit;
            gameState = GameState::FirstDistribution;

            // После выбора козыря начинаем игру
            currentPlayerIndex = hvalenkaPlayerIndex; // Ходит игрок с тузом бубей
            setupPlayerCardPositions();
            return;
        }
    }
}

void Game::handleFirstDistributionCardSelection(const sf::Vector2i& mousePos) {
    auto& currentPlayer = players[currentPlayerIndex];

    for (size_t i = 0; i < currentPlayer.handSize(); ++i) {
        const auto& cardPos = currentPlayer.getCardPosition(i);
        sf::Sprite sprite = cardPos.card.getSprite();
        sprite.setPosition(cardPos.position);
        sprite.setRotation(cardPos.rotation);

        if (sprite.getGlobalBounds().contains(
            static_cast<float>(mousePos.x), static_cast<float>(mousePos.y))) {

            if (isValidMove(cardPos.card)) {
                tableCards.push_back(currentPlayer.extractCard(i));

                if (tableCards.size() == 4) {
                    finishFirstDistributionRound();
                }
                else {
                    // В первой раздаче ход передается следующему игроку
                    currentPlayerIndex = (currentPlayerIndex + 1) % 4;
                }
                setupPlayerCardPositions();
                return;
            }
        }
    }
}

void Game::playFirstDistributionCard(Player& player, size_t cardIndex) {
    if (cardIndex >= player.handSize()) return;

    const Card& card = player.getCardPosition(cardIndex).card;

    if (!isValidMove(card, true)) {
        std::cout << "Attempted invalid move!\n";
        return;
    }

    tableCards.push_back(player.extractCard(cardIndex));

    if (tableCards.size() == 4) {
        finishFirstDistributionRound();
    }
    else {
        // В обычных раздачах ход передается следующему игроку
        currentPlayerIndex = (currentPlayerIndex + 1) % 4;
    }
}

void Game::handleFirstDistributionRound() {
    if (tableCards.size() == 4) {
        finishFirstDistributionRound();
    }
}

void Game::finishFirstDistributionRound() {
    const int winnerIndex = determineRoundWinner();
    const int points = calculateRoundPoints();

    if (isTeam1(winnerIndex)) {
        currentParty.team1Old += points;
    }
    else {
        currentParty.team2Old += points;
    }

    usedCards.insert(usedCards.end(),
        std::make_move_iterator(tableCards.begin()),
        std::make_move_iterator(tableCards.end()));
    tableCards.clear();

    if (std::all_of(players.begin(), players.end(),
        [](const Player& p) { return p.handSize() == 0; })) {
        completeFirstDistribution();
    }
    else {
        // В первой раздаче следующий ход делает победитель круга
        currentPlayerIndex = winnerIndex;
        setupPlayerCardPositions();
    }
}

void Game::completeFirstDistribution() {
    // Начисляем очки за первую раздачу
    if (currentParty.team1Old > currentParty.team2Old) {
        currentParty.team1New += 2;
    }
    else if (currentParty.team2Old > currentParty.team1Old) {
        currentParty.team2New += 2;
    }

    // Очищаем карты
    for (auto& card : tableCards) deck.returnCard(std::move(card));
    tableCards.clear();
    for (auto& card : usedCards) deck.returnCard(std::move(card));
    usedCards.clear();
    for (auto& player : players) {
        auto playerCards = player.extractAllCards();
        for (auto& card : playerCards) deck.returnCard(std::move(card));
    }

    // Сбрасываем счетчики раздачи
    currentParty.team1Old = 0;
    currentParty.team2Old = 0;
    currentDistribution = 0;

    // Передаем хваленку следующему игроку
    transferHvalenka();

    // Переходим к выбору хваленки для следующей раздачи
    gameState = GameState::HvalenkaSelection;
    deck.shuffle();
}

void Game::prepareDistribution() {

    tableCards.clear();
    const int cardsToDeal = getCardsPerDistribution();

    for (auto& player : players) {
        player.clearHand();
        for (int i = 0; i < cardsToDeal && !deck.isEmpty(); ++i) {
            player.addCard(deck.drawCard());
        }
    }

    updateTrump();
    gameState = GameState::RoundInProgress;
    currentPlayerIndex = hvalenkaPlayerIndex;
    setupPlayerCardPositions();
}

void Game::playCard(Player& player, size_t cardIndex) {
    if (cardIndex >= player.handSize()) return;

    const Card& card = player.getCardPosition(cardIndex).card;

    // Отладочный вывод перед ходом
    std::cout << "Player " << currentPlayerIndex
        << " (Team " << (isTeam1(currentPlayerIndex) ? "1" : "2") << ")"
        << " plays: " << card.toString() << "\n";

    // Проверяем особую комбинацию 6♣ и Q♣
    if (!tableCards.empty()) {
        bool hasSixClubs = std::any_of(tableCards.begin(), tableCards.end(),
            [](const Card& c) { return c.getValue() == 6 && c.getSuit() == Suit::Clubs; });
        bool hasQueenClubs = std::any_of(tableCards.begin(), tableCards.end(),
            [](const Card& c) { return c.getValue() == 12 && c.getSuit() == Suit::Clubs; });

        if ((card.getValue() == 6 && card.getSuit() == Suit::Clubs && hasQueenClubs) ||
            (card.getValue() == 12 && card.getSuit() == Suit::Clubs && hasSixClubs)) {
            handleSpecialCombination(player, cardIndex);
            return;
        }
    }

    if (!isValidMove(card, true)) {
        std::cout << "Attempted invalid move!\n";
        return;
    }

    tableCards.push_back(player.extractCard(cardIndex));

    if (tableCards.size() == 4) finishRound();
    else currentPlayerIndex = (currentPlayerIndex + 1) % 4;
}

bool Game::isTeam1(int playerIndex) const {
    // Фиксированные команды:
    // Команда 1: игроки 0 и 2 (всегда)
    // Команда 2: игроки 1 и 3 (всегда)
    return playerIndex == 0 || playerIndex == 2;
}

void Game::handleSpecialCombination(Player& player, size_t cardIndex) {
    const Card& playedCard = player.getCardPosition(cardIndex).card;

    // 1. Определяем участников комбинации
    int sixPlayer = -1;
    int queenPlayer = -1;

    // Проверяем карты на столе
    for (size_t i = 0; i < tableCards.size(); ++i) {
        const Card& card = tableCards[i];
        if (card.getValue() == 6 && card.getSuit() == Suit::Clubs) {
            sixPlayer = (hvalenkaPlayerIndex + i) % 4;
        }
        else if (card.getValue() == 12 && card.getSuit() == Suit::Clubs) {
            queenPlayer = (hvalenkaPlayerIndex + i) % 4;
        }
    }

    // Если текущая карта - часть комбинации
    if (playedCard.getValue() == 6 && playedCard.getSuit() == Suit::Clubs) {
        sixPlayer = currentPlayerIndex;
    }
    else if (playedCard.getValue() == 12 && playedCard.getSuit() == Suit::Clubs) {
        queenPlayer = currentPlayerIndex;
    }

    // 2. Проверяем что игроки из разных команд
    if (sixPlayer != -1 && queenPlayer != -1) {
        bool sameTeam = isTeam1(sixPlayer) == isTeam1(queenPlayer);

        if (!sameTeam) {
            // 3. Определяем кто получает очки (игрок с 6♣)
            int pointsReceiver = sixPlayer;

            // 4. Начисляем очки команде
            if (isTeam1(pointsReceiver)) {
                currentParty.team1New += 4;
                std::cout << "Special combo! Team 1 gets 4 points (6♣ + Q♣)\n";
            }
            else {
                currentParty.team2New += 4;
                std::cout << "Special combo! Team 2 gets 4 points (6♣ + Q♣)\n";
            }

            // 5. Сбрасываем карты и начинаем новую раздачу
            resetAfterSpecialCombo();
            return;
        }
    }

    // Если не комбинация - обычный ход
    tableCards.push_back(player.extractCard(cardIndex));
    if (tableCards.size() == 4) finishRound();
    else currentPlayerIndex = (currentPlayerIndex + 1) % 4;
}

void Game::resetAfterSpecialCombo() {
    // 1. Возвращаем все карты в колоду
    for (auto& card : tableCards) deck.returnCard(std::move(card));
    tableCards.clear();

    for (auto& card : usedCards) deck.returnCard(std::move(card));
    usedCards.clear();

    for (auto& player : players) {
        auto playerCards = player.extractAllCards();
        for (auto& card : playerCards) deck.returnCard(std::move(card));
    }

    // 2. Сбрасываем счетчики раздачи
    currentParty.team1Old = 0;
    currentParty.team2Old = 0;
    currentDistribution = 0;

    // 3. Передаем хваленку следующему игроку (как в обычном конце раздачи)
    transferHvalenka();

    // 4. Переходим в состояние выбора хваленки
    gameState = GameState::HvalenkaSelection;
    deck.shuffle();

}

void Game::finishRound() {
    const int winnerIndex = determineRoundWinner();
    const int points = calculateRoundPoints();

    if (winnerIndex % 2 == 0) {
        currentParty.team1Old += points;
    }
    else {
        currentParty.team2Old += points;
    }

    usedCards.insert(usedCards.end(),
        std::make_move_iterator(tableCards.begin()),
        std::make_move_iterator(tableCards.end()));
    tableCards.clear();

    if (std::all_of(players.begin(), players.end(),
        [](const Player& p) { return p.handSize() == 0; })) {

        currentDistribution++;
        if (currentDistribution >= getDistributionsCount()) {
            finishDistribution();
        }
        else {
            prepareDistribution();
        }
    }
    else {
        currentPlayerIndex = hvalenkaPlayerIndex;
        setupPlayerCardPositions();
    }
}

void Game::finishDistribution() {
    // Сохраняем и сбрасываем флаг специальной комбинации
    bool wasSpecial = wasSpecialCombination;
    wasSpecialCombination = false;

    if (!wasSpecial) {
        // Обработка обычного завершения хваленки
        std::cout << "--- The Results of Hwalenka ---\n"
            << "Team 1: " << currentParty.team1Old << " scores\n"
            << "Team 2: " << currentParty.team2Old << " scores\n";

        const bool isDraw60 = (currentParty.team1Old == 60 && currentParty.team2Old == 60);
        const bool team1Wins = currentParty.team1Old > currentParty.team2Old;
        const bool team2Wins = currentParty.team2Old > currentParty.team1Old;

        if (isDraw60) {
            handle60Draw();
        }
        else if (team1Wins) {
            handleTeamWin(0);
        }
        else if (team2Wins) {
            handleTeamWin(1);
        }
    }

    // Общая логика для обоих случаев:
    // 1. Возвращаем все карты в колоду
    for (auto& card : tableCards) deck.returnCard(std::move(card));
    tableCards.clear();

    for (auto& card : usedCards) deck.returnCard(std::move(card));
    usedCards.clear();

    for (auto& player : players) {
        auto playerCards = player.extractAllCards();
        for (auto& card : playerCards) deck.returnCard(std::move(card));
    }

    // 2. Сбрасываем счетчики
    currentParty.team1Old = 0;
    currentParty.team2Old = 0;
    currentDistribution = 0;

    // 3. Определяем следующее состояние
    if (isPartyOver()) {
        gameState = GameState::PartyOver;
        std::cout << "=== THE PARTY IS COMPLETED ===\n"
            << "Team 1: " << currentParty.team1New << " scores\n"
            << "Team 2: " << currentParty.team2New << " scores\n";
    }
    else {
        transferHvalenka();
        gameState = GameState::HvalenkaSelection;
        deck.shuffle();
        std::cout << "The deck is shuffled. Cards: " << deck.size()
            << ". The player's Hwalenka " << hvalenkaPlayerIndex << "\n";
    }
}

void Game::handle60Draw() {
    std::cout << "Draw\n";
    bonusPoints.team1Bonus = 2;
    bonusPoints.team2Bonus = 2;
}

void Game::handleTeamWin(int teamIndex) {
    int points = calculateWinPoints(teamIndex);

    if (teamIndex == 0) {
        currentParty.team1New += points + bonusPoints.team1Bonus;
        std::cout << "Team 1 gets " << points << " points";
        if (bonusPoints.team1Bonus) {
            std::cout << " (including bonus  " << bonusPoints.team1Bonus << " points)";
        }
        std::cout << "\n";
    }
    else {
        currentParty.team2New += points + bonusPoints.team2Bonus;
        std::cout << "Team 2 gets " << points << " points";
        if (bonusPoints.team2Bonus) {
            std::cout << " (including bonus ones " << bonusPoints.team2Bonus << " points)";
        }
        std::cout << "\n";
    }

    resetBonusPoints();
}

int Game::calculateWinPoints(int teamIndex) const {
    const int oldPoints = (teamIndex == 0) ? currentParty.team1Old : currentParty.team2Old;

    if (oldPoints >= 120) return 6;
    if (oldPoints >= 90) return 4;
    return 2;
}

void Game::resetForNewHvalenka() {
    currentParty.team1Old = 0;
    currentParty.team2Old = 0;
    currentDistribution = 0;
    tableCards.clear();
    usedCards.clear();
}

void Game::prepareForHvalenkaSelection() {
    transferHvalenka();
    gameState = GameState::HvalenkaSelection;

    // Полная очистка карт
    tableCards.clear();
    usedCards.clear();
    for (auto& player : players) {
        player.clearHand();
    }

    // Перетасовка колоды
    deck.shuffle();

    // Сброс счетчиков хваленки
    currentParty.team1Old = 0;
    currentParty.team2Old = 0;
    currentDistribution = 0;
}

void Game::resetBonusPoints() {
    bonusPoints.team1Bonus = 0;
    bonusPoints.team2Bonus = 0;
}

void Game::transferHvalenka() {
    hvalenkaPlayerIndex = (hvalenkaPlayerIndex + 1) % 4;
    currentPlayerIndex = hvalenkaPlayerIndex;
}

void Game::resetGame() {
    gameState = GameState::MainMenu;
    currentParty = { 0, 0, 0, 0 };
    hvalenkaPlayerIndex = 0;
    currentPlayerIndex = 0;
    tableCards.clear();
    usedCards.clear();
    deck.shuffle();
    isFirstDistribution = true; // При сбросе игры устанавливаем флаг первой раздачи

    for (auto& player : players) {
        player.clearHand();
    }
}

int Game::calculateRoundPoints() const {
    if (wasSpecialCombination) return 0;

    int points = 0;
    for (const auto& card : tableCards) {
        points += card.getPoints();
    }
    return points;
}

bool Game::isValidMove(const Card& card, bool silent) const {
    if (tableCards.empty()) return true;

    const Card& first = tableCards.front();
    const bool mustFollowTrump = first.isTrump(currentTrump) && playerHasTrump();
    const bool mustFollowSuit = !first.isTrump(currentTrump) &&
        playerHasSuit(first.getSuit()) &&
        first.getSuit() != card.getSuit();

    if (mustFollowTrump && !card.isTrump(currentTrump)) {
        if (!silent) {
            std::cout << "ERROR: Must play trump! First card: "
                << first.toString() << " (Trump rank: "
                << first.getTrumpRank(currentTrump) << ")\n";
        }
        return false;
    }

    if (mustFollowSuit) {
        if (!silent) {
            std::cout << "ERROR: Must follow suit! First card: "
                << first.toString() << ", required: "
                << suitToString(first.getSuit()) << "\n";
        }
        return false;
    }

    return true;
}

bool Game::playerHasAnyTrump() const {
    const auto& hand = players[currentPlayerIndex].getHand();
    return std::any_of(hand.begin(), hand.end(), [this](const auto& c) {
        return c.card.isTrump(currentTrump);
        });
}

bool Game::playerHasPlainCardsOfSuit(Suit suit) const {
    const auto& hand = players[currentPlayerIndex].getHand();
    return std::any_of(hand.begin(), hand.end(), [suit, this](const auto& c) {
        return c.card.getSuit() == suit && !c.card.isTrump(currentTrump);
        });
}

bool Game::playerHasSuit(Suit suit) const {
    const auto& hand = players[currentPlayerIndex].getHand();
    return std::any_of(hand.begin(), hand.end(), [suit, this](const auto& cardPos) {
        const Card& card = cardPos.card;
        return card.getSuit() == suit && !card.isTrump(currentTrump);
        });
}

bool Game::playerHasTrump() const {
    const auto& hand = players[currentPlayerIndex].getHand();
    return std::any_of(hand.begin(), hand.end(), [this](const auto& cardPos) {
        return cardPos.card.isTrump(currentTrump);
        });
}

bool Game::playerHasPlainSuit(Suit suit) const {
    const auto& hand = players[currentPlayerIndex].getHand();
    return std::any_of(hand.begin(), hand.end(), [suit, this](const auto& cardPos) {
        return cardPos.card.getSuit() == suit &&
            cardPos.card.isPlainCard(currentTrump);
        });
}

int Game::getDistributionsCount() const {
    switch (currentHvalenka) {
    case HvalenkaSystem::Type::Siski2: return 4;
    case HvalenkaSystem::Type::BigSiski4: return 2;
    case HvalenkaSystem::Type::Standard8: return 1;
    default: return 1;
    }
}

int Game::getCardsPerDistribution() const {
    switch (currentHvalenka) {
    case HvalenkaSystem::Type::Siski2: return 2;
    case HvalenkaSystem::Type::BigSiski4: return 4;
    case HvalenkaSystem::Type::Standard8: return 8;
    default: return 8;
    }
}

int Game::determineRoundWinner() const {
    if (tableCards.empty()) return -1;

    const Card& firstCard = tableCards.front();
    const bool isTrumpRound = firstCard.isTrump(currentTrump);
    int winnerIndex = 0;
    int bestRank = isTrumpRound ? -100 : -10; // Начальное значение

    for (size_t i = 0; i < tableCards.size(); ++i) {
        const Card& card = tableCards[i];
        int currentRank = -10; // Значение по умолчанию для некозырных

        if (isTrumpRound) {
            if (card.isTrump(currentTrump)) {
                currentRank = card.getTrumpRank(currentTrump);
            }
        }
        else {
            if (card.isTrump(currentTrump)) {
                currentRank = card.getTrumpRank(currentTrump);
            }
            else if (card.getSuit() == firstCard.getSuit()) {
                currentRank = card.getFullRank(currentTrump);
            }
        }

        if (currentRank > bestRank) {
            bestRank = currentRank;
            winnerIndex = i;
        }
    }

    // Подсчёт очков
    int points = 0;
    for (const auto& card : tableCards) {
        points += card.getPoints();
    }

    std::cout << "Winner: " << winnerIndex
        << " (" << (winnerIndex % 2 == 0 ? "TEAM 1" : "TEAM 2") << ")"
        << " | Points: " << points << "\n";

    return (hvalenkaPlayerIndex + winnerIndex) % 4;
}

void Game::updateTrump() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<> dist(0, 3);
    currentTrump = static_cast<Suit>(dist(gen));
}

void Game::setupPlayerCardPositions() {
    const std::array<GameConfig::PlayerConfig, 4> configs = { {
        { GameConfig::PlayerPosition::Bottom, false,
            static_cast<float>(window.getSize().x) / 2.0f,
            static_cast<float>(window.getSize().y) - GameConfig::MARGIN - 100.f },
        { GameConfig::PlayerPosition::Left, true,
            GameConfig::MARGIN + 150.0f,
            static_cast<float>(window.getSize().y) / 2.0f },
        { GameConfig::PlayerPosition::Top, false,
            static_cast<float>(window.getSize().x) / 2.0f,
            GameConfig::MARGIN },
        { GameConfig::PlayerPosition::Right, true,
            static_cast<float>(window.getSize().x) - GameConfig::MARGIN - GameConfig::CARD_HEIGHT * 0.6f,
            static_cast<float>(window.getSize().y) / 2.0f }
    } };

    for (size_t playerIdx = 0; playerIdx < players.size(); ++playerIdx) {
        const auto& cfg = configs[playerIdx];
        auto& player = players[playerIdx];
        const size_t cardCount = player.handSize();

        const float fCardCount = static_cast<float>(cardCount);
        const float verticalSpacing = GameConfig::CARD_HEIGHT - GameConfig::CARD_OVERLAP;
        const float horizontalSpacing = GameConfig::CARD_WIDTH - GameConfig::CARD_OVERLAP;

        for (size_t cardIdx = 0; cardIdx < cardCount; ++cardIdx) {
            float x = cfg.baseX;
            float y = cfg.baseY;
            const float fCardIdx = static_cast<float>(cardIdx);

            if (cfg.vertical) {
                y -= (fCardCount * verticalSpacing) / 2.0f;
                y += fCardIdx * verticalSpacing;
            }
            else {
                x -= (fCardCount * horizontalSpacing) / 2.0f;
                x += fCardIdx * horizontalSpacing;
            }

            // Исправленный вызов - передаем x и y по отдельности
            player.updateCardPosition(cardIdx, x, y, cfg.vertical ? 90.0f : 0.0f);
        }
    }
}

void Game::updateGameState() {
    switch (gameState) {
    case GameState::CardDistribution:
        if (std::all_of(players.begin(), players.end(),
            [](const Player& p) { return p.handSize() > 0; })) {
            gameState = GameState::RoundInProgress;
        }
        break;

    case GameState::RoundInProgress:
        if (deck.isEmpty() &&
            std::all_of(players.begin(), players.end(),
                [](const Player& p) { return p.handSize() == 0; })) {
            finishDistribution();
        }
        break;

    default:
        break;
    }
}

void Game::handleCardSelection(const sf::Vector2i& mousePos) {
    // Проверяем, что сейчас ход текущего активного игрока
    // (в вашем случае вы управляете всеми игроками по очереди)
    auto& currentPlayer = players[currentPlayerIndex];

    for (size_t i = 0; i < currentPlayer.handSize(); ++i) {
        const auto& cardPos = currentPlayer.getCardPosition(i);
        sf::Sprite sprite = cardPos.card.getSprite();
        sprite.setPosition(cardPos.position);
        sprite.setRotation(cardPos.rotation);

        if (sprite.getGlobalBounds().contains(static_cast<float>(mousePos.x),
            static_cast<float>(mousePos.y))) {
            if (isValidMove(cardPos.card)) {
                playCard(currentPlayer, i);
                return;
            }
        }
    }
}

bool Game::isPartyOver() const {
    return currentParty.team1New >= 12 || currentParty.team2New >= 12;
}

bool Game::checkDistributionComplete() const {
    for (const auto& player : players) {
        if (player.handSize() != 0) {
            return false;
        }
    }
    return true;
}
bool Game::isStartButtonClicked(const sf::Vector2i& mousePos) const {
    return startButton.getGlobalBounds().contains(static_cast<sf::Vector2f>(mousePos));
}