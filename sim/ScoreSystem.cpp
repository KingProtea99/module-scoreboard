// Registers the scoreboard for module composition (docs/index.md "Designer surface")
#include "scoreboard/sim/ScoreSystem.h"

#include "mealkit/core/Hash.h"
#include "mealkit/core/SystemRegistry.h"
#include "mealkit/core/TextFormat.h"

namespace scoreboard {

using mealkit::f32;
using mealkit::systems::Components;
using mealkit::systems::Context;
using mealkit::systems::FileNames;
using mealkit::systems::kNoObject;
using mealkit::systems::SourceFile;

namespace {

inline constexpr mealkit::text::Format kFormat{"score", 1};

enum Event : u32 { kScored, kCombo, kComboOver };
enum Action : u32 { kCount, kBreak, kReset };

bool number(const std::string& text, u32& out) {
    u64 value = 0;
    if (text.empty()) return false;
    for (const char c : text) {
        if (c < '0' || c > '9') return false;
        value = value * 10 + static_cast<u64>(c - '0');
        if (value > 1000000) return false;
    }
    out = static_cast<u32>(value);
    return true;
}

} // namespace

bool read(Files& out, const std::vector<SourceFile>& files, FileNames& names, std::vector<std::string>& errors) {
    const size_t before = errors.size();
    out = {};
    const auto give = [&](u32 stat, bool least, const std::string& name, const std::string& title) {
        out.book.award[out.book.awards++] = {stat, least};
        out.awards.push_back(name);
        out.awardTitles.push_back(title);
    };
    give(kNone, false, "score", "scoreboard.star"); // the most points, always there
    for (const SourceFile& f : files) {
        std::vector<mealkit::text::Block> blocks;
        mealkit::text::readBlocks(f.text, kFormat, f.asset, "stat", blocks, errors);
        for (const mealkit::text::Block& b : blocks) {
            const std::string where = f.asset + "(" + std::to_string(b.line) + "): ";
            if (b.name == "score" || out.stat(b.name) != kNone) {
                errors.push_back(where + "there is a '" + b.name + "' already");
                continue;
            }
            if (out.book.stats >= kMaxStats) {
                errors.push_back(where + "more than " + std::to_string(kMaxStats) + " stats");
                continue;
            }
            const u32 stat = out.book.stats;
            u32 points = 0;
            std::string title = b.name;
            for (const auto& [key, value] : b.fields) {
                if (key == "title") title = value;
                else if (key == "points" && number(value, points)) continue;
                else if ((key == "award" || key == "awardLeast") && !value.empty()) {
                    if (out.book.awards >= kMaxAwards) errors.push_back(where + "more than " + std::to_string(kMaxAwards - 1) + " awards");
                    else give(stat, key == "awardLeast", b.name, value);
                } else errors.push_back(where + "can't read '" + key + " " + value + "'");
            }
            out.book.points[out.book.stats++] = points;
            out.stats.push_back(b.name);
            out.statTitles.push_back(title);
        }
    }
    if (errors.size() != before) out = {};
    mealkit::Hasher h;
    for (const std::string& n : out.stats) h.bytes(n.data(), n.size() + 1);
    out.numbering = static_cast<u32>(h.value ^ (h.value >> 32));
    names.with = out.stats;
    names.events = out.stats;
    return errors.size() == before;
}

namespace {

void attach(Context& c, Scoreboard& s, u32) {
    s = {};
    s.files = c.dataAs<Files>().numbering;
}

void stepAll(Context& c, Components<Scoreboard> all) {
    all.forEach([&](Scoreboard& s, u32 slot) {
        if (s.files != c.dataAs<Files>().numbering) attach(c, s, slot);
        const u32 hits = s.tally.combo;
        if (step(s.tally)) c.emit(kComboOver, slot, kNoObject, static_cast<f32>(hits));
    });
}

// Context::name: the stat (count)
bool act(Context& c, Scoreboard& s, u32 slot, u32 action, f32 amount) {
    const Files& files = c.dataAs<Files>();
    if (s.files != files.numbering) attach(c, s, slot);
    if (action == kBreak) return breakCombo(s.tally);
    if (action == kReset) {
        s.tally = {};
        return true;
    }
    const u32 stat = c.name ? files.stat(c.name) : kNone;
    if (stat == kNone || !(amount >= 1.0f && amount < 1e6f)) return false; // const-ok: above any count, below u32
    const u32 gained = count(s.tally, files.book, c.tuningAs<Tuning>(), stat, static_cast<u32>(amount));
    if (gained) c.emit(kScored, slot, kNoObject, static_cast<f32>(gained), files.stats[stat].c_str());
    if (gained && s.tally.combo > 1) c.emit(kCombo, slot, kNoObject, static_cast<f32>(s.tally.combo), files.stats[stat].c_str());
    return true;
}

} // namespace

MEALKIT_SYSTEM(scoreboard, "scoreboard") {
    system.component<Scoreboard>();
    system.tuningType<Tuning>();
    system.files<Files, &read>("score", ".score");
    system.events = {"scored", "combo", "comboOver"};
    system.actions = {"count", "breakCombo", "reset"};
    system.named = {"count"};
    system.onInit<Scoreboard, &attach>();
    system.onStep<Scoreboard, &stepAll>();
    system.onAct<Scoreboard, &act>();
}

} // namespace scoreboard
