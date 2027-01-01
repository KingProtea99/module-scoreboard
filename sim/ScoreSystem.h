#pragma once

#include "scoreboard/sim/Score.h"

#include "mealkit/core/Composition.h"

#include <string>
#include <string_view>
#include <vector>

// The registered system (sim/ScoreSystem.cpp, docs/index.md "Designer surface"): its stats and awards are the project's
// assets/score/*.score files
namespace scoreboard {

// What the files hold. View code reads it with runner.fileData<scoreboard::Files>("scoreboard")
struct Files {
    Book book;
    u32 numbering = 0; // changes when stats are numbered differently
    std::vector<std::string> stats;
    std::vector<std::string> statTitles;
    std::vector<std::string> awards; // per award: the stat's name ("score" for the first)
    std::vector<std::string> awardTitles;

    u32 stat(std::string_view name) const {
        for (u32 i = 0; i < stats.size(); ++i)
            if (stats[i] == name) return i;
        return kNone;
    }
};

// Reads .score texts. Also usable without composition.
bool read(Files& out, const std::vector<mealkit::systems::SourceFile>& files, mealkit::systems::FileNames& names, std::vector<std::string>& errors);

// State of the registered system
MEALKIT_STRUCT(Scoreboard) {
    MEALKIT_FIELD(Tally, tally, {}, "Tally");
    MEALKIT_FIELD(u32, files, 0, "Which score files the numbers belong to");
};

inline const Scoreboard* scoreOf(const mealkit::systems::ComponentStore& parts, const char* kind = mealkit::systems::kMatchKind, u32 slot = 0) {
    return parts.find<Scoreboard>(kind, slot, "scoreboard");
}

} // namespace scoreboard
