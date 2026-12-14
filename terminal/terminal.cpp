#include "terminal.h"
#include "commands.h"

#include <iostream>
#include <sstream>
#include <string>
#include <cstdlib>
#include <stdexcept>

namespace {
    constexpr uint8_t DEFAULT_HERB_HUE = 170;
    constexpr uint8_t DEFAULT_PRED_HUE = 0;
    constexpr uint8_t DEFAULT_BERRY_HUE = 85;
    constexpr uint8_t VIEW_RANGE = 20;
    constexpr int MAX_SPAWN_TRY = 30;

    Genome makeDefaultGenome(uint8_t selfHue, uint8_t foodHue, uint8_t enemyHue) {
        Colorset friends({{Color(selfHue - VIEW_RANGE), Color(selfHue + VIEW_RANGE)}});
        Colorset foods({{Color(foodHue - VIEW_RANGE), Color(foodHue + VIEW_RANGE)}});
        Colorset enemys({{Color(enemyHue - VIEW_RANGE), Color(enemyHue + VIEW_RANGE)}});
        return Genome(Color(selfHue), friends, enemys, foods);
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
        size_t hCnt = 0, pCnt = 0, bCnt = 0;
        if (!(iss >> hCnt >> pCnt >> bCnt)) {
            throw std::invalid_argument("формат: fill <herb_cnt> <pred_cnt> <berry_cnt>");
        }
        size_t w = sim.getWidth(), h = sim.getHeight();
        Genome herbGen = makeDefaultGenome(DEFAULT_HERB_HUE, DEFAULT_BERRY_HUE, DEFAULT_PRED_HUE);
        Genome predGen = makeDefaultGenome(DEFAULT_PRED_HUE, DEFAULT_HERB_HUE, 128);

        for (size_t i = 0; i < bCnt; ++i) {
            for (int t = 0; t < MAX_SPAWN_TRY; ++t) {
                try { sim.spawn(Berry(Point(std::rand() % w, std::rand() % h), Color(DEFAULT_BERRY_HUE))); break; } catch (...) {}
            }
        }
        for (size_t i = 0; i < hCnt; ++i) {
            for (int t = 0; t < MAX_SPAWN_TRY; ++t) {
                try { sim.spawn(Creature(Order::HERBIVORE, herbGen, Point(std::rand() % w, std::rand() % h))); break; } catch (...) {}
            }
        }
        for (size_t i = 0; i < pCnt; ++i) {
            for (int t = 0; t < MAX_SPAWN_TRY; ++t) {
                try { sim.spawn(Creature(Order::PREDATOR, predGen, Point(std::rand() % w, std::rand() % h))); break; } catch (...) {}
            }
        }
        std::cout << "Случайное заполнение выполнено.\n";
    }

    void handleInfo(const Simulator& sim, std::istringstream& iss) {
        size_t ind = 0;
        if (!(iss >> ind)) {
            throw std::invalid_argument("формат: info <ind>");
        }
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
                    size_t w = 0, h = 0;
                    if (!(iss >> w >> h) || w == 0 || h == 0) {
                        throw std::invalid_argument("формат: new <width> <height>");
                    }
                    sim = std::make_unique<Simulator>(w, h);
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
                    int steps = 1;
                    if (iss >> steps && steps <= 0) throw std::invalid_argument("количество шагов должно быть > 0");
                    sim.freeze(true);
                    for (int i = 0; i < steps; ++i) sim.singleStep();
                    std::cout << "Выполнено шагов: " << steps << " (такт: " << sim.getTicks() << ").\n";
                    break;
                }
                case SessionCmd::SPEED: {
                    int tps = 0;
                    if (!(iss >> tps) || tps <= 0) throw std::invalid_argument("формат: speed <tps>");
                    sim.setTickRate(tps);
                    std::cout << "Скорость: " << tps << " тактов/сек.\n";
                    break;
                }
                case SessionCmd::SPAWN: {
                    std::string type;
                    int x = 0, y = 0, hueInput = -1;
                    if (!(iss >> type >> x >> y)) throw std::invalid_argument("формат: spawn <herb|pred|berry> <x> <y> [hue]");
                    iss >> hueInput;

                    if (type == "herb") {
                        uint8_t hue = (hueInput >= 0) ? static_cast<uint8_t>(hueInput) : DEFAULT_HERB_HUE;
                        sim.spawn(Creature(Order::HERBIVORE, makeDefaultGenome(hue, DEFAULT_BERRY_HUE, DEFAULT_PRED_HUE), Point(x, y)));
                    } else if (type == "pred") {
                        uint8_t hue = (hueInput >= 0) ? static_cast<uint8_t>(hueInput) : DEFAULT_PRED_HUE;
                        sim.spawn(Creature(Order::PREDATOR, makeDefaultGenome(hue, DEFAULT_HERB_HUE, 128), Point(x, y)));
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
                    size_t ind = 0;
                    if (!(iss >> ind)) throw std::invalid_argument("формат: kill <ind>");
                    sim.kill(ind);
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
