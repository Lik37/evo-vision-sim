#pragma once

#include "color.h"
#include "genome.h"
#include "math.h"

#include <cstdint>

/* enum class Order {
    HERBIVORE, // хищник
    PREDATOR // жертва
}; */

enum class MovePattern {
    IGNORE,
    NEAR,
    AWAY
};

struct Creature
{
    uint16_t id;
    Genome genome;
    
    Point pos;

    uint16_t stamina;

    Pattern look(Color color);
};


struct Predator : Creature // хищник
{
    MovePattern getMovePattern(Pattern pattern);
};


struct Herbivore : Creature // травоядное
{
    MovePattern getMovePattern(Pattern pattern);
};
