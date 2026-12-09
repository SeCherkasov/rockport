#include "game/sim/world.h"
#include "game/string/original_data/split_record_addresses.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/types/fe_color_channels.h"
#include <cstring>

#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/widgets/dragtachometer.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
char Map_5687a0(int value);
long double NFS_STDCALL NeedleAngle_5699f0(float reading, float revs);
void ElementExtent_515520(void* element, float* across, float* down);
void ElementOrigin_514fd0(void* element, float* across, float* down);
void PlaceElementOrigin_524cc0(void* element, float across, float down);
void PublishTurn_514e20(void* self, float angle);
void SetPair38_5155e0(void* self, unsigned first, unsigned second);
}  // namespace nfs::frontend


// 0x0057D130, 434 bytes -- the per-frame update of a needle row, and a close
// relative of 0x0057A6E0 in frontend/rowupdate.cpp: the same measuring calls,
// the same pair of sixteen-byte colours and the same "the byte remembers which
// shape is standing" tail. thiscall, `ret 0x4`, and the one stack word is never
// read.
//
// The forty-four bytes of frame are five things: three float slots at E-0x24,
// E-0x28 and E-0x2C, and the two colours at E-0x20 and E-0x10. E-0x28 is used
// twice for different numbers -- the ratio first, the lifted edge second -- and
// E-0x2C likewise, the measured edge first and the field +0x6C second.
//
// What is not the same as its relative: the across handed to 0x00524CC0 is not
// the one either measuring call produced. The original writes the field +0x6C
// into that slot at 0x0057D186, one instruction before the call that would have
// filled it, and reads it straight back out afterwards.
//
// The ratio is rounded once, where the original stores it: `fld; fdiv; fmul;
// fstp DWORD` computes at eighty bits and narrows at the store, and at -O3 a
// float-typed expression narrows nowhere at all. The same is true of the angle
// on the other arm, which 0x005699F0 leaves on the register stack at its own
// width and the original narrows into the argument slot at 0x0057D1EB.
//
// The comparison at 0x0057D1AD is `test ah,0x1` with `jne`: that mask takes C0
// alone, and C0 is set both for "less" and for "unordered", so refusing the
// jump is a plain `x >= y` with no negation.
//
// The colours are laid down only when the label at +0x50 is there, and the one
// at E-0x10 -- the opaque one -- is reused at the end as the destination of
// 0x00515830, exactly as its relative reuses its own.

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

// 0x00514FD0 and 0x00515520 -- cdecl, three words, both answering a lead and
// an extent through pointers. Ours: frontend/elementorigin.cpp and
// frontend/elementextent.cpp.
using MeasureFn = void(void* element, float* across, float* down);
// 0x00524CC0 -- cdecl, three words, the same pair by value. Ours:
// frontend/elementplace.cpp.
using PlaceFn = void(void* element, float across, float down);
// 0x005155E0 -- cdecl, three words; ours (frontend::SetPair38_5155e0). It takes
// the two values as words, which is what the original pushes.
using SetPairFn = void(void* element, unsigned first, unsigned second);
// 0x005699F0 -- stdcall, two words; ours (frontend::NeedleAngle_5699f0). The
// answer comes back on the register stack at its own width.
using AngleFn = long double NFS_STDCALL(float reading, float revs);
// 0x00514E20 -- cdecl, two words; ours (frontend::PublishTurn_514e20).
using TurnFn = void(void* element, float angle);
// 0x00514D10 -- cdecl, three words; ours. The `push 0x1` stands above the
// branch and serves both arms.

// 0x005687A0 -- cdecl, one word; ours (frontend::Map_5687a0). Its answer is a
// signed byte and the original widens it with `movsx` before the variadic
// call.
using MapFn = char(int value);
// 0x00515D70 -- cdecl, variadic; ours (widgets/fe_string_publication.cpp).
using FormatFn = int(void* record, const char* format, ...);
// 0x005157E0 -- cdecl, two words; ours (frontend::FEObject::PublishPackedColor).
// 0x00515830 -- cdecl, two words; ours (frontend::FEObject::CopyColorChannels).
// 0x006E8DF0 -- cdecl, no arguments; ours (nfs::sim::SimulationWorld::UserMode).

}  // namespace

