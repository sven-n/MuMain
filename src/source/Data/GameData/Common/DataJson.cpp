#include "stdafx.h"

#include "DataJson.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace Data::Json
{
bool ReadWholeNumber(const OrderedJson& json, long long& number)
{
    if (json.is_number_unsigned())
    {
        const auto value = json.get<unsigned long long>();
        if (value > static_cast<unsigned long long>(std::numeric_limits<long long>::max()))
        {
            return false;
        }
        number = static_cast<long long>(value);
        return true;
    }
    if (json.is_number_integer())
    {
        number = json.get<long long>();
        return true;
    }
    return false;
}

// Found digit by digit: std::to_chars of a float, which does it at once, is
// missing before macOS 13.3.
OrderedJson WriteFloat(float value)
{
    if (value == std::floor(value) && std::abs(value) < static_cast<float>(1 << 24))
    {
        return static_cast<long long>(value);
    }
    std::array<char, 32> buffer{};
    for (int digits = 1; digits <= std::numeric_limits<float>::max_digits10; ++digits)
    {
        std::snprintf(buffer.data(), buffer.size(), "%.*g", digits, static_cast<double>(value));
        if (std::strtof(buffer.data(), nullptr) == value)
        {
            break;
        }
    }
    return std::strtod(buffer.data(), nullptr);
}
} // namespace Data::Json
