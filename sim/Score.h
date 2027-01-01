#pragma once

#include "mealkit/core/Reflect.h"

// Scoreboard (docs/index.md): counted stats, points with a combo multiplier, ranking and end-of-match awards. The stats and
// awards are the Book (from the .score files, not state). The state (Tally) is integers only, so it hashes, snapshots and rolls
// back like any other field: one per player.
namespace scoreboard {

using mealkit::u32;
using mealkit::u64;
using mealkit::u8;

inline constexpr u32 kMaxStats = 16;
inline constexpr u32 kMaxAwards = 16;
inline constexpr u32 kMaxPlayers = 32;
inline constexpr u32 kMaxScore = 999999999u;
inline constexpr u32 kNone = 0xFFFFFFFFu;

struct Award {
    u32 stat = 0;        // kNone: the score
    bool least = false;  // lowest wins instead of highest
};

struct Book {
    u32 points[kMaxStats] = {};
    u32 stats = 0;
    Award award[kMaxAwards];
    u32 awards = 0;
};

MEALKIT_STRUCT(Tuning) {
    MEALKIT_FIELD(u32, comboSeconds, 3, "Seconds to keep a combo going (0: no combos)|range=0..60");
    MEALKIT_FIELD(u32, comboStep, 10, "Percent more per hit in a combo|range=0..100");
    MEALKIT_FIELD(u32, comboMax, 10, "Hits after which the bonus stops growing|range=1..1000");
};

MEALKIT_STRUCT(Tally) {
    MEALKIT_ARRAY(u32, kMaxStats, count, "Count per stat");
    MEALKIT_FIELD(u32, score, 0, "Points");
    MEALKIT_FIELD(u32, combo, 0, "Hits in the running combo");
    MEALKIT_FIELD(u32, window, 0, "Ticks until the combo ends");
    MEALKIT_FIELD(u32, bestCombo, 0, "Longest combo");
};

namespace detail {
inline u32 capped(u64 value) { return value > kMaxScore ? kMaxScore : static_cast<u32>(value); }
} // namespace detail

// Counts `amount` of a stat. A stat worth points goes on the combo and returns the points gained.
inline u32 count(Tally& t, const Book& book, const Tuning& tuning, u32 stat, u32 amount = 1) {
    if (stat >= book.stats || !amount) return 0;
    t.count[stat] = detail::capped(static_cast<u64>(t.count[stat]) + amount);
    if (!book.points[stat]) return 0;
    u32 bonus = 0;
    if (tuning.comboSeconds) {
        t.combo = t.window ? t.combo + 1 : 1;
        t.window = tuning.comboSeconds * mealkit::reflect::tickRate();
        if (t.combo > t.bestCombo) t.bestCombo = t.combo;
        const u32 steps = t.combo < tuning.comboMax ? t.combo : tuning.comboMax;
        bonus = tuning.comboStep * (steps - 1);
    }
    const u64 gained = static_cast<u64>(book.points[stat]) * amount * (100 + bonus) / 100;
    const u32 before = t.score;
    t.score = detail::capped(static_cast<u64>(t.score) + gained);
    return t.score - before;
}

// Once per tick. True when a combo ran out.
inline bool step(Tally& t) {
    if (!t.window || --t.window) return false;
    t.combo = 0;
    return true;
}

// For a death or a hit taken
inline bool breakCombo(Tally& t) {
    if (!t.combo) return false;
    t.combo = 0;
    t.window = 0;
    return true;
}

struct Standing {
    u32 player = 0;
    u32 place = 0; // from 1; equal scores share it
};

// Players (bits of `playing`) from first to last: by score, then by number. Returns how many.
inline u32 rank(const Tally* tallies, u32 playing, Standing (&out)[kMaxPlayers]) {
    u32 n = 0;
    for (u32 p = 0; p < kMaxPlayers; ++p) {
        if (!((playing >> p) & 1u)) continue;
        u32 at = n++;
        while (at && tallies[out[at - 1].player].score < tallies[p].score) {
            out[at] = out[at - 1];
            --at;
        }
        out[at].player = p;
    }
    for (u32 i = 0; i < n; ++i)
        out[i].place = i && tallies[out[i - 1].player].score == tallies[out[i].player].score ? out[i - 1].place : i + 1;
    return n;
}

// Who gets an award (kNone: nobody). A "most" award needs more than 0; a tie goes to the better placed player.
inline u32 winner(const Tally* tallies, u32 playing, const Book& book, u32 award) {
    if (award >= book.awards) return kNone;
    const Award& a = book.award[award];
    Standing order[kMaxPlayers];
    const u32 n = rank(tallies, playing, order);
    u32 best = kNone, value = 0;
    for (u32 i = 0; i < n; ++i) {
        const Tally& t = tallies[order[i].player];
        const u32 v = a.stat < book.stats ? t.count[a.stat] : t.score;
        if (best == kNone || (a.least ? v < value : v > value)) {
            best = order[i].player;
            value = v;
        }
    }
    return !a.least && !value ? kNone : best;
}

} // namespace scoreboard
