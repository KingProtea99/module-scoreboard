// A short match between three players, then the results.
#include "scoreboard/sim/Score.h"

#include "mealkit/editor/ModuleDemo.h"

namespace {

using mealkit::u32;
using namespace scoreboard;

constexpr const char* kPlayers[] = {"You", "Mira", "Juno"};
constexpr const char* kAwards[] = {"Star of the match", "Striker", "Untouched"};
enum Stat : u32 { kKnockout, kAssist, kFall };

Book demoBook() {
    Book book;
    book.stats = 3;
    book.points[kKnockout] = 100;
    book.points[kAssist] = 40;
    book.awards = 3;
    book.award[0] = {kNone, false};
    book.award[1] = {kKnockout, false};
    book.award[2] = {kFall, true};
    return book;
}

} // namespace

MEALKIT_MODULE_DEMO(scoreboard_demo, "scoreboard", "Score points, chain combos and read the results") {
    static mealkit::editor::ModuleDemo demo = mealkit::editor::ModuleDemo::atGameRate();
    static Book book = demoBook();
    static Tally tallies[kMaxPlayers];
    static Tuning tuning;

    const u32 steps = demo.begin(window, "Points with a combo bonus, the ranking and end-of-match awards. What is counted is text files.");
    if (demo.restarted())
        for (Tally& t : tallies) t = {};
    for (u32 i = 0; i < steps; ++i) {
        demo.nextTick();
        for (Tally& t : tallies) step(t);
    }
    const auto hit = [&](u32 player, u32 stat) {
        const u32 gained = count(tallies[player], book, tuning, stat);
        if (tallies[player].combo > 1 && gained) demo.event("%s: +%u, combo x%u", kPlayers[player], gained, tallies[player].combo);
        else if (gained) demo.event("%s: +%u", kPlayers[player], gained);
        else demo.event("%s fell", kPlayers[player]);
    };

    demo.beginMain();
    demo.section("Ranking");
    Standing order[kMaxPlayers];
    const u32 n = rank(tallies, 0b111, order);
    char words[96];
    for (u32 i = 0; i < n; ++i) {
        const Tally& t = tallies[order[i].player];
        std::snprintf(words, sizeof(words), "%u.  %s    %u%s", order[i].place, kPlayers[order[i].player], t.score, t.combo > 1 ? "    combo!" : "");
        demo.bar(static_cast<float>(t.score) / 1000.0f, words, ImGui::GetFontSize() * 2.0f);
    }
    demo.section("Awards");
    for (u32 a = 0; a < book.awards; ++a) {
        const u32 who = winner(tallies, 0b111, book, a);
        ImGui::Text("%s", kAwards[a]);
        ImGui::SameLine(ImGui::GetFontSize() * 12.0f);
        ImGui::TextDisabled("%s", who == kNone ? "-" : kPlayers[who]);
    }
    demo.endMain();

    demo.beginSide();
    demo.section("Do something");
    if (demo.button("You knock one out", -FLT_MIN)) hit(0, kKnockout);
    if (demo.button("Mira knocks one out", -FLT_MIN)) hit(1, kKnockout);
    if (demo.button("Juno assists", -FLT_MIN)) hit(2, kAssist);
    if (demo.button("You fall", -FLT_MIN)) {
        breakCombo(tallies[0]);
        hit(0, kFall);
    }
    demo.endSide();

    demo.lookFor({{"Knock out twice quickly", "The second is worth more: a combo."}, {"Fall", "The combo ends and Untouched goes to someone else."}});
    demo.events();
    demo.code("scoreboard::count(slot.tally, book, tuning.score, knockout); // in World::step()\n"
              "const u32 players = scoreboard::rank(tallies, playingBits, order);");
}
