#include "renderer.h"

#include <algorithm>
#include <optional>
#include <cstddef>
#include <cmath>

namespace {
    constexpr unsigned int INIT_WIN_W = 1000;
    constexpr unsigned int INIT_WIN_H = 800;
    constexpr unsigned int TARGET_FPS = 100; // 60
    constexpr float CELL_SIZE = 16.0f;
    constexpr float SCALE_STEP = 1.15f;

    const sf::Color BG_OUTER_COLOR = sf::Color::Black;
    const sf::Color FIELD_BG_COLOR = sf::Color(0x30, 0x30, 0x30); // #303030
    const sf::Color FIELD_BORDER_COLOR = sf::Color(90, 90, 90); // #5A5A5A
    const sf::Color GRID_COLOR = sf::Color(255, 220, 0, 55); // #FFDC0037
    const sf::Color PREDATOR_MARK_COLOR = sf::Color::Black; // White

    constexpr unsigned int HUD_FONT_SIZE = 30;
    constexpr unsigned int HINT_FONT_SIZE = 32;
    constexpr float HUD_MARGIN_X = 16.0f;
    constexpr float HUD_MARGIN_Y = 14.0f;
    constexpr float HINT_TOP_MARGIN = 20.0f;
    constexpr float HINT_DURATION_SEC = 3.0f;
    const sf::Color HUD_TEXT_COLOR = sf::Color::White;


    void appendQuad(sf::VertexArray& va, float x, float y, float w, float h, sf::Color color) {
        sf::Vector2f p0(x, y);
        sf::Vector2f p1(x + w, y);
        sf::Vector2f p2(x + w, y + h);
        sf::Vector2f p3(x, y + h);

        va.append({p0, color});
        va.append({p1, color});
        va.append({p2, color});

        va.append({p0, color});
        va.append({p2, color});
        va.append({p3, color});
    }

    void appendRhomb(sf::VertexArray& va, float x, float y, float w, float h, sf::Color color) {
        sf::Vector2f p0(x + w/2, y);
        sf::Vector2f p1(x + w, y + h/2);
        sf::Vector2f p2(x + w/2, y + h);
        sf::Vector2f p3(x, y + h/2);

        va.append({p0, color});
        va.append({p1, color});
        va.append({p2, color});

        va.append({p0, color});
        va.append({p2, color});
        va.append({p3, color});
    }
}

Renderer::Renderer(const Simulator& sim) 
    : sim_(sim)
    , window_(sf::VideoMode({INIT_WIN_W, INIT_WIN_H}), sf::String(U"EvoVisionSim - Симуляция эволюции")) {
    window_.setFramerateLimit(TARGET_FPS);

    float worldW = static_cast<float>(sim_.getWidth()) * CELL_SIZE;
    float worldH = static_cast<float>(sim_.getHeight()) * CELL_SIZE;

    float fitX = worldW / static_cast<float>(INIT_WIN_W);
    float fitY = worldH / static_cast<float>(INIT_WIN_H);
    scale_ = std::max(fitX, fitY) * 1.1f;

    fontLoaded_ = font_.openFromFile("assets/font.ttf");

    worldView_.setCenter({worldW * 0.5f, worldH * 0.5f});
    updateViewSize_();
}

void Renderer::updateViewSize_() {
    sf::Vector2u winSize = window_.getSize();
    if (winSize.x == 0 || winSize.y == 0) return;

    float winW = static_cast<float>(winSize.x);
    float winH = static_cast<float>(winSize.y);
    float worldW = static_cast<float>(sim_.getWidth()) * CELL_SIZE;
    float worldH = static_cast<float>(sim_.getHeight()) * CELL_SIZE;

    float minScale = CELL_SIZE / std::min(winW, winH);
    float maxScale = std::max((2.0f * worldW) / winW, (2.0f * worldH) / winH);
    if (maxScale < minScale) maxScale = minScale;

    scale_ = std::clamp(scale_, minScale, maxScale);
    worldView_.setSize({winW * scale_, winH * scale_});
    clampViewCenter_();
}

