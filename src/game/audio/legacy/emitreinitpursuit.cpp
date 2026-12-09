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



// EmitReInitPursuit, zSpeech.obj.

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

// `mov eax,[ctx+0x54] / shr eax,0xb / test al,1`: bit eleven of the dword at
// +0x54, handed over as one or two.
inline unsigned Bit11(unsigned char* context) {
    return ((At<unsigned>(context, 0x54) >> 11) & 1u) + 1u;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00718090  "Setup_ReInitPursuit". thiscall, bare `ret`, slot 188 of
// 0x008B1D98. Two ways out, and only one of them reports.
//
// The gate is the float at +0x164 of the context against the one at +0x7C of
// its record at +0x184, `test ah,0x5 / jp`: the report is what happens when
// the first is *not* the smaller.
//
// When it is the smaller, slot +0x1E4 is asked for a float and compared
// against zero with `fucompp` and `test ah,0x44 / jnp` at 0x007180D3. That
// mask takes C3 and C2, and "equal" is the one ordered outcome that sets
// exactly one of them: odd parity, PF clear, `jnp` taken -- so equal is what
// goes to slot +0xD8 at 0x007180E2. Greater, less and unordered all leave even
// parity and fall through to slot +0x140 at 0x007180D5, and `== 0.0f` in C++,
// false on a NaN either way round, splits them the same way.
unsigned NFS_THISCALL EmitReInitPursuit_718090(void* self) {
    auto* const cop = static_cast<::nfs::nis::EAXCop*>(self);
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    unsigned char* const state = At<unsigned char*>(context, 0x184);

    if (At<float>(context, 0x164) < At<float>(state, 0x7c)) {
        const long double level =
            VSlot<long double NFS_THISCALL(void*)>(self, 0x1e4)(self);
        if (level == 0.0f) {
            return VSlot<unsigned NFS_THISCALL(void*)>(self, 0xd8)(self);
        }
        return VSlot<unsigned NFS_THISCALL(void*)>(self, 0x140)(self);
    }

    unsigned record[3];
    record[1] = At<float>(context, 0x164) < 30.0f ? 1u : 2u;
    record[0] = cop->field_c;
    record[2] = Bit11(context);
    return Sink(0xc, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_ReInitPursuit)), NFS_AT_INT(bss_009923D4), self);
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x00718090, nfs::sweepK::EmitReInitPursuit_718090);
NFS_DIAGNOSTIC_CODE(0x00718090, nfs::sweepK::EmitReInitPursuit_718090);
