#include "simulation/simulator.h"
#include "graphics/renderer.h"
#include "terminal/terminal.h"

#include <thread>
#include <cstdlib>
#include <ctime>
#include <iostream>

int main() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    while (true) {
        auto sim = Terminal::runMainMenu();
        if (!sim) {
            std::cout << "\nВыход из программы.\n";
            break;
        }

        sim->freeze(true);

        Renderer renderer(*sim);
        std::thread simThread(&Simulator::run, sim.get());
        std::thread termThread(&Terminal::runSession, std::ref(*sim), std::ref(renderer));

        renderer.run();

        sim->stop();
        if (simThread.joinable()) simThread.join();
        if (termThread.joinable()) termThread.join();
    }

    return 0;
}