void Renderer::clampViewCenter_() {
    float worldW = static_cast<float>(sim_.getWidth()) * CELL_SIZE;
    float worldH = static_cast<float>(sim_.getHeight()) * CELL_SIZE;

    sf::Vector2f center = worldView_.getCenter();
    center.x = std::clamp(center.x, 0.0f, worldW);
    center.y = std::clamp(center.y, 0.0f, worldH);
    worldView_.setCenter(center);
}

void Renderer::processEvents_() {
    if (doClose_.load()) {
        window_.close();
        return;
    }

    while (const std::optional event = window_.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            if (event->is<sf::Event::Closed>()) {
                showCloseHint_ = true;
                closeHintClock_.restart();
            }
        } else if (event->is<sf::Event::Resized>()) {
            updateViewSize_();
        } else if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
            if (wheel->wheel == sf::Mouse::Wheel::Vertical) {
                if (wheel->delta > 0) scale_ /= SCALE_STEP;
                else if (wheel->delta < 0) scale_ *= SCALE_STEP;
                updateViewSize_();
            }
        } else if (const auto* btn = event->getIf<sf::Event::MouseButtonPressed>()) {
            if (btn->button == sf::Mouse::Button::Left) {
                isDragging_ = true;
                lastMousePos_ = btn->position;
            }
        } else if (const auto* btn = event->getIf<sf::Event::MouseButtonReleased>()) {
            if (btn->button == sf::Mouse::Button::Left) {
                isDragging_ = false;
            }
        } else if (const auto* move = event->getIf<sf::Event::MouseMoved>()) {
            if (isDragging_) {
                sf::Vector2f oldWorld = window_.mapPixelToCoords(lastMousePos_, worldView_);
                sf::Vector2f newWorld = window_.mapPixelToCoords(move->position, worldView_);
                worldView_.move(oldWorld - newWorld);
                clampViewCenter_();
                lastMousePos_ = move->position;
            }
            sf::Vector2f worldPos = window_.mapPixelToCoords(move->position, worldView_);
            int cx = static_cast<int>(std::floor(worldPos.x / CELL_SIZE));
            int cy = static_cast<int>(std::floor(worldPos.y / CELL_SIZE));
            if (cx >= 0 && cx < static_cast<int>(sim_.getWidth()) &&
                cy >= 0 && cy < static_cast<int>(sim_.getHeight())) {
                mouseCell_ = sf::Vector2i{cx, cy};
            } else {
                mouseCell_.reset();
            }

        } else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::G) {
                showGrid_ = !showGrid_;
            }
        }
    }
}

void Renderer::renderWorld_() {
    window_.setView(worldView_);

    float worldW = static_cast<float>(sim_.getWidth()) * CELL_SIZE;
    float worldH = static_cast<float>(sim_.getHeight()) * CELL_SIZE;

    // фон поля
    sf::RectangleShape fieldBg({worldW, worldH});
    fieldBg.setPosition({0.0f, 0.0f});
    fieldBg.setFillColor(FIELD_BG_COLOR);
    fieldBg.setOutlineThickness(1.0f);
    fieldBg.setOutlineColor(FIELD_BORDER_COLOR);
    window_.draw(fieldBg);

    sf::VertexArray figures(sf::PrimitiveType::Triangles);

    // ягоды (маленькие)
    {
        auto berries = sim_.getBerriesRender();
        const float pad = CELL_SIZE * 0.3f;
        const float sz = CELL_SIZE * 0.4f;

        for (size_t ind = 0; ind < berries.size(); ++ind) {
            if (!berries.isAlive(ind)) continue;
            const Berry& b = berries[ind];
            auto rgb = b.color.toRGB();
            appendQuad(figures, b.pos.x * CELL_SIZE + pad, b.pos.y * CELL_SIZE + pad, sz, sz, sf::Color(rgb[0], rgb[1], rgb[2]));
        }
    }

    // существа (хищники с сердцевиной)
    {
        auto creatures = sim_.getCreaturesRender();
        const float pad = 0.0f;
        const float sz = CELL_SIZE - 0.0f;

        for (size_t ind = 0; ind < creatures.size(); ++ind) {
            if (!creatures.isAlive(ind)) continue;
            const Creature& c = creatures[ind];
            auto rgb = c.genome.color.toRGB();
            float x = c.pos.x * CELL_SIZE + pad;
            float y = c.pos.y * CELL_SIZE + pad;

            if (c.order == Order::PREDATOR) {
                appendRhomb(figures, x, y, sz, sz, sf::Color(rgb[0], rgb[1], rgb[2]));
                // float markPad = CELL_SIZE * 0.15f;
                // float markSz = CELL_SIZE * 0.7f;
                // appendQuad(figures, c.pos.x * CELL_SIZE + markPad, c.pos.y * CELL_SIZE + markPad, markSz, markSz, PREDATOR_MARK_COLOR);
            } else {
                appendQuad(figures, x, y, sz, sz, sf::Color(rgb[0], rgb[1], rgb[2]));
            }
        }
    }

    window_.draw(figures);

    // сетка на G
    if (showGrid_) {
        sf::VertexArray gridLines(sf::PrimitiveType::Lines);
        for (size_t x = 0; x <= sim_.getWidth(); ++x) {
            float px = static_cast<float>(x) * CELL_SIZE;
            gridLines.append({{px, 0.0f}, GRID_COLOR});
            gridLines.append({{px, worldH}, GRID_COLOR});
        }
        for (size_t y = 0; y <= sim_.getHeight(); ++y) {
            float py = static_cast<float>(y) * CELL_SIZE;
            gridLines.append({{0.0f, py}, GRID_COLOR});
            gridLines.append({{worldW, py}, GRID_COLOR});
        }
        window_.draw(gridLines);
    }
}

