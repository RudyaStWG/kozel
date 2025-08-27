#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include <memory>

class Game;

class Renderer {
public:
    explicit Renderer(Game& game);
    ~Renderer() = default;

    void render();
    bool isRestartButtonClicked(const sf::Vector2i& mousePos) const;

private:
    void renderDebugInfo() const;
    void renderMainMenu();
    void renderTrumpSelection();
    void renderPartyInfo() const;
    void renderHvalenkaSelection() const;
    void renderRoundInfo() const;
    void renderTrumpIndicator() const;
    void renderTableCards() const;
    void renderPartyResult() const;
    void renderButton(const sf::FloatRect& bounds, const std::string& text) const;

    static constexpr int PARTY_WIN_SCORE = 12;

    Game& game;
    sf::Font font;
    sf::RectangleShape restartButton;
    sf::Texture backgroundTexture;
    sf::Sprite backgroundSprite;
};