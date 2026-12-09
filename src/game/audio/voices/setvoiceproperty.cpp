#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/registry/audio_group_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// SetVoiceProperty, EA library unit 22.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    T* place = reinterpret_cast<T*>(address);
    __asm__("" : "+r"(place));
    return *place;
}

// The driver behind +0x12C is reached by ecx with its arguments on the stack
// and cleans them itself, which is MSVC's thiscall.
template <class Fn>
inline Fn* Slot(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn**>(table + offset);
}

inline int Clamped(int value) {
    if (value > 0x7f) {
        return 0x7f;
    }
    if (value < 0) {
        return 0;
    }
    return value;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0082ED40 -- set one named property of a voice.
//
// cdecl, bare `ret`, five stack arguments: the property, which of two kinds of
// property it is, the value, and two objects the value may belong to. Nothing
// is answered -- the one caller overwrites eax before looking at it.
//
// A kind of 2 is not a property at all but a slot in the table hanging off
// +0x2C of the root at 0x009C2964, twenty bytes to a row.
//
// A kind of 1 goes through a switch, and in the original that switch is a jump
// table lying inside the function's own bytes: the twenty-four index bytes at
// 0x0082EF90 and the thirteen targets at 0x0082EF5C, which is why the body is
// listed as ending at 0x0082EF5C rather than at its last `ret`. Nine of the
// twenty-four properties fall through to the default and do nothing.
//
// Three of the cases pack a small field into a word of flags without reading
// the rest: `new ^ ((new ^ old) & mask)` leaves everything outside the mask
// exactly as it was, and that is what the original's xor-and-xor is.
void SetVoiceProperty_82ed40(int property, int kind, int value, void* first,
                             void* second) {
    if (kind == 2) {
        void* const table = At<void*>(Global<void*>(::nfs::audio::ActiveBankAddress()), 0x2c);
        At<int>(table, static_cast<unsigned>(property * 5 * 4 + 0x10)) = value;
        return;
    }
    if (kind != 1) {
        return;
    }
    if (static_cast<unsigned>(property - 1) > 0x17u) {
        return;
    }

    using TellFn = void NFS_THISCALL(void*, int);
    using PanFn = void NFS_THISCALL(void*, unsigned, int);

    switch (property) {
        case 1:
            At<unsigned char>(first, 1) = static_cast<unsigned char>(value);
            return;

        case 5:
            At<int>(second, 4) = value;
            return;

        case 6: {
            unsigned held = At<unsigned>(second, 0x10);
            held ^= ((static_cast<unsigned>(value) << 12) ^ held) & 0xf000u;
            At<unsigned>(second, 0x10) = held;
            if (value < -7) {
                At<unsigned>(second, 0x10) = (held & 0xffff9fffu) | 0x9000u;
            }
            if (value > 7) {
                At<unsigned>(second, 0x10) =
                    (At<unsigned>(second, 0x10) & 0xffff7fffu) | 0x7000u;
            }
            return;
        }

        case 7: {
            const unsigned held = At<unsigned>(first, 8);
            At<unsigned>(first, 8) =
                held ^ (((static_cast<unsigned>(value) << 28) ^ held) &
                        0x70000000u);
            return;
        }

        case 8: {
            const int level = Clamped(value);
            At<short>(first, 0xe) = static_cast<short>(level);
            void* const driver = At<void*>(first, 0x12c);
            if (driver != nullptr) {
                Slot<TellFn>(driver, 0x38)(driver, level);
            }
            return;
        }

        case 9: {
            const int level = Clamped(value);
            void* const driver = At<void*>(first, 0x12c);
            if (driver != nullptr) {
                Slot<PanFn>(driver, 0x40)(
                    driver, (At<unsigned>(first, 8) >> 28) & 7u, level);
            }
            At<short>(first, 0xc) = static_cast<short>(level);
            return;
        }

        case 10: {
            AudioGroupRegistry::AssignChannelOwnership(first, value);
            return;
        }

        case 12: {
            const unsigned held = At<unsigned>(first, 8);
            const unsigned bit = (value != 0) ? 1u : 0u;
            At<unsigned>(first, 8) =
                held ^ (((bit << 26) ^ held) & 0x4000000u);
            return;
        }

        case 14: {
            const unsigned bit = (value != 0) ? 1u : 0u;
            const unsigned held = At<unsigned>(first, 8);
            At<unsigned>(first, 8) =
                held ^ (((bit << 25) ^ held) & 0x2000000u);
            void* const driver = At<void*>(first, 0x12c);
            if (driver != nullptr) {
                Slot<TellFn>(driver, 0x10)(driver, static_cast<int>(bit));
            }
            return;
        }

        case 15: {
            void* const driver = At<void*>(first, 0x12c);
            if (driver != nullptr) {
                Slot<TellFn>(driver, 0x48)(driver, value);
            }
            return;
        }

        case 23: {
            // 0x0082D650 answers in eax; nothing here reads it.
            using SetFn = int(void*, int);
            ::nfs::CodeAt<SetFn>(0x0082d650u)(first, Clamped(value));
            return;
        }

        case 24: {
            void* const driver = At<void*>(first, 0x12c);
            if (driver != nullptr) {
                Slot<TellFn>(driver, 0x50)(driver, value);
            }
            return;
        }

        default:
            return;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082ed40, nfs::audio::SetVoiceProperty_82ed40);
NFS_DIAGNOSTIC_CODE(0x0082ed40, nfs::audio::SetVoiceProperty_82ed40);
