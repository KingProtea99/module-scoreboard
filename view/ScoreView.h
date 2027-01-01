#pragma once

#include "scoreboard/sim/ScoreSystem.h"

#include <string>

// Results screen values for a view model (assets/ui/score_results.ui). Fill it with fill().
namespace scoreboard {

MEALKIT_STRUCT(RowVm) {
    MEALKIT_FIELD(std::string, place, {}, "\"1.\"");
    MEALKIT_FIELD(std::string, name, {}, "Player");
    MEALKIT_FIELD(std::string, score, {}, "Points");
    MEALKIT_FIELD(bool, first, false, "Shares the first place");
};

MEALKIT_STRUCT(AwardVm) {
    MEALKIT_FIELD(std::string, title, {}, "Award");
    MEALKIT_FIELD(std::string, name, {}, "Who got it");
};

MEALKIT_VIEWMODEL(ResultsVm) {
    MEALKIT_FIELD(bool, open, false, "The screen is shown");
    MEALKIT_LIST(RowVm, rows, kMaxPlayers, "Players");
    MEALKIT_LIST(AwardVm, awards, kMaxAwards, "Awards");
};

// The strings file line of a key when there is one, otherwise the text itself. `strings` has has(key) and get(key).
template <class Strings>
inline std::string textOf(const Strings& strings, const std::string& key) {
    if (strings.has(key)) return std::string(strings.get(key));
    return key;
}

// `name(player)` gives the name to show
template <class Strings, class Name>
inline void fill(ResultsVm& vm, const Tally* tallies, u32 playing, const Files& files, const Strings& strings, Name&& name) {
    Standing order[kMaxPlayers];
    const u32 n = rank(tallies, playing, order);
    vm.rowsCount = 0;
    for (u32 i = 0; i < n; ++i) {
        RowVm& row = vm.rows[vm.rowsCount++];
        row.place = std::to_string(order[i].place) + ".";
        row.name = name(order[i].player);
        row.score = std::to_string(tallies[order[i].player].score);
        row.first = order[i].place == 1;
    }
    vm.awardsCount = 0;
    for (u32 a = 0; a < files.book.awards; ++a) {
        const u32 who = winner(tallies, playing, files.book, a);
        if (who == kNone) continue;
        AwardVm& row = vm.awards[vm.awardsCount++];
        row.title = textOf(strings, files.awardTitles[a]);
        row.name = name(who);
    }
}

} // namespace scoreboard
