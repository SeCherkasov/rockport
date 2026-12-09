#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/race/status/race_publication.h"
#include "game/sim/registered_interface.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/race/parameters/race_parameters.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/timeextension.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
int NFS_THISCALL HasValue_466bf0(const void* self);
long double NFS_THISCALL RemainingTime_5fe090(void* self);
unsigned NFS_REGPARM3 FindByHash(unsigned unused_eax, unsigned key);
void* NFS_THISCALL FormatElapsedTime_6547a0(void* self, void* sink, unsigned flags);
void* NFS_THISCALL StoreScaled_51a0a0(void* self, float value);
}  // namespace nfs::frontend
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str



// 0x0057B780, 866 bytes, slot 34 of vtable_008A23F8 -- thiscall with one stack
// word and `ret 0x4`. The word is the screen the sentences go to, and the
// original also hands its own frame slot ON to 0x005790E0 by address, which is
// why the parameter's address is taken below.
//
// The whole body runs only in one kind of race: the global at 0x0091E000 has
// to carry a subject at +0x1968 and 0x005FAA20 has to answer 4 for it.
//
// Three fields carry the state. +0x40 is a bonus just won, and while it is
// above nothing the body does only that: it spells the seconds out and posts
// them with the plus sign, then clears the field. +0x3C is the time left, and
// +0x44 is which of the four sentences is standing, kept as its own key so a
// sentence is not posted twice. +0x48 and +0x4C are stamps of the tick counter
// at 0x00925AE8, and both are read back through the same quarter-millisecond
// constant against two seconds.
//
// The thresholds are 10.0 and 5.0, and the pair of tests on 10.0 at 0x0057B8F9
// and 0x0057B923 are NOT one test written twice: the first is `test ah,0x41`
// with `jne`, whose fall-through is strict ordered "greater", and the second is
// the same mask with `jp`, which takes "greater" AND unordered away together.
// Written as `>` and `<=` in that order they answer the same on a NaN.
//
// The third test on 10.0, at 0x0057B9B8, is reached only from inside the arm
// that already proved the time is at or under it. The original still makes it
// and so does this.
//
// The icon is hashed from its name on every post the original makes -- twice
// in the worst case -- and is written the same way.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) { return value; }

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

constexpr auto kRace = [] { return ::nfs::race::PublishedRaceStatus::Address(); };
constexpr auto kTicks = NFS_DATA_LOCATION(publishedWorldClockTicks);

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);    // 0.0
constexpr auto kHalf = NFS_DATA_LOCATION(sharedGeneralHalf);    // 0.5
constexpr auto kScale = NFS_DATA_LOCATION(sharedFloat4000);   // 4000.0
constexpr auto kTick = NFS_DATA_LOCATION(sharedQuarterMillisecond);    // 0.00025, a tick in seconds
constexpr auto kHold = NFS_DATA_LOCATION(earlySharedFloatTwo);   // 2.0, how long a sentence stands
constexpr auto kLate = NFS_DATA_LOCATION(earlySharedFloatTen);    // 10.0
constexpr auto kSoon = NFS_DATA_LOCATION(rdata_0089F298);    // 5.0

constexpr auto kGained = NFS_DATA_LOCATION(rdata_008A0D90);     // "%s\n+%s"
constexpr auto kTimerIcon = NFS_DATA_LOCATION(rdata_008A0D98);  // "TIMER_ICON"
constexpr auto kUrgent = NFS_DATA_LOCATION(rdata_008A0DB4);     // "%s!\n%s"
constexpr auto kPlain = NFS_DATA_LOCATION(twoLineTextFormat);      // "%s\n%s"

constexpr unsigned kWarned = 0x821e6378u;
constexpr unsigned kPressed = 0x4f79cba2u;
constexpr unsigned kPlainKey = 0x8ab83edbu;

// 0x005FAA20: which kind of race this is. thiscall, bare `ret`. Ours:
// nfs::frontend::RaceTypeId_5faa20.

// 0x005FE090: what is left on the clock, at the coprocessor's own width.
// thiscall, bare `ret`. Ours: nfs::frontend::RemainingTime_5fe090.
using RemainingFn = long double NFS_THISCALL(void* self);

// 0x005D59F0: the value a key stands for. thiscall, `ret 0x4`. Ours:
// nfs::stl::SortedFindValue8.
using FindValueFn = void* NFS_THISCALL(void* self, unsigned key);

// 0x0056BB80 and 0x0056BC60: a wording by its hash, and the same with the
// fallback built in. Ours: nfs::frontend::FindByHash and FindOrFallback.
using FindByHashFn = unsigned NFS_REGPARM3(unsigned unused_eax, unsigned key);
using FindOrFallbackFn = unsigned(unsigned key);

