#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/pursuit_speech_catalog.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/nis/eaxcop.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::nis {
}  // namespace nfs::nis



// EmitCallToPosition, zSpeech.obj.

namespace nfs::sweepK {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// `mov eax,[obj] / call [eax+N]` with the object left in ecx: a real vtable,
// two dereferences deep, so the object goes in ecx and the slot is thiscall.
template <class Fn>
inline Fn* VSlot(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn**>(table + offset);
}


inline unsigned Sink(unsigned size, const void* record, unsigned descriptor,
                     unsigned tag, void* owner) {
    return reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        size, reinterpret_cast<const void*>(record),
        static_cast<unsigned>(descriptor), static_cast<unsigned>(tag), reinterpret_cast<void*>(owner)));
}

// The pursuit context, a pointer held at 0x00993CC8. Some of the originals
// test it for null before dereferencing it and some do not; the difference is
// kept as it stands, because a body that dereferences a null here is a body
// that only runs when the pointer is live.
inline unsigned char* Context() {
    return *reinterpret_cast<unsigned char**>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
}

// The test three of these share with eleven of nis/sinkfeeders.cpp and with
// nis/reportpair.cpp: the counter at +0x104 against the signed byte at
// +0xB0 of the record at +0x184 and, only when the counter is the smaller,
// the float at +0x140 against the one at +0x94 of that record.
//
// The float half is `fcomp` then `test ah,0x1`, which reads C0 alone. C0 is
// set both when the left side is the smaller and when the pair is unordered,
// and the `je` that follows takes the true branch in neither case, so `>=` is
// the operator that carries both.
inline bool Ready(unsigned char* context) {
    unsigned char* const record = At<unsigned char*>(context, 0x184);
    if (At<int>(context, 0x104) >= At<signed char>(record, 0xb0)) {
        return true;
    }
    return At<float>(context, 0x140) >= At<float>(record, 0x94);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00718850  "RollingStrategy_CallToPosition". thiscall, `ret 0x4`, slot 171
// of 0x008B1D98. Five dwords, and the context is dereferenced without a null
// test.
//
// The third field is a quadrant of the pair of floats at +0x68 and +0x70 of
// the object. The original takes the absolute value of each with
// `fcom 0 / test ah,5 / jp / fchs` -- negate unless the value is not less than
// zero -- compares the two, and then asks the sign of whichever is the larger:
// 1 and 2 for the two signs of +0x68, 4 and 8 for the two of +0x70. Written
// with `<` and `>` because that is what those masks say; a NaN takes the same
// branch either way.
unsigned NFS_THISCALL EmitCallToPosition_718850(void* self, void* unit) {
    auto* const cop = static_cast<::nfs::nis::EAXCop*>(self);
    unsigned char* const context = Context();
    unsigned record[5];
    record[0] = cop->field_c;
    record[1] = Ready(context) ? 2u : 1u;
    record[3] = VSlot<unsigned NFS_THISCALL(void*)>(unit, 0x34)(unit);
    record[4] = VSlot<unsigned NFS_THISCALL(void*)>(unit, 0x38)(unit);

    const float across = At<float>(self, 0x68);
    const float along = At<float>(self, 0x70);
    const float alongSize = along < 0.0f ? -along : along;
    const float acrossSize = across < 0.0f ? -across : across;
    if (acrossSize > alongSize) {
        record[2] = across > 0.0f ? 1u : 2u;
    } else {
        record[2] = along > 0.0f ? 4u : 8u;
    }

    return Sink(0x14, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::RollingStrategy_CallToPosition)), NFS_AT_INT(bss_0099266C), self);
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x00718850, nfs::sweepK::EmitCallToPosition_718850);
NFS_DIAGNOSTIC_CODE(0x00718850, nfs::sweepK::EmitCallToPosition_718850);
