#pragma once

#include "Data/GameData/Common/DataJson.h"

#include <functional>
#include <optional>
#include <string>
#include <variant>

// Values that more than one kind of game data reads alike: numbers that change over time and chances per frame.
namespace Data
{
// How a value changes over time (design L9), in terms a designer can picture; the drawing turns them into the numbers
// of the clock (WorldTime, in milliseconds).
enum class ShapeKind
{
    // A sine between `from` and `to`, starting halfway and going up; `seconds` a cycle.
    Wave,
    // From `from` up to `to` and back down (the absolute sine); `seconds` a bounce.
    Bounce,
    // `perSecond` more every second, without end (a texture that scrolls).
    Scroll,
    // From `from` towards `to` in `seconds`, then back to `from` (whole milliseconds, as the clock counts).
    Ramp,
    // `count` steps of `step` from 0, `secondsEach` each, then again from 0 (a texture's frames).
    Frames,
    // A value from `from` to `to` in steps of `step`, a new one each frame (Random::DrawRand, fixed for the frame).
    Random,
    // From `from` straight up to `to` in `seconds`, then straight back down in as long (design L16).
    Zigzag,
    // From the item's turning angle (design L16): `from` at no turn, `to` at a quarter turn, `from` again at half a
    // turn (a sine of the angle), and `from` for the other half.
    Turn,
};

// Its numbers are the file's, so a look moved from code gets the code's float constants back exactly: from -0.2 and
// to 1.2 give the amplitude 0.7 and the middle 0.5, which floats of them would not.
struct Shape
{
    ShapeKind kind = ShapeKind::Wave;
    double from = 0.0;
    double to = 0.0;
    // Wave, Bounce, Ramp: one cycle. Frames: one frame.
    double seconds = 0.0;
    double perSecond = 0.0;
    double step = 0.0;
    int count = 0;
    // As a layer's value: the item's value times the shape (design L16), as the Phoenix Soul items pulse their own
    // opacity and glow strength. A number of a light or of item values reads the shape alone.
    bool timesItem = false;
    // The shape's value is never above this (MN8): a wave the code cut off at a top, as the Gigas Golem's light.
    std::optional<double> atMost;

    bool operator==(const Shape&) const = default;
};

// A number, or one that changes over time.
using Number = std::variant<float, Shape>;

// How a chance draws (design L56): once in `oneIn` frames at the game's reference frame rate (rand_fps_check), or
// Random::Rand() % oneIn == 0, as the monster sounds draw theirs.
enum class ChanceDraw
{
    Fps,
    Plain,
};

// A chance per frame (design L56), for each bone or pair, or once for all of them.
struct Chance
{
    int oneIn = 1;
    ChanceDraw draw = ChanceDraw::Fps;
    bool once = false;

    bool operator==(const Chance&) const = default;
};

// Where a reader of these values reports its problems: a fatal one makes the value unusable, a warning leaves it
// usable.
struct ValueIssues
{
    std::function<void(const std::string& field, const std::string& message)> fatal;
    std::function<void(const std::string& field, const std::string& message)> warning;
};

// A shape: {"shape": "wave", ...}; false after a fatal problem.
bool ReadShape(const Json::OrderedJson& json, const std::string& field, Shape& shape, const ValueIssues& issues);
// A number, or a shape.
bool ReadNumber(const Json::OrderedJson& json, const std::string& field, Number& number, const ValueIssues& issues);
// "chance": {"oneIn": 2, "draw": "plain", "per": "once"} of `json`, if it has one; oneIn up to `maxOneIn`. A chance not
// `ofPlaces` rolls once each time a group's holds, so it has no "per".
bool ReadChance(const Json::OrderedJson& json, const std::string& field, std::optional<Chance>& chance, int maxOneIn,
                bool ofPlaces, const ValueIssues& issues);

// A whole number without a fraction, as WriteFloat writes one.
Json::OrderedJson WriteDouble(double value);
Json::OrderedJson WriteShape(Shape shape);
Json::OrderedJson WriteNumber(const Number& number);
// Puts the chance, if any, as "chance" of `json`.
void WriteChance(const std::optional<Chance>& chance, Json::OrderedJson& json);
} // namespace Data