// 0x006547A0: a count of ten-millisecond ticks spelled into a buffer.
// thiscall, `ret 0x8`. Ours: nfs::frontend::FormatElapsedTime_6547a0.
using SpellFn = void* NFS_THISCALL(void* self, void* sink, unsigned flags);

// 0x0051A0A0: a float scaled and truncated into the word at +0x0. thiscall,
// `ret 0x4`. Ours: nfs::frontend::StoreScaled_51a0a0.
using StoreScaledFn = void* NFS_THISCALL(void* self, float value);

// 0x00466BF0: is the stamp set at all? thiscall, bare `ret`. Ours:
// nfs::frontend::HasValue_466bf0.
using HasValueFn = int NFS_THISCALL(const void* self);

// 0x004647E0 and 0x00460BF0: the sentence and the icon's hash. Ours:
// nfs::memory::Format_4647e0 and nfs::str::Hash.
using FormatFn = int(char* out, unsigned size, const char* format, ...);
using HashFn = unsigned(const char* text);

// Slot 0x20 of the screen's table, slot 0xC of the board's, and slot 0x4 that
// posts a sentence: all real tables -- two dereferences, object in ecx.
using SourceFn = void* NFS_THISCALL(void* self);
using BusyFn = unsigned char NFS_THISCALL(void* self);
using PostFn = void NFS_THISCALL(void* self, const char* sentence,
                                 unsigned first, unsigned key, unsigned icon,
                                 unsigned where, unsigned kind);

inline void* Slot(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<void**>(table + offset);
}

inline void* Source(void* screen) {
    return reinterpret_cast<SourceFn*>(Slot(screen, 0x20))(screen);
}


}  // namespace

