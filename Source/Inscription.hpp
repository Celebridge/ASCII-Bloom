#pragma once
#include <string_view>

// The two window rows each occupy exactly ten fixed-width cells.
namespace inscriptionData {
inline constexpr const char *names[] = {"Good night","Dream well"};
inline constexpr const char *story[] = {
    "A golden wing slips past the stars.",
    "The cypress stirs beneath the moon.",
    "Eight windows glimmer in the village.",
    "One light waits for you."
};
struct Site {int col,row;};
inline constexpr Site sites[]={{450,137},{443,139},{435,142},{438,144}};
static_assert(std::string_view(names[0]).size()==10 && std::string_view(names[1]).size()==10);
}
