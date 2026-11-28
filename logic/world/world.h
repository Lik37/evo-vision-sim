#pragma once

#include "grid.h"

#include <cstddef>
#include <vector>


class World {
public:
    size_t sizeX, sizeY;
    
    std::vector<std::vector<std::vector<>>> grid;

    template <typename CreatureType>
    void add<CreatureType>( )
};
