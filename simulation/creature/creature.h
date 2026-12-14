#pragma once

#include "../types/color.h"
#include "../types/point.h"
#include "../genome/genome.h"

#include <cstdint>

enum class Order {
    HERBIVORE, // травоядное
    PREDATOR // хищник
};

struct SpeciesConfig {
    uint16_t maxStamina;
    int viewRadius;
};

struct Berry {
    Point pos = {0,0};
    Color color = 0;

    Berry() = default;
    Berry(Point pos, Color color) : pos(pos), color(color) {}
};

class Creature {
public:
    Order order = Order::HERBIVORE;
    Genome genome = Genome(Color(0), Colorset(), Colorset(), Colorset());
    Point pos = {0,0};
    uint16_t stamina = 0;
    Point dir = {1, 0};

    Creature() = default;
    Creature(Order order, const Genome& genome, Point pos, bool isChild = false);

    SpeciesConfig getConfig() const;
    Relation look(Color color) const;
    bool isNear(Point other) const;

    void updateDirTo(Point target, bool away);
    void updateWanderDir();

    bool canEat() const;
    bool canReproduce() const;

    void eat();
    void reproduce();
};
