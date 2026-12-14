#pragma once

#include "../types/point.h"
#include "../types/creature-pool.h"
#include "../creature/creature.h"

#include <vector>
#include <cstddef>
#include <cstdint>

struct PosCell {
    enum class CellType : uint8_t {
        EMPTY,
        CREATURE,
        BERRY
    };
    CellType type = CellType::EMPTY;
    size_t ind = 0;
};

class World {
private:
    const size_t width_;
    const size_t height_;
    size_t cntTicks_ = 0;

    CreaturePool<Creature> allCreatures_;
    CreaturePool<Berry> allBerries_;
    std::vector<PosCell> posGrid_;
    std::vector<bool> needMove_;

    bool findFreeNeighbor_(Point center, Point& outPos) const;

    void placeCreature_(const Creature& creature);
    void killCreature_(size_t ind);
    bool moveCreature_(size_t ind, Point nextPos);

    void placeBerry_(const Berry& berry);
    void killBerry_(size_t ind);
    void spawnRandomBerries_();

    void syncNewObjects_();

public:
    World(size_t width, size_t height);

    void step();
    void clear();

    void spawn(const Creature& creature);
    void spawn(const Berry& berry);
    void kill(size_t ind);
    Creature get(size_t ind) const;

    size_t getWidth() const { return width_; }
    size_t getHeight() const { return height_; }
    size_t getTicks() const { return cntTicks_; }
    
    PosCell getCell(Point pos) const;
    Berry getBerry(size_t ind) const;

    CreaturePool<Creature>::RenderGuard getCreaturesRender() const {
        return allCreatures_.getRenderGuard();
    }

    CreaturePool<Berry>::RenderGuard getBerriesRender() const {
        return allBerries_.getRenderGuard();
    }

    void saveToFile(const std::string& filename) const;
    void loadBody(std::ifstream& file);
};
