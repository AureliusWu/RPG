#pragma once
#include <array>

namespace tide::score {
// Both mixers use these slots. Coast is an ambient effects bed that remains
// audible even when music is muted. A cue selects at most one score above it.
enum Cue : int { Coast, Duel, Harbor, Spire, Watch, Shore, Swell, Count };
inline constexpr std::array<const char*,Count> names={
    "coast", "duel", "harbor", "spire", "watch", "shore", "swell"
};
}
