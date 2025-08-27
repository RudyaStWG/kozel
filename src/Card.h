#ifndef CARD_H
#define CARD_H

#include <SFML/Graphics.hpp>
#include <memory>
#include <vector>
#include <utility>

enum class Suit {
    Diamonds,  // ♦ Бубны
    Hearts,    // ♥ Червы
    Spades,    // ♠ Пики
    Clubs,     // ♣ Трефы (кресты)
};

class Card {
public:
    Card(int value, Suit suit, const std::string& texturePath);

    // Запрещаем копирование
    Card(const Card&) = delete;
    Card& operator=(const Card&) = delete;

    // Разрешаем перемещение
    Card(Card&&) = default;
    Card& operator=(Card&&) = default;

    // Доступ к спрайту
    const sf::Sprite& getSprite() const;
    sf::Sprite& getSprite();

    // Управление отображением
    void setPosition(float x, float y);
    void setRotation(float angle);
    void setScale(float factorX, float factorY);

    // Проверки козырей
    bool isPermanentTrump() const;
    bool isTemporaryTrump(Suit currentTrump) const;
    bool isTrump(Suit currentTrump) const;
    bool isPlainCard(Suit currentTrump) const;

    // Ранги карт
    int getPermanentTrumpRank() const;
    int getTrumpRank(Suit currentTrump) const;
    int getFullRank(Suit currentTrump) const;

    // Очки карты
    int getPoints() const;

    // Сравнение карт
    bool operator==(const Card& other) const;

    // Текстовое представление
    std::string toString() const;

    // Геттеры
    int getValue() const { return m_value; }
    Suit getSuit() const { return m_suit; }

private:
    void initializeSprite();

    int m_value;
    Suit m_suit;
    std::shared_ptr<sf::Texture> m_texture;
    std::unique_ptr<sf::Sprite> m_sprite;
};

#endif // CARD_H