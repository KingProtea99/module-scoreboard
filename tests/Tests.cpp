// Scoreboard module tests: rules, loading and its problems, the registered system, the screen's values, the example.
#include "scoreboard/sim/ScoreSystem.h"
#include "scoreboard/view/ScoreView.h"

#include "mealkit/core/Composition.h"
#include "mealkit/core/Hash.h"
#include "mealkit/platform/Paths.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <type_traits>

static int g_failed = 0;
#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) {                                                                                                    \
            std::printf("%s(%d): FAIL %s\n", __FILE__, __LINE__, #x);                                                  \
            ++g_failed;                                                                                                \
        }                                                                                                              \
    } while (0)

using namespace scoreboard;
namespace sys = mealkit::systems;

static_assert(std::is_trivially_copyable_v<Tally> && !mealkit::reflect::hasStringField<Tally>());

struct NoStrings {
    bool has(const std::string&) const { return false; }
    std::string get(const std::string&) const { return {}; }
};

static std::string slurp(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::stringstream text;
    text << in.rdbuf();
    return text.str();
}

static void all() {
    Files files;
    sys::FileNames names;
    std::vector<std::string> errors;
    const char* bad = "@format score 1\nstat a\n  points x\nstat score\nstat b\n  colour red\n";
    CHECK(!read(files, {{"score/bad.score", bad}}, names, errors) && files.book.stats == 0 && errors.size() == 3);
    errors.clear();
    CHECK(read(files, {{"score/a.score", slurp(std::string(SCOREBOARD_MODULE_DIR) + "/docs/examples/arena.score")}}, names, errors));
    CHECK(files.book.stats == 4 && files.book.awards == 5 && files.stat("fall") == 2);
    const Book& book = files.book;
    Tuning t;
    t.comboSeconds = 1;
    Tally p[kMaxPlayers];
    CHECK(count(p[0], book, t, 0) == 100 && count(p[0], book, t, 0) == 110 && p[0].combo == 2 && p[0].score == 210);
    CHECK(count(p[0], book, t, 2) == 0 && p[0].combo == 2 && count(p[0], book, t, 9) == 0);
    u32 ran = 0;
    for (u32 i = 0; i < mealkit::reflect::tickRate(); ++i) ran += step(p[0]) ? 1u : 0u;
    CHECK(ran == 1 && !p[0].combo && p[0].bestCombo == 2 && count(p[0], book, t, 1) == 40 && breakCombo(p[0]) && !breakCombo(p[0]));
    p[1].score = 500;
    p[2].score = 250;
    Standing order[kMaxPlayers];
    CHECK(rank(p, 0b111, order) == 3 && order[0].player == 1 && order[1].player == 0 && order[2].player == 2);
    CHECK(order[1].place == 2 && order[2].place == 2);
    CHECK(winner(p, 0b111, book, 0) == 1 && winner(p, 0b111, book, 1) == 0 && winner(p, 0b111, book, 3) == 1 && winner(p, 0b111, book, 4) == kNone && winner(p, 0b110, book, 1) == kNone);
    CHECK(winner(p, 0, book, 0) == kNone);
    ResultsVm vm;
    fill(vm, p, 0b111, files, NoStrings{}, [](u32 i) { return std::string(1, static_cast<char>('A' + i)); });
    CHECK(vm.rowsCount == 3 && vm.rows[0].name == "B" && vm.rows[0].first && vm.rows[1].place == "2." && vm.awardsCount == 4);

    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "mealkit_scoreboard_tests";
    fs::remove_all(dir);
    fs::create_directories(dir / "assets/score");
    std::ofstream(dir / "assets/score/a.score", std::ios::binary) << "@format score 1\nstat hit\n  points 10\n";
    const std::string before = mealkit::projectRoot();
    mealkit::setProjectRoot(dir.string());
    sys::Composition composition;
    errors.clear();
    CHECK(sys::parseComposition("@format compose 1\nkind Match\n  use scoreboard\norder\n  scoreboard\n", "game.compose", composition, errors));
    sys::Runner runner;
    sys::ComponentStore parts;
    CHECK(runner.setup(composition, {}, parts, errors));
    const auto act = [&](const char* action, float amount, const char* with) { return runner.actMatch(parts, "scoreboard", action, amount, 1, with); };
    runner.clearEvents();
    CHECK(act("count", 1, "hit") && act("count", 2, "hit") && !act("count", 0, "hit") && !act("count", 1, "nothing"));
    const Scoreboard* s = scoreOf(parts);
    CHECK(s && s->tally.score == 32 && s->tally.count[0] == 3 && runner.events().size() == 3);
    CHECK(act("breakCombo", 1, nullptr) && act("reset", 1, nullptr) && s->tally.score == 0);
    mealkit::setProjectRoot(before);
    fs::remove_all(dir);
}

int main() {
    all();
    if (g_failed) {
        std::printf("%d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("scoreboard tests passed\n");
    return 0;
}
