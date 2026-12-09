#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/original_data/misc_sound_name.h"
#include "game/time/published_clock_ticks.h"
#include "game/render/scene/scene_view_layout.h"
#include "game/frontend/widgets/feobject.h"
#include "core/field.h"
#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/map/radardetector.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::frontend {
bool Matches_514da0(const void* object, const void* expected);
void NFS_THISCALL Hermes_Message_Deliver(void* self);
void PublishTurn_514e20(void* self, float angle);
}  // namespace nfs::frontend
namespace nfs::message {
void* NFS_THISCALL MMiscSound_MMiscSound(void* self, unsigned payload);
}  // namespace nfs::message


// 0x00566170 -- slot 5 of vtable_008A1F2C: one refresh of a dial that has a
// needle, four widgets around it and a blink that fades back in on a timer.
//
// thiscall with one stack word and `ret 0x4`; the word is never read. The
// frame is `sub esp,0x1c` and holds two things: the two-word pair handed to
// 0x00524C00 twice over, and the 0x14-byte message frame the sound is sent
// through.
//
// Every widget is driven through the same pair the rest of this screen uses --
// 0x00514DA0 asks whether the element wears a state, 0x00514D10 puts one on --
// and the shapes are not all `if (!wearing) put`: two of them are `if (wearing
// a) put b`, and one asks about a SECOND element (+0x4C) before it decides
// what to put on the first (+0x38). That asymmetry is in the original and is
// kept.
//
// Three x87 readings are worth naming.
//
// The blink at +0x60 is raised by a tenth with `fst` and not `fstp`: the
// narrowed tenth goes into the field and the WIDE sum stays on the stack for
// the comparison against one. Written as one variable that would clamp by the
// rounded value, which is not what the original does.
//
// The wait is a product on both sides and the two products are built in the
// wrong order on purpose: the limit -- +0x54 or a tenth, whichever is larger
// -- is put on the stack at 0x005663A8 and stays there through the +0x68 fix
// and the whole blink, and only at 0x00566417, after `fxch`, is it multiplied
// by 1.5 and compared with the elapsed ticks scaled by 0.00025. `test ah,0x5`
// with `jp` leaves on a strict `<`, so the sound is sent when the limit times
// 1.5 is still under the elapsed time.
//
// The needle angle is 57.29578 -- one radian in degrees -- times +0x58, and it
// reaches 0x00514E20 through `fstp DWORD PTR [esp]`, so it is narrowed by the
// argument slot and not before it.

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

float Constant(unsigned address) { return Global<const float>(address); }

const void* Key(unsigned value) { return reinterpret_cast<const void*>(value); }

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);      // 0.0f
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);       // 1.0f
constexpr auto kTenth = NFS_DATA_LOCATION(rdata_0089F24C);     // 0.1f
constexpr auto kFloor = NFS_DATA_LOCATION(data_008F3AA8);     // 0.1f, the lower end of the wait
constexpr auto kAndAHalf = NFS_DATA_LOCATION(sharedFrontendAndMathFloat1p5);  // 1.5f
constexpr auto kTickScale = NFS_DATA_LOCATION(sharedQuarterMillisecond);  // 0.00025f
constexpr auto kDegrees = NFS_DATA_LOCATION(sharedDegreesPerRadian);    // 57.29578f
constexpr auto kTicks = NFS_DATA_LOCATION(publishedWorldClockTicks);
constexpr auto kRegistry = NFS_DATA_LOCATION(bss_0091CF90);
constexpr auto kSoundName = NFS_DATA_LOCATION(miscSoundName);  // "Snd"

// 0x00514DA0 and 0x00514D10, ours -- frontend/recordat.cpp. cdecl, plain `ret`.
using MatchesFn = bool(const void* element, const void* expected);
// 0x00524C00, ours -- frontend/handle.cpp, the <false> half of the pair.
// cdecl, plain `ret`.
using StorePairFn = void(void* element, const unsigned* pair, unsigned index);
// 0x00514E20, ours -- frontend/hudobjects.cpp and its neighbours. cdecl,
// plain `ret`.
using TurnFn = void(void* element, float angle);
// 0x005CC240, ours -- core/hash.cpp. cdecl, plain `ret`.
using HashFn = unsigned(const char* text);
// 0x00469DA0, ours -- message/construct.cpp. thiscall, `ret 0x4`.
using MakeEventFn = void* NFS_THISCALL(void* frame, unsigned payload);
// 0x0065FAF0, ours -- frontend/band65faf0.cpp. thiscall, plain `ret`.
using SendFn = void NFS_THISCALL(void* event);

bool Matches(void* element, unsigned key) {
    return ::nfs::Named<MatchesFn>(&::nfs::frontend::Matches_514da0)(element, Key(key));
}

void Select(void* element, unsigned key) {
    ::nfs::frontend::FEObject::SelectScriptByHash(
        reinterpret_cast<::nfs::frontend::FEObject*>(element), key, 1);
}

void SelectUnlessMatching(void* element, unsigned key) {
    if (!Matches(element, key)) {
        Select(element, key);
    }
}

// The byte pair that decides which of the two spellings every branch of this
// body takes. It is asked four times over and always the same way round.
bool Held(void* self) {
    auto* const radar = static_cast<::nfs::frontend::RadarDetector*>(self);
    return radar->field_64 != 0 &&
           radar->field_65 == 0;
}

void PlaceNeedle(void* self, const unsigned* pair) {
    auto* const radar = static_cast<::nfs::frontend::RadarDetector*>(self);
    ::nfs::CodeAt<StorePairFn>(0x00524c00u)(radar->field_3c, pair, 0);
    ::nfs::CodeAt<StorePairFn>(0x00524c00u)(radar->field_40, pair, 0);
}

