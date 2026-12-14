#include "world.h"

#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <stdexcept>
#include <array>
#include <fstream>

namespace {
    constexpr double BERRY_SPAWN_CHANCE = 0.0001; // шанс появления ягоды на клетку за такт
    constexpr uint16_t STEP_STAMINA_COST = 1;
    constexpr uint8_t BERRY_HUE = 85;
    constexpr int MAX_SPAWN_ATTEMPTS = 4;
    constexpr int DIRS_CNT = 8;

    const std::array<Point, DIRS_CNT> NEIGHBORS = {{
        {1, 0}, {1, 1}, {0, 1}, {-1, 1},
        {-1, 0}, {-1, -1}, {0, -1}, {1, -1}
    }};

    bool inBounds(Point p, size_t width, size_t height) {
        return p.x >= 0 && p.y >= 0 &&
               static_cast<size_t>(p.x) < width &&
               static_cast<size_t>(p.y) < height;
    }

    size_t toGridInd(Point p, size_t width) {
        return static_cast<size_t>(p.y) * width + static_cast<size_t>(p.x);
    }

    int getDist(Point a, Point b) {
        return std::max(std::abs(a.x - b.x), std::abs(a.y - b.y));
    }

    int relationPriority(Relation rel) {
        switch (rel) {
            case Relation::ENEMY: return 3;
            case Relation::FRIEND: return 2;
            case Relation::FOOD: return 1;
            default: return 0;
        }
    }

}

World::World(size_t width, size_t height)
    : width_(width), height_(height), posGrid_(width * height) {}

bool World::findFreeNeighbor_(Point center, Point& outPos) const {
    int start = std::rand() % DIRS_CNT;
    for (int i = 0; i < DIRS_CNT; ++i) {
        Point p = center + NEIGHBORS[(start + i) % DIRS_CNT];
        if (inBounds(p, width_, height_) && posGrid_[toGridInd(p, width_)].type == PosCell::CellType::EMPTY) {
            outPos = p;
            return true;
        }
    }
    return false;
}

void World::placeCreature_(const Creature& creature) {
    allCreatures_.add(creature);
    posGrid_[toGridInd(creature.pos, width_)] = {PosCell::CellType::CREATURE, 0};
}

void World::killCreature_(size_t ind) {
    posGrid_[toGridInd(allCreatures_[ind].pos, width_)] = {PosCell::CellType::EMPTY, 0};
    allCreatures_.kill(ind);
}

bool World::moveCreature_(size_t ind, Point nextPos) {
    if (!inBounds(nextPos, width_, height_)) return false;
    size_t nextGridInd = toGridInd(nextPos, width_);
    if (posGrid_[nextGridInd].type != PosCell::CellType::EMPTY) return false;

    posGrid_[toGridInd(allCreatures_[ind].pos, width_)] = {PosCell::CellType::EMPTY, 0};
    allCreatures_[ind].pos = nextPos;
    posGrid_[nextGridInd] = {PosCell::CellType::CREATURE, ind};
    return true;
}

void World::placeBerry_(const Berry& berry) {
    allBerries_.add(berry);
    posGrid_[toGridInd(berry.pos, width_)] = {PosCell::CellType::BERRY, 0};
}

void World::killBerry_(size_t ind) {
    posGrid_[toGridInd(allBerries_[ind].pos, width_)] = {PosCell::CellType::EMPTY, 0};
    allBerries_.kill(ind);
}

void World::spawnRandomBerries_() {
    double expected = static_cast<double>(width_ * height_) * BERRY_SPAWN_CHANCE;
    size_t count = static_cast<size_t>(expected);
    if ((static_cast<double>(std::rand()) / RAND_MAX) < (expected - count)) {
        count++;
    }

    for (size_t i = 0; i < count; ++i) {
        for (int a = 0; a < MAX_SPAWN_ATTEMPTS; ++a) {
            Point p(std::rand() % static_cast<int>(width_), std::rand() % static_cast<int>(height_));
            if (posGrid_[toGridInd(p, width_)].type == PosCell::CellType::EMPTY) {
                placeBerry_(Berry(p, Color(BERRY_HUE)));
                break;
            }
        }
    }
}

void World::syncNewObjects_() {
    std::vector<size_t> newCreatures = allCreatures_.applyIndexed();
    for (size_t ind : newCreatures) {
        posGrid_[toGridInd(allCreatures_[ind].pos, width_)] = {PosCell::CellType::CREATURE, ind};
    }

    std::vector<size_t> newBerries = allBerries_.applyIndexed();
    for (size_t ind : newBerries) {
        posGrid_[toGridInd(allBerries_[ind].pos, width_)] = {PosCell::CellType::BERRY, ind};
    }
}