void NFS_THISCALL DragTachometer_Update(void* self, unsigned unused) {
    auto* const dragTachometer = static_cast<::nfs::frontend::DragTachometer*>(self);
    static_cast<void>(unused);

    if (::nfs::sim::SimulationWorld::UserMode() == 1) {
        // One narrowing, at the store the original makes.
        volatile float slot = static_cast<float>(Wide(dragTachometer->field_54) /
                                                 Wide(dragTachometer->scaleRpm) *
                                                 Wide(dragTachometer->field_68));
        const float ratio = slot;

        float across = 0.0f;
        float down = 0.0f;
        void* const measured = dragTachometer->field_40;
        ::nfs::Named<MeasureFn>(&::nfs::frontend::ElementExtent_515520)(measured, &across, &down);
        ::nfs::Named<SetPairFn>(&::nfs::frontend::SetPair38_5155e0)(measured, Bits(ratio),
                                              Bits(down));

        // 0x0057D186: the across that goes to the place call is the field
        // +0x6C, put into the slot before the measuring call runs.
        void* const placed = dragTachometer->field_40;
        const float carried = dragTachometer->field_6c;
        float lifted = 0.0f;
        ::nfs::Named<MeasureFn>(&::nfs::frontend::ElementOrigin_514fd0)(placed, &across, &lifted);
        ::nfs::Named<PlaceFn>(&::nfs::frontend::PlaceElementOrigin_524cc0)(placed, carried, lifted);

        const unsigned key = (dragTachometer->field_54 >= dragTachometer->redlineRpm)
                                 ? 0x61d30442u
                                 : 0x001744b3u;
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(dragTachometer->field_40), key, 1);
    } else {
        volatile float slot = static_cast<float>(
            ::nfs::Named<AngleFn>(&::nfs::frontend::NeedleAngle_5699f0)(dragTachometer->field_54,
                                                dragTachometer->scaleRpm));
        const float turn = slot;
        ::nfs::Named<TurnFn>(&::nfs::frontend::PublishTurn_514e20)(dragTachometer->field_40, turn);
    }

    // Sixteen bytes each, four words apiece -- that is what 0x005B2D50 fills
    // and what 0x005B2D80 reads back. Neither is given a value of its own
    // before the label is found, and neither needs one.
    unsigned translucent[4];
    unsigned opaque[4];

    void* const label = dragTachometer->field_50;
    if (label != nullptr) {
        reinterpret_cast<::nfs::frontend::FEColorChannels*>(opaque)
            ->AssignPacked(0xffffffffu);
        reinterpret_cast<::nfs::frontend::FEColorChannels*>(translucent)
            ->AssignPacked(0x88ffffffu);

        const char letter =
            ::nfs::Named<MapFn>(&::nfs::frontend::Map_5687a0)(dragTachometer->field_60);
        ::nfs::frontend::FEString::Format(dragTachometer->field_50,
                                             Text(NFS_AT(singleCharacterFormat)),
                                             static_cast<int>(letter));

        const unsigned packed =
            (dragTachometer->field_64 != 0)
                ? reinterpret_cast<const ::nfs::frontend::FEColorChannels*>(translucent)->PackClamped()
                : reinterpret_cast<const ::nfs::frontend::FEColorChannels*>(opaque)->PackClamped();
        ::nfs::frontend::FEObject::PublishPackedColor(
            reinterpret_cast<::nfs::frontend::FEObject*>(dragTachometer->field_50),
            packed);
    }

    // The byte at +0x66 remembers which of the two shapes is standing, so each
    // arm does nothing when its own shape is already the one there.
    const bool wide = dragTachometer->field_65 != 0;
    const bool standing = dragTachometer->field_66 != 0;
    if (wide == standing) {
        return;
    }
    dragTachometer->field_66 = wide ? 1 : 0;

    void* const filled =
        ::nfs::frontend::FEObject::CopyColorChannels(
            opaque,
            reinterpret_cast<::nfs::frontend::FEObject*>(dragTachometer->field_40));
    const unsigned packed = static_cast<const ::nfs::frontend::FEColorChannels*>(filled)->PackClamped();
    ::nfs::frontend::FEObject::PublishPackedColor(
        reinterpret_cast<::nfs::frontend::FEObject*>(dragTachometer->field_40),
        ~packed | 0xff000000u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057d130, nfs::frontend::DragTachometer_Update);
NFS_DIAGNOSTIC_CODE(0x0057d130, nfs::frontend::DragTachometer_Update);
