#ifndef PLAYER_H
#define PLAYER_H

#include "Card.h"
#include <SFML/Graphics.hpp>
#include <vector>
#include <algorithm>
#include <stdexcept>

class Player {
public:
    struct CardPosition {
        Card card;
        sf::Vector2f position;
        float rotation;

        // Конструктор перемещения
        CardPosition(Card&& c, sf::Vector2f pos, float rot)
            : card(std::move(c)), position(pos), rotation(rot) {}

        // Запрещаем копирование
        CardPosition(const CardPosition&) = delete;
        CardPosition& operator=(const CardPosition&) = delete;

        // Разрешаем перемещение
        CardPosition(CardPosition&&) = default;
        CardPosition& operator=(CardPosition&&) = default;
    };

    // Добавление карты с перемещением
    void addCard(Card&& card);

    // Извлечение карты с перемещением
    Card extractCard(size_t index);

    std::vector<Card> Player::extractAllCards() {
        std::vector<Card> extractedCards;
        while (!hand.empty()) {
            extractedCards.push_back(extractCard(0)); // Извлекаем карты по одной с начала
        }
        return extractedCards;
    }

    // Удаление карты по индексу
    void removeCard(size_t index);

    // Обновление позиции карты
    void updateCardPosition(size_t index, float x, float y, float rotation);

    // Сортировка карт в руке
    void sortHand(Suit trump);

    // Отрисовка карт
    void render(sf::RenderWindow& window, bool isActive = false, bool isHvalenkaOwner = false) const;

    // Получение позиции карты
    const CardPosition& getCardPosition(size_t index) const;

    // Проверка наличия карты
    bool hasCard(const Card& card) const;

    // Подсчет карт определенной масти
    size_t countCardsOfSuit(Suit suit, Suit trump) const;

    // Очистка руки
    void clearHand() { hand.clear(); }

    // Количество карт в руке
    size_t handSize() const { return hand.size(); }

    // Получение руки (для проверок)
    const std::vector<CardPosition>& getHand() const { return hand; }
    void incrementCardsPlayed() { cardsPlayed++; }
    int getTotalCardsPlayed() const { return cardsPlayed; }
    void resetCardsPlayed() { cardsPlayed = 0; }

private:
    std::vector<CardPosition> hand; // Карты в руке
    int cardsPlayed = 0;
};

#endif // PLAYER_H