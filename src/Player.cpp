#include "Player.h"
#include <algorithm>
#include <stdexcept>
#include <utility>

void Player::addCard(Card&& card) {
    hand.emplace_back(std::move(card), sf::Vector2f(0, 0), 0.f);
}

Card Player::extractCard(size_t index) {
    if (index >= hand.size()) {
        throw std::out_of_range("Player::extractCard(): Invalid index");
    }

    Card extracted = std::move(hand[index].card);
    hand.erase(hand.begin() + index);
    return extracted;
}

void Player::removeCard(size_t index) {
    if (index >= hand.size()) {
        throw std::out_of_range("Player::removeCard(): Invalid index");
    }
    hand.erase(hand.begin() + index);
}

void Player::updateCardPosition(size_t index, float x, float y, float rotation) {
    if (index >= hand.size()) {
        throw std::out_of_range("Player::updateCardPosition(): Invalid index");
    }
    hand[index].position = sf::Vector2f(x, y);
    hand[index].rotation = rotation;
}

void Player::sortHand(Suit trump) {
    std::sort(hand.begin(), hand.end(),
        [trump](const CardPosition& a, const CardPosition& b) {
            const bool aIsTrump = a.card.isTrump(trump);
            const bool bIsTrump = b.card.isTrump(trump);

            if (aIsTrump != bIsTrump) return aIsTrump;
            if (aIsTrump) return a.card.getTrumpRank(trump) > b.card.getTrumpRank(trump);
            if (a.card.getSuit() != b.card.getSuit()) return a.card.getSuit() < b.card.getSuit();
            return a.card.getValue() > b.card.getValue();
        });
}

void Player::render(sf::RenderWindow& window, bool isActive, bool isHvalenkaOwner) const {
    sf::Color highlightColor = sf::Color::White;

    if (isHvalenkaOwner) {
        highlightColor = sf::Color(255, 255, 150); // Желтоватый для хваленки
    }
    if (isActive) {
        highlightColor = sf::Color(200, 255, 200); // Зеленоватый для активного игрока
    }

    for (const auto& cp : hand) {
        sf::Sprite sprite = cp.card.getSprite();
        sprite.setPosition(cp.position);
        sprite.setRotation(cp.rotation);
        sprite.setColor(highlightColor);
        window.draw(sprite);
    }
}

const Player::CardPosition& Player::getCardPosition(size_t index) const {
    if (index >= hand.size()) {
        throw std::out_of_range("Player::getCardPosition(): Invalid index");
    }
    return hand[index];
}

bool Player::hasCard(const Card& card) const {
    return std::any_of(hand.begin(), hand.end(),
        [&card](const CardPosition& cp) {
            return cp.card == card;
        });
}

size_t Player::countCardsOfSuit(Suit suit, Suit trump) const {
    return std::count_if(hand.begin(), hand.end(),
        [suit, trump](const CardPosition& cp) {
            return cp.card.getSuit() == suit && !cp.card.isTrump(trump);
        });
}