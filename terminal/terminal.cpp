#include "terminal.h"
#include "commands.h"

#include <iostream>
#include <sstream>
#include <string>
#include <cstdlib>
#include <stdexcept>

namespace {
    constexpr long long MAX_WORLD_SIDE = 10000;
    constexpr long long MAX_SPAWN_BATCH = 50000;
    constexpr int MAX_STEPS_PER_CALL = 10000;
    constexpr int MAX_TPS = 5000;
    constexpr int MAX_HUE_VAL = 255;

    long long readIntInRange(std::istringstream& iss, long long minVal, long long maxVal, const char* errMsg) {
        long long val = 0;
        if (!(iss >> val) || val < minVal || val > maxVal) {
            throw std::invalid_argument(errMsg);
        }
        return val;
    }

    int readOptionalIntInRange(std::istringstream& iss, int defaultVal, int minVal, int maxVal, const char* errMsg) {
        long long val = 0;
        if (!(iss >> val)) {
            if (iss.eof()) return defaultVal;
            throw std::invalid_argument(errMsg);
        }
        if (val < minVal || val > maxVal) {
            throw std::invalid_argument(errMsg);
        }
        return static_cast<int>(val);
    }

    constexpr uint8_t DEFAULT_BERRY_HUE = 85;
    constexpr uint8_t VIEW_RANGE = 25;
    constexpr int MAX_SPAWN_TRY = 4;

    Genome makeGenomeWithHue(uint8_t selfHue, uint8_t foodHue, uint8_t enemyHue) {
        Colorset friends({{Color(selfHue), Color(selfHue)}});
        Colorset foods({{Color(foodHue), Color(foodHue)}});
        Colorset enemys({{Color(enemyHue), Color(enemyHue)}});
        return Genome(Color(selfHue), friends, enemys, foods);
    }

    Genome makeRandomHerbGenome() {
        uint8_t selfHue = static_cast<uint8_t>(std::rand() % (MAX_HUE_VAL + 1));
        uint8_t enemyHue = static_cast<uint8_t>(std::rand() % (MAX_HUE_VAL + 1));
        return makeGenomeWithHue(selfHue, DEFAULT_BERRY_HUE, enemyHue);
    }

    Genome makeRandomPredGenome() {
        uint8_t selfHue = static_cast<uint8_t>(std::rand() % (MAX_HUE_VAL + 1));
        uint8_t foodHue = static_cast<uint8_t>(std::rand() % (MAX_HUE_VAL + 1));
        uint8_t enemyHue = static_cast<uint8_t>(std::rand() % (MAX_HUE_VAL + 1));
        return makeGenomeWithHue(selfHue, foodHue, enemyHue);
    }


    void printMenuHelp() {
        std::cout << "\n=== EvoVisionSim: Главное меню ===\n"
                  << "  new <width> <height>  - создать новый пустой мир\n"
                  << "  load <filename>       - загрузить мир из бинарного файла\n"
                  << "  start                 - запустить окно и потоки симуляции\n"
                  << "  help                  - показать эту справку\n"
                  << "  exit                  - выйти из программы\n\n";
    }

    void printSessionHelp() {
        std::cout << "\n=== Команды симуляции ===\n"
                  << "  help                                   - показать эту справку\n"
                  << "  pause / freeze                         - поставить симуляцию на паузу\n"
                  << "  resume / unfreeze                      - продолжить симуляцию\n"
                  << "  step [n]                               - выполнить 1 (или n) тактов\n"
                  << "  speed <tps>                            - установить скорость (тиков/сек)\n"
                  << "  spawn herb <x> <y> [hue]               - добавить травоядное\n"
                  << "  spawn pred <x> <y> [hue]               - добавить хищника\n"
                  << "  spawn berry <x> <y> [hue]              - добавить ягоду\n"
                  << "  fill <herb_cnt> <pred_cnt> <berry_cnt> - заполнить мир случайно\n"
                  << "  kill <ind>                             - удалить существо по индексу\n"
                  << "  info <ind>                             - информация о существе по индексу\n"
                  << "  clear                                  - очистить мир\n"
                  << "  save <filename>                        - сохранить мир в файл\n"
                  << "  load <filename>                        - (недоступно во время сессии)\n"
                  << "  stop / end                             - завершить сессию и вернуться в меню\n\n";
    }