void World::step() {
    size_t cnt = allCreatures_.size();
    needMove_.assign(cnt, false);

    // осмотр области
    for (size_t ind = 0; ind < cnt; ++ind) {
        if (!allCreatures_.isAlive(ind)) continue;

        Creature& cur = allCreatures_[ind];
        SpeciesConfig conf = cur.getConfig();

        int bestPrio = 0;
        int bestDist = conf.viewRadius + 1;
        PosCell targetCell;
        Point targetPos = cur.pos;

        int lx = std::max(0, cur.pos.x - conf.viewRadius);
        int hx = std::min(static_cast<int>(width_) - 1, cur.pos.x + conf.viewRadius);
        int ly = std::max(0, cur.pos.y - conf.viewRadius);
        int hy = std::min(static_cast<int>(height_) - 1, cur.pos.y + conf.viewRadius);

        for (int y = ly; y <= hy; ++y) {
            for (int x = lx; x <= hx; ++x) {
                if (x == cur.pos.x && y == cur.pos.y) continue;

                Point p(x, y);
                PosCell cell = posGrid_[toGridInd(p, width_)];
                if (cell.type == PosCell::CellType::EMPTY) continue;

                Color otherColor(0);
                if (cell.type == PosCell::CellType::BERRY) {
                    if (!allBerries_.isAlive(cell.ind)) continue;
                    otherColor = allBerries_[cell.ind].color;
                } else {
                    if (!allCreatures_.isAlive(cell.ind)) continue;
                    otherColor = allCreatures_[cell.ind].genome.color;
                }

                Relation rel = cur.look(otherColor);
                if (rel == Relation::NOTHING) continue;

                if (rel == Relation::FOOD && !cur.canEat()) continue;

                if (rel == Relation::FRIEND) {
                    if (!cur.canReproduce() || (cell.type == PosCell::CellType::CREATURE && !allCreatures_[cell.ind].canReproduce())) continue;
                }

                int prio = relationPriority(rel);
                int dist = getDist(cur.pos, p);

                if (prio > bestPrio || (prio == bestPrio && dist < bestDist)) {
                    bestPrio = prio;
                    bestDist = dist;
                    targetCell = cell;
                    targetPos = p;
                }
            }
        }

        if (bestPrio == 0) {
            cur.updateWanderDir();
            needMove_[ind] = true;
            continue;
        }

        // контакт
        if (bestDist <= 1 && bestPrio != relationPriority(Relation::ENEMY)) 
        {
            if (bestPrio == relationPriority(Relation::FOOD))
            {
                if (targetCell.type == PosCell::CellType::BERRY && allBerries_.isAlive(targetCell.ind))
                {
                    killBerry_(targetCell.ind);
                    if (cur.order == Order::HERBIVORE) {
                        cur.eat();
                    }
                } 
                else if (targetCell.type == PosCell::CellType::CREATURE && allCreatures_.isAlive(targetCell.ind))
                {
                    if (cur.order == Order::PREDATOR && allCreatures_[targetCell.ind].order == Order::HERBIVORE) {
                        killCreature_(targetCell.ind);
                        cur.eat();
                    }
                }
            } 
            else if (bestPrio == relationPriority(Relation::FRIEND) && targetCell.type == PosCell::CellType::CREATURE) 
            {
                Creature& partner = allCreatures_[targetCell.ind];
                Point childPos;
                if (cur.order == partner.order && cur.canReproduce() && partner.canReproduce() && findFreeNeighbor_(cur.pos, childPos)) 
                {
                    Genome childGenome = mutateGenome(mergeGenomes(cur.genome, partner.genome), Color(4));
                    placeCreature_(Creature(cur.order, childGenome, childPos, true));
                    cur.reproduce();
                    partner.reproduce();
                }
            }
            continue;
        }

        bool away = (bestPrio == relationPriority(Relation::ENEMY));
        cur.updateDirTo(targetPos, away);
        needMove_[ind] = true;
    }

    // перемещение и расход стамины
    for (size_t ind = 0; ind < cnt; ++ind) {
        if (!allCreatures_.isAlive(ind)) continue;

        if (needMove_[ind]) {
            moveCreature_(ind, allCreatures_[ind].pos + allCreatures_[ind].dir);
        }

        if (allCreatures_[ind].stamina <= STEP_STAMINA_COST) {
            killCreature_(ind);
        } else {
            allCreatures_[ind].stamina -= STEP_STAMINA_COST;
        }
    }

    spawnRandomBerries_();
    syncNewObjects_();
    cntTicks_++;
}

