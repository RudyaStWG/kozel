#include "HvalenkaSystem.h"

std::vector<Card> HvalenkaSystem::dealCards(Type type, Deck& deck) {
    if (!isValidType(type)) {
        throw std::invalid_argument("Invalid hvalenka type");
    }

    const int cardsToDeal = getCardsPerDistribution(type);
    std::vector<Card> cards;
    cards.reserve(cardsToDeal);

    for (int i = 0; i < cardsToDeal; ++i) {
        if (deck.isEmpty()) {
            throw std::runtime_error("Not enough cards in deck");
        }
        cards.push_back(deck.drawCard());
    }

    return cards;
}

std::string HvalenkaSystem::getName(Type type) {
    switch (type) {
    case Type::Siski2: return "Siski (2 cards)";
    case Type::BigSiski4: return "Big Siski (4 cards)";
    case Type::Standard8: return "Standard (8 cards)";
    default: throw std::invalid_argument("Invalid hvalenka type");
    }
}

int HvalenkaSystem::getRoundsCount(Type type) {
    switch (type) {
    case Type::Siski2: return 4;
    case Type::BigSiski4: return 2;
    case Type::Standard8: return 1;
    default: throw std::invalid_argument("Invalid hvalenka type");
    }
}

int HvalenkaSystem::getCardsPerDistribution(Type type) {
    switch (type) {
    case Type::Siski2: return 2;
    case Type::BigSiski4: return 4;
    case Type::Standard8: return 8;
    default: throw std::invalid_argument("Invalid hvalenka type");
    }
}

int HvalenkaSystem::getTotalCards(Type type) {
    return getCardsPerDistribution(type) * getRoundsCount(type);
}

bool HvalenkaSystem::isValidType(Type type) {
    return type == Type::Siski2 || type == Type::BigSiski4 || type == Type::Standard8;
}