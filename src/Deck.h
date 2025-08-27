// Deck.h
#ifndef DECK_H
#define DECK_H

#include <vector>
#include "Card.h"

constexpr int CARDS_IN_DECK = 32;

class Deck {
public:
    void initialize(const std::string& cardsPath);
    void shuffle();
    Card drawCard();
    bool isEmpty() const;
    size_t size() const;

    template<typename Predicate>
    void removeIf(Predicate pred) {
        cards.erase(std::remove_if(cards.begin(), cards.end(), pred), cards.end());
    }
    void returnCard(Card&& card) {
        if (cards.size() >= CARDS_IN_DECK) {
            throw std::runtime_error("");
        }
        cards.push_back(std::move(card));
    }

private:
    std::vector<Card> cards;
};

#endif // DECK_H