#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace Network::Packets
{
// C2 F3 53, the learned master skills: a 12-byte header with the count at byte 8, then 12-byte rows (the node index,
// the level, two padding bytes, the value and the next level's value).
struct MasterSkillListRow
{
    static constexpr std::size_t Size = 12;

    std::uint8_t index;
    std::uint8_t level;
    float value;
    float nextValue;
};

constexpr std::size_t MasterSkillListHeaderSize = 12;

// The rows of the message; a count past the end of `packet` is cut to the rows it holds. Nothing for a message
// shorter than its header.
[[nodiscard]] std::optional<std::vector<MasterSkillListRow>> ParseMasterSkillList(std::span<const std::uint8_t> packet);
} // namespace Network::Packets
