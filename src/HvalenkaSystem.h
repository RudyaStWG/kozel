#pragma once
#include <vector>
#include <string>
#include <stdexcept>
#include "Card.h"
#include "Deck.h"

class HvalenkaSystem {
public:
    enum class Type {
        Siski2,
        BigSiski4,
        Standard8
    };

    static std::vector<Card> dealCards(Type type, Deck& deck);
    static std::string getName(Type type);
    static int getRoundsCount(Type type);
    static int getCardsPerDistribution(Type type);
    static int getTotalCards(Type type);
    static bool isValidType(Type type);

private:
    HvalenkaSystem() = delete;
};