void Renderer::renderHud_() {
    if (!fontLoaded_) return;

    sf::Vector2u winSize = window_.getSize();
    if (winSize.x == 0 || winSize.y == 0) return;

    float winW = static_cast<float>(winSize.x);
    float winH = static_cast<float>(winSize.y);

    sf::View uiView(sf::FloatRect({0.0f, 0.0f}, {winW, winH}));
    window_.setView(uiView);

    std::string ticksStr = "Такт: " + std::to_string(sim_.getTicks());
    if (sim_.isFrozen()) ticksStr += " [ПАУЗА]";

    sf::Text ticksText(font_, sf::String::fromUtf8(ticksStr.begin(), ticksStr.end()), HUD_FONT_SIZE);
    ticksText.setFillColor(HUD_TEXT_COLOR);
    sf::FloatRect tb = ticksText.getLocalBounds();
    ticksText.setPosition({HUD_MARGIN_X - tb.position.x, winH - HUD_MARGIN_Y - tb.size.y - tb.position.y});
    window_.draw(ticksText);

    if (mouseCell_) {
        std::string cellStr = "(" + std::to_string(mouseCell_->x) + ", " + std::to_string(mouseCell_->y) + ")";
        sf::Text cellText(font_, sf::String::fromUtf8(cellStr.begin(), cellStr.end()), HUD_FONT_SIZE);
        cellText.setFillColor(HUD_TEXT_COLOR);
        sf::FloatRect cb = cellText.getLocalBounds();
        cellText.setPosition({winW - HUD_MARGIN_X - cb.size.x - cb.position.x, winH - HUD_MARGIN_Y - cb.size.y - cb.position.y});
        window_.draw(cellText);
    }

    if (showCloseHint_) {
        if (closeHintClock_.getElapsedTime().asSeconds() > HINT_DURATION_SEC) {
            showCloseHint_ = false;
        } else {
            std::string hintStr = "Для выхода введите 'stop' в терминале";
            sf::Text hintText(font_, sf::String::fromUtf8(hintStr.begin(), hintStr.end()), HINT_FONT_SIZE);
            hintText.setFillColor(HUD_TEXT_COLOR);
            sf::FloatRect hb = hintText.getLocalBounds();
            hintText.setPosition({(winW - hb.size.x) * 0.5f - hb.position.x, HINT_TOP_MARGIN - hb.position.y});
            window_.draw(hintText);
        }
    }
}



void Renderer::run() {
    while (window_.isOpen()) {
        processEvents_();
        window_.clear(BG_OUTER_COLOR);
        renderWorld_();
        renderHud_();
        window_.display();
    }
}