    void handleFill(Simulator& sim, std::istringstream& iss) {
        size_t hCnt = static_cast<size_t>(readIntInRange(iss, 0, MAX_SPAWN_BATCH, "количество травоядных должно быть от 0 до 50000"));
        size_t pCnt = static_cast<size_t>(readIntInRange(iss, 0, MAX_SPAWN_BATCH, "количество хищников должно быть от 0 до 50000"));
        size_t bCnt = static_cast<size_t>(readIntInRange(iss, 0, MAX_SPAWN_BATCH, "количество ягод должно быть от 0 до 50000"));

        size_t w = sim.getWidth(), h = sim.getHeight();

         for (size_t i = 0; i < bCnt; ++i) {
            for (int t = 0; t < MAX_SPAWN_TRY; ++t) {
                try {
                    sim.spawn(Berry(Point(std::rand() % w, std::rand() % h), Color(DEFAULT_BERRY_HUE)));
                    break;
                } catch (...) {}
            }
        }
        for (size_t i = 0; i < hCnt; ++i) {
            for (int t = 0; t < MAX_SPAWN_TRY; ++t) {
                try {
                    sim.spawn(Creature(Order::HERBIVORE, makeRandomHerbGenome(), Point(std::rand() % w, std::rand() % h)));
                    break;
                } catch (...) {}
            }
        }
        for (size_t i = 0; i < pCnt; ++i) {
            for (int t = 0; t < MAX_SPAWN_TRY; ++t) {
                try {
                    sim.spawn(Creature(Order::PREDATOR, makeRandomPredGenome(), Point(std::rand() % w, std::rand() % h)));
                    break;
                } catch (...) {}
            }
        }
        std::cout << "Случайное заполнение выполнено.\n";
    }

    void handleInfo(const Simulator& sim, std::istringstream& iss) {
        size_t ind = static_cast<size_t>(readIntInRange(iss, 0, MAX_WORLD_SIDE * MAX_WORLD_SIDE, "некорректный индекс существа: info <ind>"));
        
        Creature c = sim.get(ind);
        const char* species = (c.order == Order::PREDATOR) ? "Хищник" : "Травоядное";
        int hueVal = static_cast<int>(c.genome.color.getHue());

        std::cout << "Существо [" << ind << "]: " << species
                  << ", pos=(" << c.pos.x << ", " << c.pos.y << ")"
                  << ", stamina=" << c.stamina << "/" << c.getConfig().maxStamina
                  << ", hue=" << hueVal << "\n";
    }

}

std::unique_ptr<Simulator> Terminal::runMainMenu() {
    std::unique_ptr<Simulator> sim = nullptr;
    printMenuHelp();

    std::string line;
    while (true) {
        std::cout << "menu> ";
        if (!std::getline(std::cin, line)) return nullptr;

        std::istringstream iss(line);
        std::string word;
        if (!(iss >> word)) continue;

        try {
            switch (parseMenuCmd(word)) {
                case MenuCmd::HELP:
                    printMenuHelp();
                    break;
                case MenuCmd::NEW: {
                    long long w = readIntInRange(iss, 1, MAX_WORLD_SIDE, "ширина должна быть от 1 до 10000: new <width> <height>");
                    long long h = readIntInRange(iss, 1, MAX_WORLD_SIDE, "высота должна быть от 1 до 10000: new <width> <height>");
                    sim = std::make_unique<Simulator>(static_cast<size_t>(w), static_cast<size_t>(h));
                    std::cout << "Создан новый мир " << w << "x" << h << ". Введите 'start' для запуска.\n";
                    break;
                }
                case MenuCmd::LOAD: {
                    std::string filename;
                    if (!(iss >> filename)) throw std::invalid_argument("формат: load <filename>");
                    sim = std::make_unique<Simulator>(filename);
                    std::cout << "Мир загружен из '" << filename << "' (такт " << sim->getTicks() << "). Введите 'start' для запуска.\n";
                    break;
                }
                case MenuCmd::START:
                    if (!sim) throw std::runtime_error("сначала выполните 'new <w> <h>' или 'load <file>'");
                    return sim;
                case MenuCmd::EXIT:
                    return nullptr;
                default:
                    std::cout << "Неизвестная команда. Введите 'help'.\n";
                    break;
            }
        } catch (const std::exception& e) {
            std::cout << "Ошибка: " << e.what() << "\n";
        }
    }
}

