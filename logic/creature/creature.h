#pragma once

#include "../types/color.h"
#include "../types/point.h"
#include "../genome/genome.h"

#include <cstdint>

enum class Order {
    HERBIVORE, // хищник
    PREDATOR // жертва
};

enum class MovePattern {
    IGNORE,
    NEAR,
    AWAY
};

template <Order>
class Creature
{
public:
    // uint16_t ind;
    Genome genome;
    
    Point pos;

    uint16_t stamina;

    Relation look(Color color);
};


// class Predator : Creature // хищник
// {
// public:
//     MovePattern getMovePattern(Pattern pattern);
// };


// class Herbivore : Creature // травоядное
// {
// public:
//     MovePattern getMovePattern(Pattern pattern);
// };
