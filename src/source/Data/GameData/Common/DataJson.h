#pragma once

#include "json.hpp"

#include <functional>
#include <set>
#include <string>

// JSON helpers shared by every kind of game data file; each reader reports its problems its own way.
namespace Data::Json
{
using OrderedJson = nlohmann::ordered_json;

// Reads a whole number without narrowing it, so a huge value cannot wrap
// around to a valid one. False when it is not a whole number or does not
// fit in a long long.
bool ReadWholeNumber(const OrderedJson& json, long long& number);

// Reads a whole number from `minimum` to `maximum` into `value`. Anything else is a problem, added with
// addFatal(field, message); then false is returned.
template <typename TAddFatal>
bool ReadWholeNumberInRange(const OrderedJson& json, const std::string& field, int minimum, int maximum, int& value,
                            TAddFatal&& addFatal)
{
    long long number = 0;
    if (!json.is_number_integer() || !ReadWholeNumber(json, number) || number < minimum || number > maximum)
    {
        addFatal(field, "must be a whole number from " + std::to_string(minimum) + " to " + std::to_string(maximum));
        return false;
    }
    value = static_cast<int>(number);
    return true;
}

// 0.7 instead of 0.69999998807907104: the shortest text that reads back as
// the same float; 270 instead of 270.0.
OrderedJson WriteFloat(float value);

using KeySet = std::set<std::string, std::less<>>;

// Warns about each field of `json` that is not in knownKeys, with
// addWarning(prefix + field, message).
template <typename TAddWarning>
void WarnAboutUnknownKeys(const OrderedJson& json, const KeySet& knownKeys, const std::string& prefix,
                          TAddWarning&& addWarning)
{
    for (const auto& [key, value] : json.items())
    {
        if (!knownKeys.contains(key))
        {
            addWarning(prefix + key, "unknown field, ignored");
        }
    }
}
} // namespace Data::Json
