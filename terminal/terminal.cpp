#include "terminal.h"
#include "commands.h"

#include <iostream>
#include <sstream>
#include <string>
#include <cstdlib>
#include <stdexcept>
#include <vector>
#include <cmath>

namespace {
    constexpr long long MAX_WORLD_SIDE = 10000;
    constexpr long long MAX_SPAWN_BATCH = 50000;
    constexpr int MAX_STEPS_PER_CALL = 10000;
    constexpr int MAX_TPS = 10000;
    constexpr int MAX_HUE_VAL = 255;

    long long readIntInRange(std::istringstream& iss, long long minVal, long long maxVal, const char* errMsg) {
        long long val = 0;
        if (!(iss >> val) || val < minVal || val > maxVal) {
            throw std::invalid_argument(errMsg);
        }
        return val;
    }

    double readDoubleInRange(std::istringstream& iss, double minVal, double maxVal, const char* errMsg) {
        double val = 0.0;
        if (!(iss >> val) || !std::isfinite(val) || val < minVal || val > maxVal) {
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
    constexpr int MAX_SPAWN_TRY = 8;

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
        std::cout << "\n=== EvoVisionSim === Главное меню ===\n"
                  << "  new <width> <height>  - создать новый пустой мир\n"
                  << "  load <filename>       - загрузить мир из бинарного файла\n"
                  << "  start                 - запустить окно и потоки симуляции\n"
                  << "  help                  - показать эту справку\n"
                  << "  exit                  - выйти из программы\n\n";
    }

    void printSessionHelp() {
        std::cout << "\n=== EvoVisionSim === Команды симуляции ===\n"
                  << "  help                                        - показать эту справку\n"
                  << "  pause / freeze                              - поставить симуляцию на паузу\n"
                  << "  resume / unfreeze                           - продолжить симуляцию\n"
                  << "  step [n]                                    - выполнить 1 (или n) тактов\n"
                  << "  speed <tps>                                 - установить скорость (тиков/сек)\n"
                  << "  spawn <herb|pred|berry> [x|- y|- [hue]]     - добавить сущность\n"
                  << "  spawn <herb|pred> <x|-> <y|-> <hue> <fr> <en> <fd> - сущность с колорсетами\n"
                  << "  fill <herb_cnt> <pred_cnt> <berry_cnt>      - заполнить мир случайно\n"
                  << "  find <x> <y>                                - найти объект по координатам\n"
                  << "  info <ind>                                  - подробная информация по индексу\n"
                  << "  list [n] [herb|pred] [pos] [stamina] [genome|color|friends|enemys|foods]\n"
                  << "                                              - сводка о живих существах\n"
                  << "  kill <ind>                                  - удалить существо по индексу\n"
                  << "  clear                                       - очистить мир\n"
                  << "  save <filename>                             - сохранить мир в бинарный файл\n"
                  << "  stop / end                                  - завершить сессию и вернуться в меню\n\n";
    }


    void printCreatureDetails(size_t ind, const Creature& c) {
        const char* species = (c.order == Order::PREDATOR) ? "Хищник" : "Травоядное";
        std::cout << "Существо [" << ind << "]: " << species
                  << ", pos=(" << c.pos.x << ", " << c.pos.y << ")"
                  << ", stamina=" << c.stamina << "/" << c.getConfig().maxStamina
                  << ", color=" << c.genome.color
                  << ", friends=" << c.genome.friends
                  << ", enemys=" << c.genome.enemys
                  << ", foods=" << c.genome.foods << "\n";
    }



    Colorset parseColorsetArg(const std::string& token) {
        if (token == "-") {
            return Colorset();
        }
        std::vector<std::pair<Color, Color>> areas;
        std::istringstream ss(token);
        std::string part;

        while (std::getline(ss, part, ',')) {
            if (part.empty()) continue;
            size_t dash = part.find('-');
            if (dash == std::string::npos) {
                long long val = std::stoll(part);
                if (val < 0 || val > MAX_HUE_VAL) throw std::invalid_argument("цвет должен быть 0..255");
                Color c(static_cast<uint8_t>(val));
                areas.push_back({c, c});
            } else {
                long long a = std::stoll(part.substr(0, dash));
                long long b = std::stoll(part.substr(dash + 1));
                if (a < 0 || a > MAX_HUE_VAL || b < 0 || b > MAX_HUE_VAL || a > b) {
                    throw std::invalid_argument("некорректный диапазон цвета (ожидается min-max в пределах 0..255)");
                }
                areas.push_back({Color(static_cast<uint8_t>(a)), Color(static_cast<uint8_t>(b))});
            }
        }
        return Colorset(areas);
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
        printCreatureDetails(ind, c);
    }

    void handleSpawn(Simulator& sim, std::istringstream& iss) {
        std::string type;
        if (!(iss >> type)) {
            throw std::invalid_argument("формат: spawn <herb|pred|berry> [<x|-> <y|-> [hue] [friends enemys foods]]");
        }

        std::string xStr, yStr;
        bool randX = true, randY = true;
        long long xVal = 0, yVal = 0;

        if (iss >> xStr) {
            if (xStr != "-") {
                randX = false;
                try {
                    xVal = std::stoll(xStr);
                } catch (...) {
                    throw std::invalid_argument("некорректная координата X");
                }
                if (xVal < 0 || xVal >= static_cast<long long>(sim.getWidth())) {
                    throw std::invalid_argument("координата X вне границ мира");
                }
            }
            if (!(iss >> yStr)) {
                throw std::invalid_argument("укажите обе координаты или '-' (например: spawn herb 10 -)");
            }
            if (yStr != "-") {
                randY = false;
                try {
                    yVal = std::stoll(yStr);
                } catch (...) {
                    throw std::invalid_argument("некорректная координата Y");
                }
                if (yVal < 0 || yVal >= static_cast<long long>(sim.getHeight())) {
                    throw std::invalid_argument("координата Y вне границ мира");
                }
            }
        }

        int hueInput = readOptionalIntInRange(iss, -1, 0, MAX_HUE_VAL, "оттенок hue должен быть от 0 до 255");

        std::string fStr, eStr, fdStr;
        bool hasCustomSets = false;
        Colorset customFriends, customEnemys, customFoods;
        if (iss >> fStr) {
            if (!(iss >> eStr >> fdStr)) {
                throw std::invalid_argument("укажите 3 колорсета: <friends> <enemys> <foods> (или '-' для пустого)");
            }
            customFriends = parseColorsetArg(fStr);
            customEnemys = parseColorsetArg(eStr);
            customFoods = parseColorsetArg(fdStr);
            hasCustomSets = true;
        }

        auto spawnAt = [&](Point pos) {
            if (type == "herb") {
                uint8_t hue = (hueInput >= 0) ? static_cast<uint8_t>(hueInput) : static_cast<uint8_t>(std::rand() % 256);
                Genome gen = hasCustomSets
                    ? Genome(Color(hue), customFriends, customEnemys, customFoods)
                    : (
                        (hueInput >= 0) 
                        ? makeGenomeWithHue(hue, DEFAULT_BERRY_HUE, static_cast<uint8_t>(std::rand() % 256))
                        : makeRandomHerbGenome());
                sim.spawn(Creature(Order::HERBIVORE, gen, pos));
            
            } else if (type == "pred") {
                uint8_t hue = (hueInput >= 0) ? static_cast<uint8_t>(hueInput) : static_cast<uint8_t>(std::rand() % 256);
                Genome gen = hasCustomSets
                    ? Genome(Color(hue), customFriends, customEnemys, customFoods)
                    : (
                        (hueInput >= 0) 
                        ? makeGenomeWithHue(hue, static_cast<uint8_t>(std::rand() % 256), static_cast<uint8_t>(std::rand() % 256))
                        : makeRandomPredGenome());
                sim.spawn(Creature(Order::PREDATOR, gen, pos));

            } else if (type == "berry") {
                if (hasCustomSets) throw std::invalid_argument("у ягоды нет колорсетов");
                uint8_t hue = (hueInput >= 0) ? static_cast<uint8_t>(hueInput) : DEFAULT_BERRY_HUE;
                sim.spawn(Berry(pos, Color(hue)));
            
            } else {
                throw std::invalid_argument("тип должен быть herb, pred или berry");
            }
        };

        int tries = (!randX && !randY) ? 1 : MAX_SPAWN_TRY;
        for (int t = 0; t < tries; ++t) {
            int px = randX ? (std::rand() % static_cast<int>(sim.getWidth())) : static_cast<int>(xVal);
            int py = randY ? (std::rand() % static_cast<int>(sim.getHeight())) : static_cast<int>(yVal);
            Point pos(px, py);
            try {
                spawnAt(pos);
                std::cout << "Добавлен '" << type << "' в (" << px << ", " << py << ").\n";
                return;
            } catch (const std::invalid_argument&) {
                throw;
            } catch (...) {
                if (tries == 1) throw;
            }
        }
        throw std::runtime_error("не удалось найти свободную клетку");
    }

    void handleFind(const Simulator& sim, std::istringstream& iss) {
        long long x = readIntInRange(iss, 0, static_cast<long long>(sim.getWidth()) - 1, "координата X вне границ мира");
        long long y = readIntInRange(iss, 0, static_cast<long long>(sim.getHeight()) - 1, "координата Y вне границ мира");

        Point pos(static_cast<int>(x), static_cast<int>(y));
        PosCell cell = sim.getCell(pos);

        if (cell.type == PosCell::CellType::EMPTY) {
            std::cout << "Клетка (" << x << ", " << y << ") пуста.\n";
        } else if (cell.type == PosCell::CellType::BERRY) {
            Berry b = sim.getBerry(cell.ind);
            std::cout << "Ягода [" << cell.ind << "]: pos=(" << b.pos.x << ", " << b.pos.y
                      << "), color=" << b.color << "\n";
        } else {
            Creature c = sim.get(cell.ind);
            printCreatureDetails(cell.ind, c);
        }
    }

    void handleList(const Simulator& sim, std::istringstream& iss) {
        bool showHerb = true;
        bool showPred = true;
        bool showPos = false;
        bool showStamina = false;
        bool showColor = false;
        bool showFriends = false;
        bool showEnemys = false;
        bool showFoods = false;
        long long limit = -1;

        std::string token;
        while (iss >> token) {
            if (token == "herb") showPred = false;
            else if (token == "pred") showHerb = false;
            else if (token == "pos") showPos = true;
            else if (token == "stamina") showStamina = true;
            else if (token == "color") showColor = true;
            else if (token == "friends") showFriends = true;
            else if (token == "enemys") showEnemys = true;
            else if (token == "foods") showFoods = true;
            else if (token == "genome") {
                showColor = showFriends = showEnemys = showFoods = true;
            } else {
                try {
                    long long n = std::stoll(token);
                    if (n < 0) throw std::invalid_argument("количество N не может быть отрицательным");
                    limit = n;
                } catch (...) {
                    throw std::invalid_argument("неизвестный параметр list: " + token);
                }
            }
        }

        auto creatures = sim.getCreaturesRender();
        auto berries = sim.getBerriesRender();

        size_t totalHerb = 0;
        size_t totalPred = 0;
        long long printed = 0;

        for (size_t ind = 0; ind < creatures.size(); ++ind) {
            if (!creatures.isAlive(ind)) continue;
            const Creature& c = creatures[ind];

            if (c.order == Order::HERBIVORE) totalHerb++;
            else totalPred++;

            if (c.order == Order::HERBIVORE && !showHerb) continue;
            if (c.order == Order::PREDATOR && !showPred) continue;
            if (limit >= 0 && printed >= limit) continue;

            std::cout << "[" << ind << "] " << (c.order == Order::PREDATOR ? "Хищник" : "Травоядное");
            if (showPos) std::cout << " pos=(" << c.pos.x << ", " << c.pos.y << ")";
            if (showStamina) std::cout << " stamina=" << c.stamina << "/" << c.getConfig().maxStamina;
            if (showColor) std::cout << " color=" << c.genome.color;
            if (showFriends) std::cout << " friends=" << c.genome.friends;
            if (showEnemys) std::cout << " enemys=" << c.genome.enemys;
            if (showFoods) std::cout << " foods=" << c.genome.foods;
            std::cout << "\n";
            printed++;
        }

        size_t totalBerries = 0;
        for (size_t ind = 0; ind < berries.size(); ++ind) {
            if (berries.isAlive(ind)) totalBerries++;
        }


        std::cout << "--- Показано: " << printed
                  << " | Всего в мире (такт " << sim.getTicks() << "): "
                  << "травоядных=" << totalHerb
                  << ", хищников=" << totalPred
                  << ", ягод=" << totalBerries << " ---\n";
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
                    double tps = readDoubleInRange(iss, 0.01, MAX_TPS, "скорость должна быть от 0.01 до 10000: speed <tps>");
                    sim.setTickRate(tps);
                    std::cout << "Скорость: " << tps << " тактов/сек.\n";
                    break;
                }



                case SessionCmd::SPAWN:
                    handleSpawn(sim, iss);
                    break;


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

                case SessionCmd::FIND:
                    handleFind(sim, iss);
                    break;

                case SessionCmd::LIST:
                    handleList(sim, iss);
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
