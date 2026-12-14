#pragma once

#include "world/world.h"
#include <mutex>
#include <cstddef>
#include <fstream>

class Simulator {
private:
    World world_;
    bool running_ = false;
    bool paused_ = false;
    int tickDelayUs_ = 50000; // задержка между тактами (20 тиков/сек по умолчанию)

    mutable std::mutex simMutex_;

    Simulator(std::ifstream&& file, const std::string& filename);
    Simulator(std::pair<size_t, size_t> dims, std::ifstream& file);

public:
    Simulator(size_t width, size_t height);
    explicit Simulator(const std::string& filename);

    // цикл потока симуляции
    void run();
    // остановка симуляции
    void stop();

    // управление скоростью
    void freeze(bool state);
    bool isFrozen() const;
    void setTickRate(double ticksPerSec);
    void singleStep();

    // потокобезопасные команды изменения мира
    void spawn(const Creature& creature);
    void spawn(const Berry& berry);
    void kill(size_t ind);
    Creature get(size_t ind) const;
    void clear();
    PosCell getCell(Point pos) const;
    Berry getBerry(size_t ind) const;


    // для рендера
    size_t getWidth() const { return world_.getWidth(); }
    size_t getHeight() const { return world_.getHeight(); }
    size_t getTicks() const { return world_.getTicks(); }

    CreaturePool<Creature>::RenderGuard getCreaturesRender() const {
        return world_.getCreaturesRender();
    }

    CreaturePool<Berry>::RenderGuard getBerriesRender() const {
        return world_.getBerriesRender();
    }

    void save(const std::string& filename) const;
};
