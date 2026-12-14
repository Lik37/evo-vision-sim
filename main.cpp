#include "simulation/simulator.h"
#include "graphics/renderer.h"

#include <thread>
#include <cstdlib>
#include <ctime>

namespace {
    // конфигурация мира
    constexpr size_t WORLD_W = 80;
    constexpr size_t WORLD_H = 60;
    constexpr int TICKS_PER_SEC = 5;

    // конфигурация начального спавна
    constexpr size_t INIT_HERB_CNT = 45;
    constexpr size_t INIT_PRED_CNT = 8;
    constexpr size_t INIT_BERRY_CNT = 60;

    // конфигурация стартовых цветов и разброса восприятия
    constexpr uint8_t HERB_HUE = 170;
    constexpr uint8_t PRED_HUE = 0;
    constexpr uint8_t BERRY_HUE = 85;
    constexpr uint8_t VIEW_RANGE = 20;
    constexpr int MAX_TRY = 30;

    Genome makeGenome(uint8_t selfHue, uint8_t foodHue, uint8_t enemyHue) {
        Colorset friends({{Color(selfHue - VIEW_RANGE), Color(selfHue + VIEW_RANGE)}});
        Colorset foods({{Color(foodHue - VIEW_RANGE), Color(foodHue + VIEW_RANGE)}});
        Colorset enemys({{Color(enemyHue - VIEW_RANGE), Color(enemyHue + VIEW_RANGE)}});
        return Genome(Color(selfHue), friends, enemys, foods);
    }
}

int main() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    Simulator sim(WORLD_W, WORLD_H);
    sim.setTickRate(TICKS_PER_SEC);

    for (size_t i = 0; i < INIT_BERRY_CNT; ++i) {
        for (int t = 0; t < MAX_TRY; ++t) {
            try {
                sim.spawn(Berry(Point(std::rand() % WORLD_W, std::rand() % WORLD_H), Color(BERRY_HUE)));
                break;
            } catch (...) {}
        }
    }

    Genome herbGenome = makeGenome(HERB_HUE, BERRY_HUE, PRED_HUE);
    for (size_t i = 0; i < INIT_HERB_CNT; ++i) {
        for (int t = 0; t < MAX_TRY; ++t) {
            try {
                sim.spawn(Creature(Order::HERBIVORE, herbGenome, Point(std::rand() % WORLD_W, std::rand() % WORLD_H)));
                break;
            } catch (...) {}
        }
    }

    Genome predGenome = makeGenome(PRED_HUE, HERB_HUE, 255);
    for (size_t i = 0; i < INIT_PRED_CNT; ++i) {
        for (int t = 0; t < MAX_TRY; ++t) {
            try {
                sim.spawn(Creature(Order::PREDATOR, predGenome, Point(std::rand() % WORLD_W, std::rand() % WORLD_H)));
                break;
            } catch (...) {}
        }
    }

    std::thread simThread(&Simulator::run, &sim);

    Renderer renderer(sim);
    renderer.run();

    sim.stop();
    simThread.join();

    return 0;
}
