#include "simulation/simulator.h"
#include "graphics/renderer.h"

#include <thread>
#include <cstdlib>
#include <ctime>

namespace {
    // конфигурация мира
    constexpr size_t WORLD_W = 400;
    constexpr size_t WORLD_H = 300;
    constexpr int TICKS_PER_SEC = 100; // 20

    // конфигурация начального спавна
    constexpr size_t INIT_HERB_CNT = 100;
    constexpr size_t INIT_PRED_CNT = 40;
    constexpr size_t INIT_BERRY_CNT = 20;

    // конфигурация стартовых цветов и разброса восприятия
    constexpr uint8_t HERB_HUE = 170;
    constexpr uint8_t PRED_HUE = 0;
    constexpr uint8_t BERRY_HUE = 85;
    constexpr int MAX_TRY = 5;

    Genome makeGenome(uint8_t selfHue, uint8_t foodHue, uint8_t enemyHue) {
        Colorset friends({{Color(selfHue), Color(selfHue)}});
        Colorset enemys({{Color(enemyHue), Color(enemyHue)}});
        Colorset foods({{Color(foodHue), Color(foodHue)}});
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

    Genome herbGenome = Genome(Color(HERB_HUE)
                               , Colorset({{HERB_HUE, HERB_HUE+3}})
                               , Colorset({{PRED_HUE+5, PRED_HUE+5}})
                               , Colorset({{BERRY_HUE,BERRY_HUE}}));
    for (size_t i = 0; i < INIT_HERB_CNT; ++i) {
        for (int t = 0; t < MAX_TRY; ++t) {
            try {
                sim.spawn(Creature(Order::HERBIVORE, herbGenome, Point(std::rand() % WORLD_W, std::rand() % WORLD_H)));
                break;
            } catch (...) {}
        }
    }

    Genome predGenome = Genome(Color(PRED_HUE)
                               , Colorset({{PRED_HUE, PRED_HUE}})
                               , Colorset({{250, 250}})
                               , Colorset({{HERB_HUE-5,HERB_HUE+5}}));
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
