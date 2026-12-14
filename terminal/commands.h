#pragma once

#include <string>
#include <unordered_map>

enum class MenuCmd {
    UNKNOWN,
    HELP,
    NEW,
    LOAD,
    START,
    EXIT
};

enum class SessionCmd {
    UNKNOWN,
    HELP,
    PAUSE,
    RESUME,
    STEP,
    SPEED,
    SPAWN,
    FILL,
    KILL,
    INFO,
    FIND,
    LIST,
    CLEAR,
    SAVE,
    LOAD,
    STOP
};

inline MenuCmd parseMenuCmd(const std::string& word) {
    static const std::unordered_map<std::string, MenuCmd> table = {
        {"help", MenuCmd::HELP},
        {"new", MenuCmd::NEW},
        {"load", MenuCmd::LOAD},
        {"start", MenuCmd::START},
        {"exit", MenuCmd::EXIT}
    };
    auto it = table.find(word);
    return (it != table.end()) ? it->second : MenuCmd::UNKNOWN;
}

inline SessionCmd parseSessionCmd(const std::string& word) {
    static const std::unordered_map<std::string, SessionCmd> table = {
        {"help", SessionCmd::HELP},
        {"pause", SessionCmd::PAUSE},
        {"freeze", SessionCmd::PAUSE},
        {"resume", SessionCmd::RESUME},
        {"unfreeze", SessionCmd::RESUME},
        {"step", SessionCmd::STEP},
        {"speed", SessionCmd::SPEED},
        {"spawn", SessionCmd::SPAWN},
        {"fill", SessionCmd::FILL},
        {"kill", SessionCmd::KILL},
        {"info", SessionCmd::INFO},
        {"find", SessionCmd::FIND},
        {"list", SessionCmd::LIST},
        {"clear", SessionCmd::CLEAR},
        {"save", SessionCmd::SAVE},
        {"load", SessionCmd::LOAD},
        {"stop", SessionCmd::STOP},
        {"end", SessionCmd::STOP}
    };
    auto it = table.find(word);
    return (it != table.end()) ? it->second : SessionCmd::UNKNOWN;
}
