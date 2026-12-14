#include "simulator.h"

#include <thread>
#include <chrono>
#include <stdexcept>


namespace {
    constexpr int WAIT_DELAY_MS = 50;
    constexpr int MS_PER_SEC = 1000;
}


Simulator::Simulator(size_t width, size_t height)
    : world_(width, height) {}

void Simulator::run() {
    {
        std::lock_guard<std::mutex> lock(simMutex_);
        running_ = true;
    }

    while (true) {
        int delay = WAIT_DELAY_MS;

        {
            std::lock_guard<std::mutex> lock(simMutex_);
            if (!running_) break;
            if (!paused_) {
                delay = tickDelayMs_;
                world_.step();
            }
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(delay));
    }
}

void Simulator::stop() {
    std::lock_guard<std::mutex> lock(simMutex_);
    running_ = false;
}

void Simulator::freeze(bool state) {
    std::lock_guard<std::mutex> lock(simMutex_);
    paused_ = state;
}

bool Simulator::isFrozen() const {
    std::lock_guard<std::mutex> lock(simMutex_);
    return paused_;
}

void Simulator::setTickRate(int ticksPerSec) {
    if (ticksPerSec <= 0) {
        throw std::invalid_argument("Скорость симуляции должна быть больше 0");
    }
    std::lock_guard<std::mutex> lock(simMutex_);
    tickDelayMs_ = MS_PER_SEC / ticksPerSec;
}

void Simulator::singleStep() {
    std::lock_guard<std::mutex> lock(simMutex_);
    world_.step();
}

void Simulator::spawn(const Creature& creature) {
    std::lock_guard<std::mutex> lock(simMutex_);
    world_.spawn(creature);
}

void Simulator::spawn(const Berry& berry) {
    std::lock_guard<std::mutex> lock(simMutex_);
    world_.spawn(berry);
}

void Simulator::kill(size_t ind) {
    std::lock_guard<std::mutex> lock(simMutex_);
    world_.kill(ind);
}

Creature Simulator::get(size_t ind) const {
    std::lock_guard<std::mutex> lock(simMutex_);
    return world_.get(ind);
}

void Simulator::clear() {
    std::lock_guard<std::mutex> lock(simMutex_);
    world_.clear();
}
