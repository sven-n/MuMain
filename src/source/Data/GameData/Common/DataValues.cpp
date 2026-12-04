#include "stdafx.h"

#include "DataValues.h"

#include <array>
#include <cmath>
#include <string_view>
#include <utility>
#include <vector>

namespace Data
{
namespace
{
using Json::OrderedJson;

namespace Keys
{
constexpr const char* Shape = "shape";
constexpr const char* From = "from";
constexpr const char* To = "to";
constexpr const char* Seconds = "seconds";
constexpr const char* PerSecond = "perSecond";
constexpr const char* Step = "step";
constexpr const char* Count = "count";
constexpr const char* SecondsEach = "secondsEach";
constexpr const char* TimesItem = "timesItem";
constexpr const char* AtMost = "atMost";
constexpr const char* Chance = "chance";
constexpr const char* OneIn = "oneIn";
constexpr const char* Draw = "draw";
constexpr const char* Per = "per";
} // namespace Keys

constexpr std::array<std::pair<ShapeKind, const char*>, 8> ShapeNames{{
    {ShapeKind::Wave, "wave"},
    {ShapeKind::Bounce, "bounce"},
    {ShapeKind::Scroll, "scroll"},
    {ShapeKind::Ramp, "ramp"},
    {ShapeKind::Zigzag, "zigzag"},
    {ShapeKind::Turn, "turn"},
    {ShapeKind::Frames, "frames"},
    {ShapeKind::Random, "random"},
}};

constexpr std::array<std::pair<ChanceDraw, const char*>, 2> ChanceDrawNames{{
    {ChanceDraw::Fps, "fps"},
    {ChanceDraw::Plain, "plain"},
}};

constexpr const char* PerEach = "each";
constexpr const char* PerOnce = "once";

// The fields of each shape, in the order they are written.
std::vector<const char*> ShapeFields(ShapeKind kind)
{
    switch (kind)
    {
    case ShapeKind::Wave:
    case ShapeKind::Bounce:
    case ShapeKind::Ramp:
    case ShapeKind::Zigzag:
        return {Keys::From, Keys::To, Keys::Seconds};
    case ShapeKind::Scroll:
        return {Keys::PerSecond};
    case ShapeKind::Frames:
        return {Keys::Count, Keys::Step, Keys::SecondsEach};
    case ShapeKind::Random:
        return {Keys::From, Keys::To, Keys::Step};
    case ShapeKind::Turn:
        return {Keys::From, Keys::To};
    }
    return {};
}

// The number a shape keeps for a field of ShapeFields other than its count.
double& ShapeField(Shape& shape, std::string_view key)
{
    if (key == Keys::From)
    {
        return shape.from;
    }
    if (key == Keys::To)
    {
        return shape.to;
    }
    if (key == Keys::PerSecond)
    {
        return shape.perSecond;
    }
    if (key == Keys::Step)
    {
        return shape.step;
    }
    return shape.seconds;
}

template <typename T, std::size_t N> const char* NameOf(const std::array<std::pair<T, const char*>, N>& names, T value)
{
    for (const auto& [entry, name] : names)
    {
        if (entry == value)
        {
            return name;
        }
    }
    return "";
}

template <typename T, std::size_t N> std::string ListOf(const std::array<std::pair<T, const char*>, N>& names)
{
    std::string list;
    for (const auto& [entry, name] : names)
    {
        list += list.empty() ? "" : ", ";
        list += '"';
        list += name;
        list += '"';
    }
    return list;
}

template <typename T, std::size_t N>
bool ReadName(const OrderedJson& json, const char* key, const std::string& field,
              const std::array<std::pair<T, const char*>, N>& names, T& value, const ValueIssues& issues)
{
    const auto entry = json.find(key);
    if (entry == json.end())
    {
        return false;
    }
    if (entry->is_string())
    {
        for (const auto& [named, name] : names)
        {
            if (entry->get_ref<const std::string&>() == name)
            {
                value = named;
                return true;
            }
        }
    }
    issues.fatal(field + "." + key, "must be one of " + ListOf(names));
    return false;
}
} // namespace

bool ReadNumber(const OrderedJson& json, const std::string& field, Number& number, const ValueIssues& issues)
{
    if (json.is_number())
    {
        number = json.get<float>();
        return true;
    }
    if (json.is_object())
    {
        Shape shape;
        if (ReadShape(json, field, shape, issues))
        {
            // Only a layer's value that can be the item's is the item's value times a shape (design L16).
            if (shape.timesItem)
            {
                issues.warning(field + "." + Keys::TimesItem,
                               "is only for a layer's value that can be the item's; left out");
                shape.timesItem = false;
            }
            number = shape;
            return true;
        }
        return false;
    }
    issues.fatal(field, "must be a number or a shape");
    return false;
}

bool ReadShape(const OrderedJson& json, const std::string& field, Shape& shape, const ValueIssues& issues)
{
    if (json.find(Keys::Shape) == json.end())
    {
        issues.fatal(field + "." + Keys::Shape, "is missing: " + ListOf(ShapeNames));
        return false;
    }
    if (!ReadName(json, Keys::Shape, field, ShapeNames, shape.kind, issues))
    {
        return false;
    }
    const std::string kind = NameOf(ShapeNames, shape.kind);
    bool valid = true;
    Json::KeySet known{Keys::Shape, Keys::TimesItem, Keys::AtMost};
    if (const auto atMost = json.find(Keys::AtMost); atMost != json.end())
    {
        if (!atMost->is_number())
        {
            issues.fatal(field + "." + Keys::AtMost, "must be a number");
            valid = false;
        }
        else
        {
            shape.atMost = atMost->get<double>();
        }
    }
    if (const auto times = json.find(Keys::TimesItem); times != json.end())
    {
        if (!times->is_boolean())
        {
            issues.fatal(field + "." + Keys::TimesItem, "must be true or false");
            valid = false;
        }
        else
        {
            shape.timesItem = times->get<bool>();
        }
    }
    for (const char* key : ShapeFields(shape.kind))
    {
        known.insert(key);
        const auto entry = json.find(key);
        if (entry == json.end() || !entry->is_number())
        {
            issues.fatal(field + "." + key, "must be a number: a " + kind + " has " + key);
            valid = false;
            continue;
        }
        if (std::string_view(key) == Keys::Count)
        {
            long long count = 0;
            if (!Json::ReadWholeNumber(*entry, count) || count < 1 || count > 1000)
            {
                issues.fatal(field + "." + key, "must be a whole number from 1 to 1000");
                valid = false;
            }
            shape.count = static_cast<int>(count);
            continue;
        }
        ShapeField(shape, key) = entry->get<double>();
    }
    Json::WarnAboutUnknownKeys(json, known, field + ".", issues.warning);
    if (!valid)
    {
        return false;
    }
    const bool timed =
        shape.kind != ShapeKind::Scroll && shape.kind != ShapeKind::Random && shape.kind != ShapeKind::Turn;
    if (timed && !(shape.seconds > 0.0))
    {
        issues.fatal(field + "." + (shape.kind == ShapeKind::Frames ? Keys::SecondsEach : Keys::Seconds),
                     "must be more than 0");
        return false;
    }
    if (shape.kind == ShapeKind::Random && !(shape.step > 0.0))
    {
        issues.fatal(field + "." + Keys::Step, "must be more than 0");
        return false;
    }
    if (shape.kind == ShapeKind::Random && shape.to < shape.from)
    {
        issues.fatal(field + "." + Keys::To, "must not be below from");
        return false;
    }
    return true;
}

// Without draw and per: rand_fps_check for each place.
bool ReadChance(const OrderedJson& json, const std::string& field, std::optional<Chance>& chance, int maxOneIn,
                bool ofPlaces, const ValueIssues& issues)
{
    const auto entry = json.find(Keys::Chance);
    if (entry == json.end())
    {
        return true;
    }
    const std::string chanceField = field + "." + Keys::Chance;
    if (!entry->is_object())
    {
        issues.fatal(chanceField, "must be {\"oneIn\": N}: once in N frames");
        return false;
    }
    const auto oneIn = entry->find(Keys::OneIn);
    if (oneIn == entry->end())
    {
        issues.fatal(chanceField + "." + Keys::OneIn, "is missing: once in how many frames");
        return false;
    }
    Chance read;
    bool valid =
        Json::ReadWholeNumberInRange(*oneIn, chanceField + "." + Keys::OneIn, 1, maxOneIn, read.oneIn, issues.fatal);
    if (entry->contains(Keys::Draw))
    {
        valid = ReadName(*entry, Keys::Draw, chanceField, ChanceDrawNames, read.draw, issues) && valid;
    }
    if (const auto per = entry->find(Keys::Per); per != entry->end() && !ofPlaces)
    {
        issues.fatal(chanceField + "." + Keys::Per,
                     "is the group's: a thing's own chance rolls once each time the group's chance holds");
        valid = false;
    }
    else if (per != entry->end())
    {
        const std::string text = per->is_string() ? per->get<std::string>() : std::string();
        read.once = text == PerOnce;
        if (text != PerEach && text != PerOnce)
        {
            issues.fatal(chanceField + "." + Keys::Per,
                         std::string("must be \"") + PerEach + "\" (each place) or \"" + PerOnce + "\" (all at once)");
            valid = false;
        }
    }
    Json::WarnAboutUnknownKeys(*entry, {Keys::OneIn, Keys::Draw, Keys::Per}, chanceField + ".", issues.warning);
    if (valid)
    {
        chance = read;
    }
    return valid;
}

OrderedJson WriteDouble(double value)
{
    if (value == std::floor(value) && std::abs(value) < static_cast<double>(1LL << 53))
    {
        return static_cast<long long>(value);
    }
    return value;
}

OrderedJson WriteShape(Shape shape)
{
    OrderedJson json = OrderedJson::object();
    json[Keys::Shape] = NameOf(ShapeNames, shape.kind);
    for (const char* key : ShapeFields(shape.kind))
    {
        json[key] =
            std::string_view(key) == Keys::Count ? OrderedJson(shape.count) : WriteDouble(ShapeField(shape, key));
    }
    if (shape.timesItem)
    {
        json[Keys::TimesItem] = true;
    }
    if (shape.atMost)
    {
        json[Keys::AtMost] = WriteDouble(*shape.atMost);
    }
    return json;
}

OrderedJson WriteNumber(const Number& number)
{
    if (const Shape* shape = std::get_if<Shape>(&number))
    {
        return WriteShape(*shape);
    }
    return Json::WriteFloat(std::get<float>(number));
}

void WriteChance(const std::optional<Chance>& chance, OrderedJson& json)
{
    if (!chance)
    {
        return;
    }
    OrderedJson written = OrderedJson::object();
    written[Keys::OneIn] = chance->oneIn;
    if (chance->draw != ChanceDraw::Fps)
    {
        written[Keys::Draw] = NameOf(ChanceDrawNames, chance->draw);
    }
    if (chance->once)
    {
        written[Keys::Per] = PerOnce;
    }
    json[Keys::Chance] = std::move(written);
}
} // namespace Data
