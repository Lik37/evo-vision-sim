#include "creature.h"

#include "color.h"
#include "genome.h"


// базовое существо
Pattern Creature::look(Color color) {
    return genome.getPattern(color);
}

// хищник
MovePattern Predator::getMovePattern(Pattern pattern) {
    switch(pattern)
    {
    case Pattern::ENEMY:
        return MovePattern::NEAR;

    case Pattern::FRIEND:
        return MovePattern::NEAR;

    case Pattern::NONE:
        return MovePattern::IGNORE;
    }
}

// травоядное
MovePattern Herbivore::getMovePattern(Pattern pattern) {
    switch(pattern)
    {
    case Pattern::ENEMY:
        return MovePattern::AWAY;

    case Pattern::FRIEND:
        return MovePattern::NEAR;
        
    case Pattern::NONE:
        return MovePattern::IGNORE;
    }
}
