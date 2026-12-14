#pragma once

#include "simulation/simulator.h"
#include "graphics/renderer.h"
#include <memory>

class Terminal {
public:
    static std::unique_ptr<Simulator> runMainMenu();

    static void runSession(Simulator& sim, Renderer& renderer);
};