// 0x00566602: the dial is not running. The stamp is put back to nought unless
// it is already nought or the never-set 0x7FFFFFFF, and the needle goes home.
void Rest(void* self) {
    auto* const radar = static_cast<::nfs::frontend::RadarDetector*>(self);
    if (At<int>(self, 0x68) != 0 && At<int>(self, 0x68) != 0x7fffffff) {
        At<int>(self, 0x68) = 0;
    }

    unsigned pair[2];
    pair[0] = 0u;
    pair[1] = 0x3f800000u;
    PlaceNeedle(self, pair);

    SelectUnlessMatching(radar->field_44, 0x0016a259u);
    SelectUnlessMatching(radar->field_48, 0x001744b3u);
}

// 0x00566426: the blink is reset and the sound named by "Snd" is sent. The
// hash is worked out before the message is built, which is the order the
// original works in -- 0x00469DA0 is a replacement of ours, and running it
// first would put a call between the two.
void SendChime(void* self, int now) {
    At<int>(self, 0x68) = now;
    ::nfs::StoreWord(self, 0x60, 0x3e99999au);  // 0.3f

    const unsigned name = ::nfs::Named<HashFn>(&::nfs::HashString)(
        reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kSoundName)));

    unsigned char frame[0x14];
    void* const event = ::nfs::Named<MakeEventFn>(&::nfs::message::MMiscSound_MMiscSound)(frame, 0u);
    At<unsigned>(event, 4) = name;
    ::nfs::Named<SendFn>(&::nfs::frontend::Hermes_Message_Deliver)(event);
}

}  // namespace

void NFS_THISCALL RadarDetector_Update(void* self, void* argument) {
    auto* const radar = static_cast<::nfs::frontend::RadarDetector*>(self);
    static_cast<void>(argument);

    void* const registry = At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kRegistry)), 0x10);
    if (::nfs::render::SceneViewLayout::RequestedCameraMode() == 2u &&
        At<unsigned char>(registry, 0x39) != 0) {
        SelectUnlessMatching(radar->field_4c, 0x0016a259u);
        if (Held(self)) {
            SelectUnlessMatching(radar->field_38, 0x0016a259u);
        } else {
            SelectUnlessMatching(radar->field_38, 0x001744b3u);
        }
        SelectUnlessMatching(radar->field_50, 0x5079c8f8u);
    } else {
        SelectUnlessMatching(radar->field_50, 0x0016a259u);
        if (Held(self)) {
            if (Matches(radar->field_4c, 0x001744b3u)) {
                Select(radar->field_4c, 0x0016a259u);
            } else if (!Matches(radar->field_4c, 0x033113acu) &&
                       !Matches(radar->field_4c, 0x0016a259u)) {
                Select(radar->field_4c, 0x033113acu);
            }
            // The second element asks about the FIRST one on its last leg.
            if (Matches(radar->field_38, 0x001744b3u)) {
                Select(radar->field_38, 0x0016a259u);
            } else if (!Matches(radar->field_38, 0x033113acu) &&
                       !Matches(radar->field_4c, 0x0016a259u)) {
                Select(radar->field_38, 0x033113acu);
            }
        } else {
            SelectUnlessMatching(radar->field_4c, 0x5079c8f8u);
            SelectUnlessMatching(radar->field_38, 0x5079c8f8u);
        }
    }

    if (!(Wide(radar->field_54) > Constant(NFS_LOCATION_ADDRESS(kZero))) || Held(self)) {
        Rest(self);
        return;
    }

    const long double limit = (Wide(radar->field_54) > Constant(NFS_LOCATION_ADDRESS(kFloor)))
                                  ? Wide(radar->field_54)
                                  : Constant(NFS_LOCATION_ADDRESS(kFloor));

    if (At<int>(self, 0x68) == 0 || At<int>(self, 0x68) == 0x7fffffff) {
        At<int>(self, 0x68) = Global<int>(NFS_LOCATION_ADDRESS(kTicks));
    }

    // `fst` and not `fstp`: the field takes the rounded sum, the comparison
    // keeps the wide one.
    const long double raised = Wide(At<float>(self, 0x60)) + Constant(NFS_LOCATION_ADDRESS(kTenth));
    ::nfs::StoreWord(self, 0x60, static_cast<float>(raised));
    if (raised > Constant(NFS_LOCATION_ADDRESS(kOne))) {
        ::nfs::StoreWord(self, 0x60, 0x3f800000u);
    }

    const int now = Global<int>(NFS_LOCATION_ADDRESS(kTicks));
    const int elapsed = now - At<int>(self, 0x68);
    if (limit * Constant(NFS_LOCATION_ADDRESS(kAndAHalf)) <
        static_cast<long double>(elapsed) * Constant(NFS_LOCATION_ADDRESS(kTickScale))) {
        SendChime(self, now);
    }

    unsigned pair[2];
    pair[0] = At<unsigned>(self, 0x60);
    pair[1] = 0x3f800000u;
    PlaceNeedle(self, pair);

    ::nfs::Named<TurnFn>(&::nfs::frontend::PublishTurn_514e20)(
        radar->field_44,
        static_cast<float>(Wide(radar->field_58) * Constant(NFS_LOCATION_ADDRESS(kDegrees))));

    const unsigned state =
        (radar->field_5c == 2) ? 0xfa44e387u : 0x001744b3u;
    SelectUnlessMatching(radar->field_44, state);
    SelectUnlessMatching(radar->field_48, state);
    SelectUnlessMatching(radar->field_3c, state);
    SelectUnlessMatching(radar->field_40, state);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00566170, nfs::frontend::RadarDetector_Update);
NFS_DIAGNOSTIC_CODE(0x00566170, nfs::frontend::RadarDetector_Update);
