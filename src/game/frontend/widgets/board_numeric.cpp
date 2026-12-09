#include "game/frontend/widgets/board_numeric.h"
#include "game/frontend/animation/elapsed_time.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/f32_nan_selection.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cstdio>
#include <cstdint>
namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::frontend {
namespace {
using N = math::Calculation;
using Word = unsigned __attribute__((may_alias));
float CopyFloat(const volatile float& value) { volatile N wide = value; return math::StoreCalculation32(wide); }
template<class Real> N Binary(N a, float b, bool subtract) {
    N result = math::RoundCalculation<Real>(subtract ? a - N(b) : a * N(b));
#if defined(__x86_64__)
    if (std::isnan(a) && std::isnan(b)) result = std::bit_cast<float>(math::SelectLoadedFloatNaN(
        std::bit_cast<unsigned>(static_cast<float>(a)), std::bit_cast<unsigned>(b),
        std::bit_cast<unsigned>(static_cast<float>(result))));
#endif
    return result;
}
}
volatile float& NativeLeaderBoard::Mark(unsigned row, int index) {
    using Float = float __attribute__((may_alias));
    const unsigned offset = row * 0x78u + 0x14u + static_cast<unsigned>(index) * 4u;
    return *reinterpret_cast<volatile Float*>(reinterpret_cast<std::uintptr_t>(rows.data()) + std::bit_cast<int>(offset));
}
void NativeLeaderBoard::SelectUnless(void* const volatile& art, unsigned script) {
    if (!publication.Matches(art, script)) publication.Select(art, script);
}
const char* NativeLeaderBoard::Name(unsigned key, bool fallback) {
    const char* result = runtime.Lookup(key, fallback);
    if (!fallback && !result) result = runtime.Lookup(0x9bb9ccc3u, false);
    return result;
}
void NativeLeaderBoard::Advance() {
    const int next = std::bit_cast<int>(static_cast<unsigned>(countdown) - 1u);
    countdown = next;
    if (next > 0 || racers <= 0) return;
    bool flipped = false;
    unsigned index = 0;
    do {
        if (index >= 4) break;
        if (countdown == 0) publication.Select(captions[index], 0x33113acu);
        else if (publication.Matches(captions[index], 0x33113acu) &&
            !publication.Held(captions[index], 0x33113acu) &&
            !publication.Matches(captions[index], 0x5079c8f8u)) {
            publication.Select(captions[index], 0x5079c8f8u); flipped = true;
        }
        ++index;
    } while (static_cast<int>(index) < racers);
    if (flipped) { const unsigned char nextAlternate = alternate == 0; countdown = 90; alternate = nextAlternate; }
}
void NativeLeaderBoard::Caption(unsigned index) {
    auto& row = rows[index];
    if (!alternate) {
        publication.Text(captions[index], text.text, row.name);
        const int number = std::bit_cast<int>(static_cast<unsigned>(row.numberBits));
        publication.Integer(numbers[index], text.integer, number); return;
    }
    if (row.isBusted || row.isKoed) {
        const char* const message = Name(row.isBusted ? 0x532b5186u : 0x5d82dba2u, false);
        publication.Text(captions[index], text.text, message); return;
    }
    math::WithPrecision([&]<class Real>() {
        unsigned kind;
        if (runtime.RaceType(kind) && kind == 5) {
            N speed = row.totalPoints;
            unsigned units = 0x8569a25fu;
            if (!runtime.SpeedUnits()) {
                speed = Binary<Real>(speed, *scales.kmhToMps, false);
                units = 0x8569ab44u;
                speed = Binary<Real>(speed, *scales.mphPerMps, false);
            }
            const char* const name = Name(units, false);
            publication.Number(captions[index], text.speed, static_cast<double>(speed), name); return;
        }
        const int centre = player;
        if (static_cast<int>(index) == centre) { publication.Text(captions[index], text.player, nullptr); return; }
        N limit = runtime.TrackLength();
        unsigned units = 0xe2078322u;
        if (!runtime.SpeedUnits()) { limit = Binary<Real>(limit, *scales.distance, false); units = 0x2e8496b1u; }
        const bool behind = !(row.progress >= rows[static_cast<unsigned>(centre)].progress);
        const char* const name = Name(units, true);
        const float first = behind ? rows[static_cast<unsigned>(centre)].progress : row.progress;
        const float second = behind ? row.progress : rows[static_cast<unsigned>(centre)].progress;
        const N gap = Binary<Real>(N(first), second, true);
        const N fraction = Binary<Real>(gap, *scales.hundredth, false);
        N amount = math::RoundCalculation<Real>(fraction * limit);
#if defined(__x86_64__)
        if (std::isnan(fraction) && std::isnan(limit)) amount = std::bit_cast<float>(math::SelectLoadedFloatNaN(
            std::bit_cast<unsigned>(static_cast<float>(fraction)), std::bit_cast<unsigned>(static_cast<float>(limit)),
            std::bit_cast<unsigned>(static_cast<float>(amount))));
#endif
        publication.Number(captions[index], behind ? text.behind : text.ahead, static_cast<double>(amount), name);
    });
}
void NativeLeaderBoard::Update(BoardSubject* const volatile& argument) {
    BoardSubject* subject = argument;
    if (subject->Status(5)) {
        SelectUnless(group, 0x1744b3u); Advance();
        if (racers > 1) {
            unsigned i = 0;
            do { if (i >= 4) break; Caption(i++); } while (static_cast<int>(i) < racers);
        }
        const int count = racers;
        for (unsigned i = count <= 1 ? 0u : static_cast<unsigned>(count); i < 4; ++i) {
            publication.Hide(captions[i]); publication.Hide(numbers[i]); publication.Hide(headsets[i]); publication.Hide(backing[i]);
        }
        for (unsigned i = 0; i < 4; ++i) SelectUnless(backing[i], static_cast<int>(i) == player ? 0x249db7b7u : 0x1744b3u);
        subject = argument;
    } else SelectUnless(group, 0x16a259u);
    if (splitPending && ShowSplitTime(subject)) splitPending = 0;
}
unsigned char NativeLeaderBoard::ShowSplitTime(BoardSubject* const volatile& argument) {
    BoardSubject* const subject = argument;
    if (subject->Status(16) == 4) { splitPending = 0; return 0; }
    BoardNoticeSink* const sink = subject->Notice();
    if (!sink || sink->Busy()) return 0;
    unsigned kind;
    int divisor = 50;
    if (runtime.RaceType(kind) && kind == 0) divisor = 25;
    else if (runtime.RaceMode() == 4) divisor = 25;
    const int centre = player;
    const unsigned other = centre == 0 ? 1u : static_cast<unsigned>(centre);
    return math::WithPrecision([&]<class Real>() -> unsigned char {
        const int index = math::IntegerConversion::ToInt32(math::IntegerFloatProduct<Real>(laps, rows[other].progress)) / divisor;
        const float gap = math::StoreCalculation32(Binary<Real>(N(Mark(other, index)), Mark(0, index), true));
        int ticks = math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(Binary<Real>(N(gap), *scales.ticks, false) + N(*scales.half)));
        char split[16]; FormatElapsedTimeText(ticks, split, 4);
        const bool leading = player == 0;
        const char* const name = Name(0x7771a159u, true);
        char line[32]; std::snprintf(line, sizeof(line), leading ? text.splitLeading : text.splitTrailing, name, split);
        sink->Publish(line, leading ? 0xa19bb14cu : 0x5230faf6u, 0, 0); return 1;
    });
}
unsigned char NativeLeaderBoard::ShowLapTime(BoardSubject* const volatile& argument) {
    BoardNoticeSink* const sink = argument->Notice();
    if (!sink || sink->Busy()) return 0;
    return math::WithPrecision([&]<class Real>() -> unsigned char {
        const float seconds = std::bit_cast<float>(static_cast<unsigned>(rows[static_cast<unsigned>(player)].lapTimeBits));
        int ticks = math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(Binary<Real>(N(seconds), *scales.ticks, false) + N(*scales.half)));
        char split[16]; FormatElapsedTimeText(ticks, split, 4);
        const char* const name = Name(0x7a6f9f0au, false);
        char line[32]; std::snprintf(line, sizeof(line), text.lap, name, split);
        sink->Publish(line, 0x8ab83edbu, str::Hash(text.lapIcon), 0x609f6b15u); return 1;
    });
}
void NativeLeaderBoard::SetRacerTotalPoints(const volatile int& incoming, const volatile float& value) {
    const int index = incoming; if (index >= 4) return; rows[static_cast<unsigned>(index)].totalPoints = CopyFloat(value);
}
void NativeLeaderBoard::SetRacerProgress(const volatile int& incoming, const volatile float& value, const volatile unsigned& bits) {
    const int index = incoming; if (index >= 4) return;
    if (value > 0 && value < 100) math::WithPrecision([&]<class Real>() {
        const int count = laps;
        const int wanted = math::IntegerConversion::ToInt32(math::IntegerFloatProduct<Real>(count, value));
        const int current = math::IntegerConversion::ToInt32(math::IntegerFloatProduct<Real>(count, rows[static_cast<unsigned>(index)].progress));
        if (wanted > current) {
            unsigned kind;
            if (runtime.RaceType(kind)) {
                const int divisor = kind == 1 || kind == 3 ? 50 : kind == 0 || kind == 4 ? 25 : 0;
                if (divisor && wanted % divisor == 0) {
                    volatile float& mark = Mark(static_cast<unsigned>(index), wanted / divisor);
                    if (mark == 0) {
                        *reinterpret_cast<volatile Word*>(&mark) = bits;
                        const int centre = player;
                        if (index == (centre ? centre : 1)) splitPending = 1;
                    }
                }
            }
        }
    });
    rows[static_cast<unsigned>(index)].progress = CopyFloat(value);
}
void NativeLeaderBoard::SetRacerLapsCompleted(const volatile int& incoming, const volatile int& lap, const volatile unsigned& value, BoardSubject* const volatile& subject) {
    const int index = incoming; if (index >= 4) return;
    const int heldLap = lap;
    if (heldLap > 0 && heldLap < laps && heldLap > rows[static_cast<unsigned>(index)].lapsCompleted && index == player) ShowLapTime(subject);
    const unsigned heldValue = value;
    rows[static_cast<unsigned>(index)].lapsCompleted = heldLap;
    rows[static_cast<unsigned>(index)].lapTimeBits = heldValue;
}
int NativeMilestoneBoard::Count(bool completed) const {
    const int held = count; int result = 0;
    for (int i = 0; i < held; ++i) if ((rows[static_cast<unsigned>(i)].complete != 0) == completed) ++result;
    return result;
}
int NativeMilestoneBoard::FirstIncomplete() const {
    const int held = count;
    for (int i = 0; i < held; ++i) if (!rows[static_cast<unsigned>(i)].complete) return i;
    return 0;
}
int NativeMilestoneBoard::NextIncomplete() const {
    int index = selected; const int held = count;
    if (held <= 0 || Count(false) <= 1) return index;
    do { index = std::bit_cast<int>(static_cast<unsigned>(index) + 1u); if (index >= held) index = 0; } while (rows[static_cast<unsigned>(index)].complete);
    return index;
}
void NativeMilestoneBoard::Unless(void* const volatile& art, unsigned script) { if (!publication.Matches(art, script)) publication.Select(art, script); }
void NativeMilestoneBoard::When(void* const volatile& art, unsigned asked, unsigned script) { if (publication.Matches(art, asked)) publication.Select(art, script); }
void NativeMilestoneBoard::SetGoal(const volatile unsigned& incoming, const volatile float& value) { const unsigned index = incoming; rows[index].goal = CopyFloat(value); }
void NativeMilestoneBoard::SetCurrentValue(const volatile int& incoming, volatile float& value) {
    if (value < 0) *reinterpret_cast<volatile Word*>(&value) = 0;
    const int index = incoming;
    auto& row = rows[static_cast<unsigned>(index)];
    if (value == row.currentValue) return;
    row.currentWord = *reinterpret_cast<const volatile Word*>(&value);
    if (row.complete) return;
    const unsigned key = row.type; if (key == 0x33fa23au || key == 0x5392e4fdu) return;
    selected = index;
    publication.Select(backing[static_cast<unsigned>(index)], 0x3826a28u);
    publication.Select(header, 0x3826a28u); publication.Select(detail, 0xd6c950a0u);
    started = runtime.Ticks();
}
void NativeMilestoneBoard::Update() {
    if (!inPursuit || count <= 0) {
        void* const art = info; started = 0;
        if (publication.Matches(art, 0x5079c8f8u)) publication.Select(info, 0x33113acu);
        When(total, 0x5079c8f8u, 0x33113acu); return;
    }
    const int incomplete = Count(false);
    if (incomplete > 0) { When(header, 0x16a259u, 0x1ca7c0u); When(detail, 0x16a259u, 0x1ca7c0u); }
    else { Unless(header, 0x16a259u); Unless(detail, 0x16a259u); }
    Unless(info, 0x5079c8f8u); Unless(total, 0x5079c8f8u);
    const int completed = count > 0 ? Count(true) : 0;
    publication.Integer(completedLabel, text.integer, completed);
    if (incomplete > 1) {
        const int stamp = started;
        if (!stamp || stamp == 0x7fffffff) { started = runtime.Ticks(); selected = FirstIncomplete(); }
        else {
            const int initial = started, now = runtime.Ticks();
            const int elapsed = std::bit_cast<int>(static_cast<unsigned>(now) - static_cast<unsigned>(initial));
            const bool passed = math::WithPrecision([&]<class Real>() { return math::IntegerFloatProduct<Real>(elapsed, *scales.clockScale) >= N(*scales.delay); });
            if (passed) {
                if (publication.Matches(detail, 0x1ca7c0u)) publication.Select(detail, 0xaff37f61u);
                else if (publication.Matches(detail, 0xaff37f61u) && !publication.Held(detail, 0xaff37f61u)) {
                    publication.Select(detail, 0xd6c950a0u); started = runtime.Ticks(); selected = NextIncomplete();
                }
            }
        }
    } else selected = incomplete == 1 ? FirstIncomplete() : -1;
    for (int i = 0; i < 4; ++i) {
        if (i < count && i == selected) { if (!publication.Matches(backing[i], 0x249db7b7u) && !publication.Held(backing[i], 0x3826a28u)) publication.Select(backing[i], 0x249db7b7u); }
        else Unless(backing[i], 0x1744b3u);
    }
    // Shared color/text scratch: grouped binary32 pairs can exceed 31 bytes.
    alignas(unsigned) unsigned char scratch[512];
    for (int i = 0; i < 4; ++i) {
        if (i >= count) { Unless(icons[i], 0x16a259u); continue; }
        Unless(icons[i], 0x1ca7c0u);
        const unsigned texture = rows[static_cast<unsigned>(i)].iconHash;
        publication.Texture(icons[i], texture);
        const int held = count;
        const float alpha = i >= held || rows[static_cast<unsigned>(i)].complete ? .25f : 1.f;
        auto* channels = reinterpret_cast<FEColorChannels*>(scratch);
        publication.Color(icons[i], channels);
        const unsigned packed = channels->PackClamped() & 0xffffffu;
        const int scaled = math::WithPrecision([&]<class Real>() { return math::IntegerConversion::ToInt32(Binary<Real>(N(alpha), *scales.alpha, false)); });
        publication.PackedColor(icons[i], packed | (static_cast<unsigned>(static_cast<unsigned char>(scaled)) << 24));
    }
    const int index = selected;
    if (index >= 0) {
        auto& row = rows[static_cast<unsigned>(index)];
        const unsigned limit = row.goalWord, amount = row.currentWord, key = row.type;
        DescribeMilestone(wording, reinterpret_cast<char*>(scratch), key, amount, limit, 1);
        publication.Text(description, text.text, reinterpret_cast<char*>(scratch));
    }
}
} // namespace nfs::frontend
