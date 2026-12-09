#include "game/sim/world.h"
#include "game/string/original_data/split_record_addresses.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/types/fe_color_channels.h"
#include <cstring>

#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/widgets/tachometer.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool Matches_514da0(const void* object, const void* expected);
char Map_5687a0(int value);
void ElementExtent_515520(void* element, float* across, float* down);
void ElementOrigin_514fd0(void* element, float* across, float* down);
void PlaceElementOrigin_524cc0(void* element, float across, float down);
void PublishTurn_514e20(void* self, float angle);
void SetPair38_5155e0(void* self, unsigned first, unsigned second);
}  // namespace nfs::frontend


// 0x0057A6E0, slot 7 of vtable_008A2248 -- the per-frame update of a readout
// row. thiscall, `ret 0x4`; the one stack word it is given is never read.
//
// The thirty-two bytes it reserves are six locals and they can be told apart by
// the offsets alone: four words at +0x4, +0x8, +0xC and +0x10 for the
// measurements, and two sixteen-byte colours at +0x14 and +0x24. Two of the
// four measurement slots are handed to the same measuring call twice, so the
// order below matters: the value read at the end out of +0xC was put there by
// the FIRST call and never touched again, while +0x8 is written three times --
// by the first call, by the ratio, and by the last call.
//
// Two things here are not what the C++ would be if written freely:
//
//   the ratio at 0x0057A71F is rounded ONCE, where the original stores it. Its
//   three inputs are floats and its product is not: `fld; fdiv; fmul; fstp
//   DWORD` computes at eighty bits and narrows at the store, and at -O3 a
//   float-typed expression narrows nowhere at all. The `volatile float` slot
//   is the only way to ask for exactly one narrowing;
//
//   the same slot is then read back as a word and pushed as one. Written as a
//   float store and an unsigned read that is two types at one address, which
//   -O3 is free to reorder, so the word is taken with memcpy.
//
// The comparison at 0x0057A75E is `test ah,0x1` with `jne`. That mask takes C0
// alone, and C0 is set both for "less" and for "unordered", so refusing the
// jump is a plain `x >= y` with no negation: the fall-through arm is the one
// that runs when the value has reached the limit.

namespace nfs::frontend {
namespace {


long double Wide(float value) { return static_cast<long double>(value); }

unsigned Bits(float value) {
    unsigned word = 0;
    std::memcpy(&word, &value, sizeof word);
    return word;
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// 0x00514FD0 and 0x00515520 -- cdecl, three words, both answering a lead and an
// extent through pointers. Neither is ours.
using MeasureFn = void(void*, float*, float*);
// 0x00524CC0 -- cdecl, three words, the same pair by value. Not ours.
using SetPairFn = void(void*, float, float);

}  // namespace

// 0x0057A6E0, 537 bytes.
void NFS_THISCALL Tachometer_Update(void* self, unsigned unused) {
    auto* const tachometer = static_cast<Tachometer*>(self);
    (void)unused;

    // 0x006E8DF0 -- cdecl, no arguments; ours (nfs::sim::SimulationWorld::UserMode).
    if (::nfs::sim::SimulationWorld::UserMode() == 1) {
        float lead = 0.0f;
        float extent = 0.0f;
        float carried = 0.0f;
        float scratch = 0.0f;
        // The field at +0x40 is read afresh before each pair of calls, as the
        // original reads it -- into edx at 0x0057A6F4, into edi at 0x0057A70E
        // and into edi again at 0x0057A738.
        ::nfs::Named<MeasureFn>(&::nfs::frontend::ElementOrigin_514fd0)(tachometer->field_40,
                                                  &carried, &extent);

        // One narrowing, at the store the original makes.
        volatile float slot = static_cast<float>(Wide(tachometer->field_54) /
                                                 Wide(tachometer->scaleRpm) *
                                                 Wide(tachometer->field_70));
        extent = slot;

        void* const measured = tachometer->field_40;
        ::nfs::Named<MeasureFn>(&::nfs::frontend::ElementExtent_515520)(measured, &scratch, &lead);
        // 0x005155E0 -- cdecl, three words; ours (frontend::SetPair38_5155e0).
        // It takes the two words as words, which is what the original pushes.
        ::nfs::Named<void(void*, unsigned, unsigned)>(&::nfs::frontend::SetPair38_5155e0)(
            measured, Bits(extent), Bits(lead));

        void* const placed = tachometer->field_40;
        ::nfs::Named<MeasureFn>(&::nfs::frontend::ElementOrigin_514fd0)(placed, &scratch, &extent);
        ::nfs::Named<SetPairFn>(&::nfs::frontend::PlaceElementOrigin_524cc0)(placed, carried, extent);

        // 0x00514D10 -- cdecl, three words; ours (frontend::SelectEntryByKey).
        // The `push 0x1` stands above the branch and serves both arms.
        const unsigned key = (tachometer->field_54 >= tachometer->redlineRpm)
                                 ? 0x61d30442u
                                 : 0x001744b3u;
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(tachometer->field_40), key, 1);
    } else {
        // 0x0057A670 -- cdecl, two words, and it leaves its answer on the
        // register stack. The original narrows it at 0x0057A7A1, which is what
        // a float return type asks for here. Not ours.
        const float turn =
            ::nfs::CodeAt<float(float, float)>(0x0057a670u)(
                tachometer->field_54, tachometer->scaleRpm);
        // 0x00514E20 -- cdecl, two words; ours (frontend::PublishTurn_514e20).
        ::nfs::Named<void(void*, float)>(&::nfs::frontend::PublishTurn_514e20)(tachometer->field_40,
                                                       turn);
    }

