#include "Card.h"
#include <algorithm>
#include <stdexcept>

Card::Card(int value, Suit suit, const std::string& texturePath)
    : m_value(value), m_suit(suit) {

    // Проверка допустимости значения карты
    if (value < 6 || value > 14) {
        throw std::invalid_argument("Invalid card value: " + std::to_string(value));
    }

    // Загрузка текстуры
    m_texture = std::make_shared<sf::Texture>();
    if (!m_texture->loadFromFile(texturePath)) {
        throw std::runtime_error("Failed to load card texture: " + texturePath);
    }

    initializeSprite();
}

void Card::initializeSprite() {
    m_sprite = std::make_unique<sf::Sprite>();
    m_sprite->setTexture(*m_texture);
    m_sprite->setScale(0.2f, 0.2f);
}

const sf::Sprite& Card::getSprite() const {
    if (!m_sprite || !m_texture) {
        throw std::runtime_error("Card sprite is not initialized");
    }
    return *m_sprite;
}

sf::Sprite& Card::getSprite() {
    return const_cast<sf::Sprite&>(const_cast<const Card*>(this)->getSprite());
}

void Card::setPosition(float x, float y) {
    if (m_sprite) {
        m_sprite->setPosition(x, y);
    }
}

void Card::setRotation(float angle) {
    if (m_sprite) {
        m_sprite->setRotation(angle);
    }
}

void Card::setScale(float factorX, float factorY) {
    if (m_sprite) {
        m_sprite->setScale(factorX, factorY);
    }
}

bool Card::isPermanentTrump() const {
    // 6 крести - всегда старший постоянный козырь
    if (m_value == 6 && m_suit == Suit::Clubs) {
        return true;
    }
    
    // Остальные постоянные козыри: Q♣, Q♠, Q♥, Q♦, J♣, J♠, J♥, J♦
    return (m_value == 12 || m_value == 11) && 
           (m_suit == Suit::Clubs || m_suit == Suit::Spades || 
            m_suit == Suit::Hearts || m_suit == Suit::Diamonds);
}

int Card::getPermanentTrumpRank() const {
    // Порядок старшинства постоянных козырей (от старшего к младшему)
    static const std::vector<std::pair<int, Suit>> ranks = {
        {6,  Suit::Clubs},     // 0 (старший)
        {12, Suit::Clubs},     // 1
        {12, Suit::Spades},    // 2
        {12, Suit::Hearts},    // 3
        {12, Suit::Diamonds},  // 4
        {11, Suit::Clubs},     // 5
        {11, Suit::Spades},    // 6
        {11, Suit::Hearts},    // 7
        {11, Suit::Diamonds}   // 8 (младший)
    };
    auto it = std::find(ranks.begin(), ranks.end(), std::make_pair(m_value, m_suit));
    return (it != ranks.end()) ? std::distance(ranks.begin(), it) : -1;
}

bool Card::isTemporaryTrump(Suit currentTrump) const {
    // 6 крести не может быть временным козырем
    if (m_value == 6 && m_suit == Suit::Clubs) {
        return false;
    }

    // Временные козыри: A, 10, K, 9, 8, 6 текущей козырной масти
    static const std::vector<int> tempTrumpValues = { 14, 10, 13, 9, 8, 6 };
    return m_suit == currentTrump &&
        std::find(tempTrumpValues.begin(), tempTrumpValues.end(), m_value) != tempTrumpValues.end();
}

bool Card::isTrump(Suit currentTrump) const {
    return isPermanentTrump() || isTemporaryTrump(currentTrump);
}
bool Card::isPlainCard(Suit currentTrump) const {
    return !isTrump(currentTrump); // Все карты, не являющиеся козырями
}

int Card::getTrumpRank(Suit currentTrump) const {
    // 1. Проверяем 6 треф (самый старший)
    if (m_value == 6 && m_suit == Suit::Clubs) return 14;

    // 2. Проверяем дам (Q)
    if (m_value == 12) {
        switch (m_suit) {
        case Suit::Clubs:    return 13;
        case Suit::Spades:   return 12;
        case Suit::Hearts:   return 11;
        case Suit::Diamonds: return 10;
        default: return -1;
        }
    }

    // 3. Проверяем валетов (J)
    if (m_value == 11) {
        switch (m_suit) {
        case Suit::Clubs:    return 9;
        case Suit::Spades:   return 8;
        case Suit::Hearts:   return 7;
        case Suit::Diamonds: return 6;
        default: return -1;
        }
    }

    // 4. Проверяем временные козыри текущей масти
    if (m_suit == currentTrump) {
        switch (m_value) {
        case 14: return 5;  // A
        case 10: return 4; // 10
        case 13: return 3; // K
        case 9:  return 2; // 9
        case 8:  return 1; // 8
        case 6:  return 0; // 6
        default: return -1;
        }
    }

    return -1; // Не козырь
}

int Card::getFullRank(Suit currentTrump) const {
    // 6♣ никогда не попадает сюда - она всегда определяется как козырь в isTrump()
    if (m_suit == Suit::Clubs && m_value == 6) {
        throw std::logic_error("6♣ should always be treated as trump");
    }

    // Отрицательные ранги для некозырных карт (чем ближе к 0 - тем старше)
    switch (m_value) {
    case 14: return -1;  // A
    case 10: return -2;  // 10
    case 13: return -3;  // K
    case 12: return -4;  // Q
    case 11: return -5;  // J
    case 9:  return -6;  // 9
    case 8:  return -7;  // 8
    case 7:  return -8;  // 7 (если есть)
    case 6:  return -9;  // 6
    default: return -10; // Остальные
    }
}

int Card::getPoints() const {
    switch (m_value) {
    case 14: return 11;  // Туз
    case 10: return 10;  // Десятка
    case 13: return 4;   // Король
    case 12: return 3;   // Дама
    case 11: return 2;   // Валет
    default: return 0;   // Остальные (9,8,7,6)
    }
}

bool Card::operator==(const Card& other) const {
    return m_value == other.m_value && m_suit == other.m_suit;
}

std::string Card::toString() const {
    static const std::vector<std::string> valueNames = {
        "", "", "", "", "", "", "6", "7", "8", "9", "10", "J", "Q", "K", "A"
    };
    static const std::vector<std::string> suitNames = {
        "Diamonds", "Hearts", "Spades", "Clubs"
    };
    return valueNames[m_value] + " " + suitNames[static_cast<int>(m_suit)];
}
