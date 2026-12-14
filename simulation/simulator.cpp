#include "simulator.h"

#include <thread>
#include <chrono>
#include <stdexcept>
#include <utility>


namespace {
    constexpr int WAIT_DELAY_US = 50000;
    constexpr double US_PER_SEC = 1000000.0;

    std::pair<size_t, size_t> readWorldHeader(std::ifstream& file, const std::string& filename) {
        if (!file.is_open()) {
            throw std::runtime_error("Не удалось открыть файл: " + filename);
        }
        size_t w = 0;
        size_t h = 0;
        file.read(reinterpret_cast<char*>(&w), sizeof(w));
        file.read(reinterpret_cast<char*>(&h), sizeof(h));
        if (!file || w == 0 || h == 0) {
            throw std::runtime_error("Некорректные размеры мира в файле");
        }
        return {w, h};
    }
}

Simulator::Simulator(const std::string& filename)
    : Simulator(std::ifstream(filename, std::ios::binary), filename) {}

Simulator::Simulator(std::ifstream&& file, const std::string& filename)
    : Simulator(readWorldHeader(file, filename), file) {}

Simulator::Simulator(std::pair<size_t, size_t> dims, std::ifstream& file)
    : world_(dims.first, dims.second) {
    world_.loadBody(file);
}


Simulator::Simulator(size_t width, size_t height)
    : world_(width, height) {}

void Simulator::run() {
    {
        std::lock_guard<std::mutex> lock(simMutex_);
        running_ = true;
    }

    while (true) {
        int delay = WAIT_DELAY_US;

        {
            std::lock_guard<std::mutex> lock(simMutex_);
            if (!running_) break;
            if (!paused_) {
                delay = tickDelayUs_;
                world_.step();
            }
        }

        std::this_thread::sleep_for(std::chrono::microseconds(delay));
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

void Simulator::setTickRate(double ticksPerSec) {
    if (ticksPerSec <= 0.0 || ticksPerSec > 10000.0) {
        throw std::invalid_argument("Скорость симуляции должна быть от 0.1 до 10000");
    }
    std::lock_guard<std::mutex> lock(simMutex_);
    tickDelayUs_ = std::max(50, static_cast<int>(US_PER_SEC / ticksPerSec));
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

void Simulator::save(const std::string& filename) const {
    std::lock_guard<std::mutex> lock(simMutex_);
    world_.saveToFile(filename);
}

PosCell Simulator::getCell(Point pos) const {
    std::lock_guard<std::mutex> lock(simMutex_);
    return world_.getCell(pos);
}

Berry Simulator::getBerry(size_t ind) const {
    std::lock_guard<std::mutex> lock(simMutex_);
    return world_.getBerry(ind);
}

