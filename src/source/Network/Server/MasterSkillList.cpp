#include "Network/Server/MasterSkillList.h"

#include <algorithm>
#include <cstring>

namespace Network::Packets
{
namespace
{
constexpr std::size_t CountOffset = 8;
constexpr std::size_t LevelOffset = 1;
constexpr std::size_t ValueOffset = 4;
constexpr std::size_t NextValueOffset = 8;

template <typename T> T ReadAt(std::span<const std::uint8_t> bytes, std::size_t offset)
{
    T value;
    std::memcpy(&value, bytes.data() + offset, sizeof(T));
    return value;
}
} // namespace

std::optional<std::vector<MasterSkillListRow>> ParseMasterSkillList(std::span<const std::uint8_t> packet)
{
    if (packet.size() < MasterSkillListHeaderSize)
        return std::nullopt;

    const std::size_t rowsInPacket = (packet.size() - MasterSkillListHeaderSize) / MasterSkillListRow::Size;
    const std::size_t count = std::min<std::size_t>(ReadAt<std::uint32_t>(packet, CountOffset), rowsInPacket);

    std::vector<MasterSkillListRow> rows;
    rows.reserve(count);
    for (std::size_t n = 0; n < count; ++n)
    {
        const auto row =
            packet.subspan(MasterSkillListHeaderSize + n * MasterSkillListRow::Size, MasterSkillListRow::Size);
        rows.push_back(
            {row[0], row[LevelOffset], ReadAt<float>(row, ValueOffset), ReadAt<float>(row, NextValueOffset)});
    }
    return rows;
}
} // namespace Network::Packets
