#include "Network/Server/MasterSkillList.h"

#include "doctest.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace
{
using Network::Packets::MasterSkillListHeaderSize;
using Network::Packets::MasterSkillListRow;
using Network::Packets::ParseMasterSkillList;

constexpr std::size_t CountOffset = 8;

// C2 F3 53 with `count` in its header and `rows` rows: row n has index n + 1, level n + 2 and values n + 0.5, n + 1.5.
std::vector<std::uint8_t> Packet(std::uint32_t count, std::size_t rows)
{
    std::vector<std::uint8_t> packet(MasterSkillListHeaderSize + rows * MasterSkillListRow::Size, 0xCC);
    packet[0] = 0xC2;
    packet[3] = 0xF3;
    packet[4] = 0x53;
    std::memcpy(packet.data() + CountOffset, &count, sizeof(count));
    for (std::size_t n = 0; n < rows; ++n)
    {
        std::uint8_t* row = packet.data() + MasterSkillListHeaderSize + n * MasterSkillListRow::Size;
        row[0] = static_cast<std::uint8_t>(n + 1);
        row[1] = static_cast<std::uint8_t>(n + 2);
        const float value = static_cast<float>(n) + 0.5f;
        const float nextValue = value + 1.0f;
        std::memcpy(row + 4, &value, sizeof(value));
        std::memcpy(row + 8, &nextValue, sizeof(nextValue));
    }
    return packet;
}
} // namespace

TEST_CASE("master skill list: reads the rows its count names")
{
    const auto rows = ParseMasterSkillList(Packet(2, 2));
    REQUIRE(rows.has_value());
    REQUIRE(rows->size() == 2);
    CHECK((*rows)[1].index == 2);
    CHECK((*rows)[1].level == 3);
    CHECK((*rows)[1].value == 1.5f);
    CHECK((*rows)[1].nextValue == 2.5f);
}

TEST_CASE("master skill list: a count past the end of the packet reads only the rows it holds")
{
    const auto rows = ParseMasterSkillList(Packet(0xFFFFFFFF, 3));
    REQUIRE(rows.has_value());
    CHECK(rows->size() == 3);

    // A row cut short by the end of the packet is not read either.
    std::vector<std::uint8_t> cut = Packet(2, 2);
    cut.pop_back();
    const auto partial = ParseMasterSkillList(cut);
    REQUIRE(partial.has_value());
    CHECK(partial->size() == 1);
}

TEST_CASE("master skill list: a packet shorter than its header reads nothing")
{
    std::vector<std::uint8_t> packet = Packet(1, 0);
    packet.resize(MasterSkillListHeaderSize - 1);
    CHECK_FALSE(ParseMasterSkillList(packet).has_value());
    CHECK(ParseMasterSkillList(Packet(0, 0))->empty());
}
