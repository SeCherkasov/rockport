#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::time { struct CounterCalibration; }
namespace nfs::memory {

// Numeric arguments retain the game's 32/64-bit widths; process pointers
// travel in their own full-width member. %p still formats a 32-bit word.
union GameFormatArgument {
    std::uint64_t integer;
    double number;
    const void* pointer;
    static GameFormatArgument Word(unsigned value) { return {.integer = value}; }
    static GameFormatArgument Integer64(std::uint64_t value) { return {.integer = value}; }
    static GameFormatArgument Number(double value) { return {.number = value}; }
    static GameFormatArgument Pointer(const void* value) { return {.pointer = value}; }
};

class GameFormatArguments {
public:
    explicit GameFormatArguments(const GameFormatArgument* values) : values(values) {}
    unsigned Word();
    std::uint64_t Integer64();
    double Number();
    const void* Pointer();
#if defined(__i386__)
    static GameFormatArguments Legacy(const char* values) {
        GameFormatArguments result(nullptr);
        result.legacy = values;
        return result;
    }
#endif
private:
    const GameFormatArgument* values;
#if defined(__i386__)
    const char* legacy = nullptr;
#endif
};

struct GameFormatSink {
    char* buffer;
    int limit;
    unsigned char console;
    unsigned char unused[3];
    unsigned char level;
};
#if defined(__i386__)
static_assert(sizeof(GameFormatSink) == 16);
static_assert(offsetof(GameFormatSink, console) == 8);
static_assert(offsetof(GameFormatSink, level) == 12);
#endif

class GameFormatConsole {
public:
    virtual void SetLevel(unsigned char) = 0;
    virtual void Append(char) = 0;
    virtual void FlushPending() = 0;
};

// The pointer cells and locale bytes remain live across output/reentrancy.
// Console output requires its real owner; buffer-only calls do not use it.
struct GameFormatEnvironment {
    const char* const& negativeInfinity;
    const char* const& positiveInfinity;
    const char* const& nan;
    const char* const& nullString;
    const char* const& badPointer;
    const unsigned char& decimalPoint;
    const unsigned char& separator;
    const signed char& groupSize;
    bool (*readable)(const void*);
    GameFormatConsole* console = nullptr;
};
struct GameFormatStatistics { float elapsed; unsigned calls; };
struct GameFormatTiming {
    time::CounterCalibration& counter;
    GameFormatStatistics& statistics;
    char* packageText;
};

// 462A80, including the game's b/z/v/$ conversions and bounded emission.
// Supply timing for %v when its nested VSPrintf accounting is observable.
int FormatGameText(GameFormatSink&, const char*, GameFormatArguments&,
                   const GameFormatEnvironment&, GameFormatTiming* = nullptr);
// 4643D0, including nested vector calls, QPC accounting and FE buffer limit.
int FormatGameString(char*, const char*, GameFormatArguments&,
                     const GameFormatEnvironment&, GameFormatTiming&);
// Existing mutable algorithm tokens/locale, shared with the i686 entry.
GameFormatEnvironment GameFormattingEnvironment(bool (*readable)(const void*),
                                                GameFormatConsole* console = nullptr);
GameFormatStatistics& GameFormattingStatistics();
} // namespace nfs::memory
