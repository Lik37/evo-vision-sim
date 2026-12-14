#pragma once

#include "simulation/simulator.h"
#include <SFML/Graphics.hpp>
#include <atomic>

class Renderer {
private:
    const Simulator& sim_;
    sf::RenderWindow window_;
    sf::View worldView_;
    std::atomic<bool> doClose_{false};

    sf::Font font_;
    bool fontLoaded_ = false;
    sf::Clock closeHintClock_;
    bool showCloseHint_ = false;
    std::optional<sf::Vector2i> mouseCell_;

    float scale_ = 1.0f;
    bool showGrid_ = false;
    bool isDragging_ = false;
    sf::Vector2i lastMousePos_;

    void updateViewSize_();
    void clampViewCenter_();

    void processEvents_();
    void renderWorld_();
    void renderHud_();

public:
    explicit Renderer(const Simulator& simulator);

    void run();

    void close() { doClose_.store(true); }
};
