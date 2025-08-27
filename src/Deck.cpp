#include "Deck.h"
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <random>
#include <algorithm>

namespace fs = std::filesystem;

void Deck::initialize(const std::string& cardsPath) {
    cards.clear();

    // Нормализация пути
    std::string path = cardsPath;
    std::replace(path.begin(), path.end(), '\\', '/');
    if (path.back() != '/') path += '/';

    // Проверка директории
    if (!fs::exists(path)) {
        throw std::runtime_error("Cards directory not found at: " + fs::absolute(path).string());
    }

    for (int suit = 0; suit < 4; ++suit) {
        for (int value = 6; value <= 14; ++value) {
            if (value == 7) continue; // Пропускаем семерки

            std::string imagePath = path + std::to_string(suit) + "_" + std::to_string(value) + ".png";
            cards.emplace_back(value, static_cast<Suit>(suit), imagePath);
        }
    }
}

void Deck::shuffle() {
    if (cards.empty()) return;
    
    static std::random_device rd;
    static std::mt19937 g(rd());
    std::shuffle(cards.begin(), cards.end(), g);
}

Card Deck::drawCard() {
    if (isEmpty()) {
        throw std::out_of_range("Deck is empty");
    }

    // Прямое перемещение с гарантией одного перемещения
    Card card(std::move(cards.back()));
    cards.pop_back();
    return card;
}

bool Deck::isEmpty() const {
    return cards.empty();
}

size_t Deck::size() const {
    return cards.size();
}