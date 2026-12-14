#include "creature.h"

#include <cstdlib>
#include <cmath>
#include <array>

namespace {
    constexpr int DIRS_CNT = 8;
    constexpr int PERCENT_MAX = 100;
    constexpr int WANDER_CHANGE_CHANCE = 15;

    constexpr SpeciesConfig HERBIVORE_CFG = {150, 5};
    constexpr SpeciesConfig PREDATOR_CFG = {300, 5};

    constexpr int EAT_THRESHOLD_NUM = 3;
    constexpr int EAT_THRESHOLD_DEN = 4;
    constexpr int BREED_THRESHOLD_DEN = 2;

    const std::array<Point, DIRS_CNT> DIRS = {{
        {1, 0}, {1, 1}, {0, 1}, {-1, 1},
        {-1, 0}, {-1, -1}, {0, -1}, {1, -1}
    }};

    int dirToInd(Point d) {
        for (int i = 0; i < DIRS_CNT; ++i) {
            if (DIRS[i] == d) return i;
        }
        return 0;
    }

    int sign(int v) {
        return (v > 0) - (v < 0);
    }
}

Creature::Creature(Order order, const Genome& genome, Point pos)
    : order(order), genome(genome), pos(pos), dir(DIRS[std::rand() % DIRS_CNT]) {
    stamina = getConfig().maxStamina;
}

SpeciesConfig Creature::getConfig() const {
    return (order == Order::PREDATOR) ? PREDATOR_CFG : HERBIVORE_CFG;
}

Relation Creature::look(Color color) const {
    return genome.getRelation(color);
}

bool Creature::isNear(Point other) const {
    return std::abs(pos.x - other.x) <= 1 && std::abs(pos.y - other.y) <= 1;
}

void Creature::updateDirTo(Point target, bool away) {
    int dx = sign(target.x - pos.x);
    int dy = sign(target.y - pos.y);
    if (away) {
        dx = -dx;
        dy = -dy;
    }
    dir = Point(dx, dy);
}

void Creature::updateWanderDir() {
    if ((std::rand() % PERCENT_MAX) < WANDER_CHANGE_CHANCE) {
        dir = DIRS[std::rand() % DIRS_CNT];
    } else {
        dir = DIRS[dirToInd(dir)];
    }
}

bool Creature::canEat() const {
    return stamina < (getConfig().maxStamina * EAT_THRESHOLD_NUM) / EAT_THRESHOLD_DEN;
}

bool Creature::canReproduce() const {
    return stamina > getConfig().maxStamina / BREED_THRESHOLD_DEN;
}

void Creature::eat() {
    stamina = std::min<uint16_t>(getConfig().maxStamina, stamina + getConfig().maxStamina / 2);
}

void Creature::reproduce() {
    stamina -= getConfig().maxStamina / 2;;
}