    // Sixteen bytes each, four words apiece -- that is what 0x005B2D50 fills
    // and what 0x005B2D80 reads back.
    unsigned translucent[4] = {0, 0, 0, 0};
    unsigned opaque[4] = {0, 0, 0, 0};

    void* const label = tachometer->field_48;
    if (label != nullptr) {
        // 0x005687A0 -- cdecl, one word; ours (frontend::Map_5687a0). Its
        // answer is a signed byte and the original widens it with `movsx`
        // before pushing it into the variadic call.
        const char letter =
            ::nfs::Named<char(int)>(&::nfs::frontend::Map_5687a0)(tachometer->field_60);
        // 0x00515D70 -- cdecl, variadic. Ours now, widgets/fe_string_publication.cpp.
        ::nfs::frontend::FEString::Format(
            label, Text(NFS_AT(singleCharacterFormat)), static_cast<int>(letter));

        if (::nfs::sim::SimulationWorld::UserMode() != 1) {
            // Both colors are initialized before either is selected.
            reinterpret_cast<::nfs::frontend::FEColorChannels*>(opaque)
                ->AssignPacked(0xff000000u);
            reinterpret_cast<::nfs::frontend::FEColorChannels*>(translucent)
                ->AssignPacked(0x88000000u);

            const unsigned packed =
                (tachometer->field_64 != 0)
                    ? reinterpret_cast<const ::nfs::frontend::FEColorChannels*>(translucent)->PackClamped()
                    : reinterpret_cast<const ::nfs::frontend::FEColorChannels*>(opaque)->PackClamped();
            // 0x005157E0 -- cdecl, two words; ours
            // (frontend::FEObject::PublishPackedColor).
            ::nfs::frontend::FEObject::PublishPackedColor(
                reinterpret_cast<::nfs::frontend::FEObject*>(tachometer->field_48),
                packed);
        }
    }

    // 0x00514DA0 -- cdecl, two words; ours (frontend::Matches_514da0). The two
    // arms ask about different keys and select the key they asked about, and
    // neither does anything when it is already selected.
    using MatchesFn = bool(const void*, const void*);
    const unsigned wanted =
        (tachometer->field_68 >= 2) ? 0x02ddc8f0u : 0x001744b3u;
    if (!::nfs::Named<MatchesFn>(&::nfs::frontend::Matches_514da0)(
            tachometer->field_4c, reinterpret_cast<const void*>(wanted))) {
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(tachometer->field_4c), wanted, 1);
    }

    // The byte at +0x6C remembers which of the two shapes is standing, so each
    // arm does nothing when its own shape is already the one there.
    const bool wide = tachometer->field_65 != 0;
    const bool standing = tachometer->field_6c != 0;
    if (wide == standing) {
        return;
    }
    tachometer->field_6c = wide ? 1 : 0;

    // 0x00515830 -- cdecl, two words; ours
    // (frontend::FEObject::CopyColorChannels). The destination is the same
    // sixteen-byte local the opaque colour was built in; whatever is left there
    // is overwritten.
    void* const filled = ::nfs::frontend::FEObject::CopyColorChannels(
        opaque,
        reinterpret_cast<::nfs::frontend::FEObject*>(tachometer->field_40));
    const unsigned packed =
        static_cast<const ::nfs::frontend::FEColorChannels*>(filled)->PackClamped();
    ::nfs::frontend::FEObject::PublishPackedColor(
        reinterpret_cast<::nfs::frontend::FEObject*>(tachometer->field_40),
        ~packed | 0xff000000u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057a6e0, nfs::frontend::Tachometer_Update);
NFS_DIAGNOSTIC_CODE(0x0057a6e0, nfs::frontend::Tachometer_Update);