void Terminal::runSession(Simulator& sim, Renderer& renderer) {
    std::cout << "\nСессия запущена на паузе (такт: " << sim.getTicks() << ").\n";
    printSessionHelp();

    std::string line;
    while (true) {
        std::cout << "sim> ";
        if (!std::getline(std::cin, line)) {
            sim.stop();
            renderer.close();
            break;
        }

        std::istringstream iss(line);
        std::string word;
        if (!(iss >> word)) continue;

        try {
            switch (parseSessionCmd(word)) {
                case SessionCmd::HELP:
                    printSessionHelp();
                    break;
                
                case SessionCmd::PAUSE:
                    sim.freeze(true);
                    std::cout << "Пауза (такт " << sim.getTicks() << ").\n";
                    break;
                
                case SessionCmd::RESUME:
                    sim.freeze(false);
                    std::cout << "Симуляция запущена.\n";
                    break;
                
                case SessionCmd::STEP: {
                    int steps = readOptionalIntInRange(iss, 1, 1, MAX_STEPS_PER_CALL, "шагов должно быть от 1 до 10000: step [n]");
                    sim.freeze(true);
                    for (int i = 0; i < steps; ++i) sim.singleStep();
                    std::cout << "Выполнено шагов: " << steps << " (такт: " << sim.getTicks() << ").\n";
                    break;
                }

                case SessionCmd::SPEED: {
                    int tps = static_cast<int>(readIntInRange(iss, 1, MAX_TPS, "скорость должна быть от 1 до 1000: speed <tps>"));
                    sim.setTickRate(tps);
                    std::cout << "Скорость: " << tps << " тактов/сек.\n";
                }

                case SessionCmd::SPAWN: {
                    std::string type;
                    if (!(iss >> type)) {
                        throw std::invalid_argument("формат: spawn <herb|pred|berry> <x> <y> [hue]");
                    }
                    long long x = readIntInRange(iss, 0, static_cast<long long>(sim.getWidth()) - 1, "координата X вне границ мира");
                    long long y = readIntInRange(iss, 0, static_cast<long long>(sim.getHeight()) - 1, "координата Y вне границ мира");
                    int hueInput = readOptionalIntInRange(iss, -1, 0, MAX_HUE_VAL, "оттенок hue должен быть от 0 до 255");

                    Point pos(static_cast<int>(x), static_cast<int>(y));
                    if (type == "herb") {
                        Genome gen = (hueInput >= 0)
                            ? makeGenomeWithHue(static_cast<uint8_t>(hueInput), DEFAULT_BERRY_HUE, static_cast<uint8_t>(std::rand() % 256))
                            : makeRandomHerbGenome();
                        sim.spawn(Creature(Order::HERBIVORE, gen, Point(x, y)));
                    } else if (type == "pred") {
                        Genome gen = (hueInput >= 0)
                            ? makeGenomeWithHue(static_cast<uint8_t>(hueInput), static_cast<uint8_t>(std::rand() % 256), static_cast<uint8_t>(std::rand() % 256))
                            : makeRandomPredGenome();
                        sim.spawn(Creature(Order::PREDATOR, gen, Point(x, y)));
                    } else if (type == "berry") {
                        uint8_t hue = (hueInput >= 0) ? static_cast<uint8_t>(hueInput) : DEFAULT_BERRY_HUE;
                        sim.spawn(Berry(Point(x, y), Color(hue)));
                    } else {
                        throw std::invalid_argument("тип должен быть herb, pred или berry");
                    }

                    std::cout << "Добавлен '" << type << "' в (" << x << ", " << y << ").\n";
                    break;
                }

                case SessionCmd::FILL:
                    handleFill(sim, iss);
                    break;

                case SessionCmd::KILL: {
                    long long ind = readIntInRange(iss, 0, MAX_WORLD_SIDE * MAX_WORLD_SIDE, "некорректный индекс существа: kill <ind>");
                    sim.kill(static_cast<size_t>(ind));
                    std::cout << "Существо [" << ind << "] удалено.\n";
                    break;
                }

                case SessionCmd::INFO:
                    handleInfo(sim, iss);
                    break;

                case SessionCmd::CLEAR:
                    sim.clear();
                    std::cout << "Мир очищен.\n";
                    break;

                case SessionCmd::SAVE: {
                    std::string filename;
                    if (!(iss >> filename)) throw std::invalid_argument("формат: save <filename>");
                    sim.save(filename);
                    std::cout << "Мир сохранён в '" << filename << "'.\n";
                    break;
                }

                case SessionCmd::LOAD:
                    std::cout << "Загрузка недоступна во время сессии. Сначала введите 'stop'.\n";
                    break;

                case SessionCmd::STOP: {
                    std::cout << "Все несохранённые данные будут утеряны. Завершить сессию? [y/n]: ";
                    std::string confirm;
                    if (std::getline(std::cin, confirm) && (confirm == "y" || confirm == "Y")) {
                        sim.stop();
                        renderer.close();
                        return;
                    }
                    std::cout << "Выход отменён.\n";
                    break;
                }

                case SessionCmd::UNKNOWN:
                    std::cout << "Неизвестная команда. Введите 'help'.\n";
                    break;
            }
        } catch (const std::exception& e) {
            std::cout << "Ошибка: " << e.what() << "\n";
        }
    }
}