void NFS_THISCALL TimeExtension_Update(void* self, void* screen) {
    auto* const timeextension = static_cast<::nfs::frontend::TimeExtension*>(self);
    void* const race = Global<void*>(NFS_LOCATION_ADDRESS(kRace));
    void* const subject = At<void*>(race, 0x1968);
    if (subject == nullptr) {
        return;
    }
    if (static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(subject)->RaceType()) != 4) {
        return;
    }

    if (At<float>(self, 0x40) > Constant(NFS_LOCATION_ADDRESS(kZero))) {
        void* const board = ::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(Source(screen), 0x4), CodeAddress(0x005650b0u));
        if (board == nullptr) {
            return;
        }
        if (reinterpret_cast<BusyFn*>(Slot(board, 0xc))(board) != 0) {
            return;
        }

        At<unsigned>(self, 0x48) = Global<unsigned>(NFS_LOCATION_ADDRESS(kTicks));
        int spent = ::nfs::math::IntegerConversion::ToInt32(
            (::nfs::Named<RemainingFn>(&::nfs::frontend::RemainingTime_5fe090)(Global<void*>(NFS_LOCATION_ADDRESS(kRace))) -
             Wide(At<float>(self, 0x40))) *
                Constant(NFS_LOCATION_ADDRESS(kScale)) +
            Constant(NFS_LOCATION_ADDRESS(kHalf)));
        char text[0x10];
        ::nfs::Named<SpellFn>(&::nfs::frontend::FormatElapsedTime_6547a0)(&spent, text, 4u);

        unsigned wording =
            ::nfs::Named<FindByHashFn>(&::nfs::frontend::FindByHash)(0, 0x1c074e14u);
        if (wording == 0u) {
            wording = ::nfs::Named<FindByHashFn>(&::nfs::frontend::FindByHash)(0, 0x9bb9ccc3u);
        }

        char sentence[0x40];
        ::nfs::CodeAt<FormatFn>(0x004647e0u)(sentence, 0x40u, Text(NFS_LOCATION_ADDRESS(kGained)),
                                             wording, text);
        reinterpret_cast<PostFn*>(Slot(board, 0x4))(
            board, sentence, 0u, kPlainKey,
            ::nfs::Named<HashFn>(&::nfs::str::Hash)(Text(NFS_LOCATION_ADDRESS(kTimerIcon))), 0x609f6b15u,
            3u);
        ::nfs::StoreWord<unsigned>(self, 0x40, 0u);
        return;
    }

    // 0x0057B891. The counter is read once here and, on one path only, again.
    unsigned now = Global<unsigned>(NFS_LOCATION_ADDRESS(kTicks));
    const int standing = At<int>(self, 0x48);
    if (standing != 0 && standing != 0x7fffffff) {
        const int since = static_cast<int>(now) - standing;
        if (static_cast<long double>(since) * Constant(NFS_LOCATION_ADDRESS(kTick)) >=
            Constant(NFS_LOCATION_ADDRESS(kHold))) {
            At<unsigned>(self, 0x48) = 0u;
            At<unsigned>(self, 0x4c) = Global<unsigned>(NFS_LOCATION_ADDRESS(kTicks));
            return;
        }
    }

    // 0x0057B8DA.
    if (!(timeextension->field_3c > Constant(NFS_LOCATION_ADDRESS(kZero)))) {
        return;
    }

    if (timeextension->field_3c > Constant(NFS_LOCATION_ADDRESS(kLate))) {
        const unsigned shown = timeextension->field_44;
        if (shown == kWarned || shown == kPressed) {
            timeextension->field_44 = 0u;
            now = Global<unsigned>(NFS_LOCATION_ADDRESS(kTicks));
        }
    }

    char sentence[0x40];
    if (timeextension->field_3c <= Constant(NFS_LOCATION_ADDRESS(kLate))) {
        int left = ::nfs::math::IntegerConversion::ToInt32(Wide(timeextension->field_3c) * Constant(NFS_LOCATION_ADDRESS(kScale)) +
                            Constant(NFS_LOCATION_ADDRESS(kHalf)));
        char text[0x10];
        ::nfs::Named<SpellFn>(&::nfs::frontend::FormatElapsedTime_6547a0)(&left, text, 4u);

        unsigned wording =
            ::nfs::Named<FindByHashFn>(&::nfs::frontend::FindByHash)(0, 0x862a0519u);
        if (wording == 0u) {
            wording = ::nfs::Named<FindByHashFn>(&::nfs::frontend::FindByHash)(0, 0x9bb9ccc3u);
        }
        ::nfs::CodeAt<FormatFn>(0x004647e0u)(sentence, 0x40u, Text(NFS_LOCATION_ADDRESS(kUrgent)),
                                             wording, text);

        if (timeextension->field_3c <= Constant(NFS_LOCATION_ADDRESS(kSoon))) {
            const unsigned shown = timeextension->field_44;
            if (shown == 0u || shown == kWarned) {
                timeextension->field_44 = kPressed;
            }
        } else {
            if (!(timeextension->field_3c <= Constant(NFS_LOCATION_ADDRESS(kLate)))) {
                return;
            }
            if (timeextension->field_44 == 0u) {
                timeextension->field_44 = kWarned;
            }
        }

        if (static_cast<::nfs::sim::RegisteredInterface*>(Source(screen))->FindAndPublishKey(
            ::nfs::CodeAddress(0x005650b0u), &screen) == 0) {
            return;
        }
        reinterpret_cast<PostFn*>(Slot(screen, 0x4))(
            screen, sentence, 1u, timeextension->field_44, 0u, 0u, 1u);
        return;
    }

    // 0x0057BA04.
    if (::nfs::Named<HasValueFn>(&::nfs::frontend::HasValue_466bf0)(&At<int>(self, 0x4c)) == 0) {
        timeextension->field_44 = 0u;
        return;
    }
    const int since = static_cast<int>(now) - At<int>(self, 0x4c);
    if (static_cast<long double>(since) * Constant(NFS_LOCATION_ADDRESS(kTick)) >= Constant(NFS_LOCATION_ADDRESS(kHold))) {
        At<unsigned>(self, 0x4c) = 0u;
        timeextension->field_44 = 0u;
        return;
    }

    // 0x0057BA3E.
    timeextension->field_44 = kPlainKey;
    int left = 0;
    ::nfs::Named<StoreScaledFn>(&::nfs::frontend::StoreScaled_51a0a0)(
        &left, static_cast<float>(::nfs::Named<RemainingFn>(&::nfs::frontend::RemainingTime_5fe090)(
                   Global<void*>(NFS_LOCATION_ADDRESS(kRace)))));
    char text[0x10];
    ::nfs::Named<SpellFn>(&::nfs::frontend::FormatElapsedTime_6547a0)(&left, text, 4u);

    const unsigned wording =
        ::nfs::CodeAt<FindOrFallbackFn>(0x0056bc60u)(0x171471b4u);
    ::nfs::CodeAt<FormatFn>(0x004647e0u)(sentence, 0x40u, Text(NFS_LOCATION_ADDRESS(kPlain)), wording,
                                         text);

    if (static_cast<::nfs::sim::RegisteredInterface*>(Source(screen))->FindAndPublishKey(
        ::nfs::CodeAddress(0x005650b0u), &screen) == 0) {
        return;
    }
    reinterpret_cast<PostFn*>(Slot(screen, 0x4))(
        screen, sentence, 1u, timeextension->field_44,
        ::nfs::Named<HashFn>(&::nfs::str::Hash)(Text(NFS_LOCATION_ADDRESS(kTimerIcon))), 0x609f6b15u, 3u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057b780, nfs::frontend::TimeExtension_Update);
NFS_DIAGNOSTIC_CODE(0x0057b780, nfs::frontend::TimeExtension_Update);
