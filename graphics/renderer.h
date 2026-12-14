#pragma once

#include "simulation/simulator.h"
#include <SFML/Graphics.hpp>

class Renderer {
private:
    const Simulator& sim_;
    sf::RenderWindow window_;
    sf::View worldView_;

    float scale_ = 1.0f;
    bool showGrid_ = false;
    bool isDragging_ = false;
    sf::Vector2i lastMousePos_;

    void updateViewSize_();
    void clampViewCenter_();

    void processEvents_();
    void renderWorld_();

public:
    explicit Renderer(const Simulator& simulator);

    void run();
};