void World::clear() {
    allCreatures_.clear();
    allBerries_.clear();
    std::fill(posGrid_.begin(), posGrid_.end(), PosCell{PosCell::CellType::EMPTY, 0});
    cntTicks_ = 0;
}

void World::spawn(const Creature& creature) {
    if (!inBounds(creature.pos, width_, height_)) {
        throw std::out_of_range("Координата существа вне границ мира");
    }
    if (posGrid_[toGridInd(creature.pos, width_)].type != PosCell::CellType::EMPTY) {
        throw std::runtime_error("Клетка уже занята");
    }
    placeCreature_(creature);
    syncNewObjects_();
}

void World::spawn(const Berry& berry) {
    if (!inBounds(berry.pos, width_, height_)) {
        throw std::out_of_range("Координата ягоды вне границ мира");
    }
    if (posGrid_[toGridInd(berry.pos, width_)].type != PosCell::CellType::EMPTY) {
        throw std::runtime_error("Клетка уже занята");
    }
    placeBerry_(berry);
    syncNewObjects_();
}

void World::kill(size_t ind) {
    if (ind >= allCreatures_.size() || !allCreatures_.isAlive(ind)) {
        throw std::out_of_range("Существо с указанным индексом не существует");
    }
    killCreature_(ind);
}

Creature World::get(size_t ind) const {
    if (ind >= allCreatures_.size() || !allCreatures_.isAlive(ind)) {
        throw std::out_of_range("Существо с указанным индексом не существует");
    }
    return allCreatures_[ind];
}

// файлы
void World::saveToFile(const std::string& filename) const {
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("Не удалось открыть файл для записи: " + filename);
    }

    size_t aliveCreatures = allCreatures_.aliveCnt();
    size_t aliveBerries = allBerries_.aliveCnt();

    file.write(reinterpret_cast<const char*>(&width_), sizeof(width_));
    file.write(reinterpret_cast<const char*>(&height_), sizeof(height_));
    file.write(reinterpret_cast<const char*>(&cntTicks_), sizeof(cntTicks_));
    file.write(reinterpret_cast<const char*>(&aliveCreatures), sizeof(aliveCreatures));
    file.write(reinterpret_cast<const char*>(&aliveBerries), sizeof(aliveBerries));

    for (size_t ind = 0; ind < allCreatures_.size(); ++ind) {
        if (allCreatures_.isAlive(ind)) {
            file.write(reinterpret_cast<const char*>(&allCreatures_[ind]), sizeof(Creature));
        }
    }

    for (size_t ind = 0; ind < allBerries_.size(); ++ind) {
        if (allBerries_.isAlive(ind)) {
            file.write(reinterpret_cast<const char*>(&allBerries_[ind]), sizeof(Berry));
        }
    }
}

void World::loadBody(std::ifstream& file) {
    clear();

    size_t ticks = 0;
    size_t creaturesCnt = 0;
    size_t berriesCnt = 0;

    file.read(reinterpret_cast<char*>(&ticks), sizeof(ticks));
    file.read(reinterpret_cast<char*>(&creaturesCnt), sizeof(creaturesCnt));
    file.read(reinterpret_cast<char*>(&berriesCnt), sizeof(berriesCnt));

    if (!file) {
        throw std::runtime_error("Повреждённый заголовок файла сохранения");
    }

    cntTicks_ = ticks;

    for (size_t i = 0; i < creaturesCnt; ++i) {
        Creature c;
        file.read(reinterpret_cast<char*>(&c), sizeof(Creature));
        if (!file) throw std::runtime_error("Ошибка чтения существа из файла");
        placeCreature_(c);
    }

    for (size_t i = 0; i < berriesCnt; ++i) {
        Berry b;
        file.read(reinterpret_cast<char*>(&b), sizeof(Berry));
        if (!file) throw std::runtime_error("Ошибка чтения ягоды из файла");
        placeBerry_(b);
    }

    syncNewObjects_();
}

PosCell World::getCell(Point pos) const {
    if (!inBounds(pos, width_, height_)) {
        throw std::out_of_range("Координата вне границ мира");
    }
    return posGrid_[toGridInd(pos, width_)];
}

Berry World::getBerry(size_t ind) const {
    if (ind >= allBerries_.size() || !allBerries_.isAlive(ind)) {
        throw std::out_of_range("Ягода с указанным индексом не существует");
    }
    return allBerries_[ind];
}

