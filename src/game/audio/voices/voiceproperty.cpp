#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/registry/audio_group_registry.h"
#include <bit>
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
unsigned AccumulateCounter_830d40();

}  // namespace nfs::audio



// Batch 15, thirtieth file.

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

// The six answers that come out of the 0x38-byte record 0x00829230 fills. Only
// seven of its words are ever read here, and each at its own offset, so the
// record is kept as bytes and read once per case.
using DescribeFn = void(void*, void*);

// Every one of the three tables reached below is entered with the object in ecx
// and nothing on the stack.
using SlotFn = int NFS_THISCALL(void*);

inline SlotFn* Slot(void* object, unsigned offset) {
    void* const table = *static_cast<void**>(object);
    return reinterpret_cast<SlotFn*>(At<void*>(table, offset));
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0082EA50 -- read one property of a voice. The counterpart of the setter at
// 0x0082ED40, and its only caller is the same 0x0082EFB0.
//
// cdecl, bare `ret`, four stack arguments: the property number, the kind, the
// object the property is read off, and a second object two of the properties
// use instead. The answer is a number.
//
// A kind of 2 reads the property straight out of the table at 0x009C2964 --
// twenty bytes to the entry, the word at +0x10 of it -- and any kind but 1
// answers with the property number itself, which is what the compiler leaves in
// eax on the way to the shared exit.
//
// Kind 1 is a switch over twenty-six properties, and the table for it lies at
// 0x0082ECD4, exactly where the body ends. Six of the cases go the same way:
// 0x00829230 is asked to describe the object into a record on the stack and one
// word of that record is handed back. Three more reach a slot of the object's
// own table, and two of those answer 1 when there is no table to reach.
int GetVoiceProperty_82ea50(int property, int kind, void* object,
                            void* other) {
    if (kind == 2) {
        void* const table = At<void*>(Global<void*>(::nfs::audio::ActiveBankAddress()), 0x2c);
        return At<int>(table, static_cast<unsigned>(property) * 20u + 0x10u);
    }
    if (kind != 1) {
        return property;
    }
    if ((static_cast<unsigned>(property) - 1u) > 0x19u) {
        return property;
    }

    unsigned char frame[0x38];

    switch (property) {
        case 1:
            return At<unsigned char>(object, 1);

        case 2:
            return At<short>(object, 4);

        case 3: {
            const short which = At<short>(object, 4);
            if (which < 0) {
                return -1;
            }

            void* const found = ::nfs::audio::AudioGroupRegistry::FindRecord(which);
            if (found == nullptr) {
                return -1;
            }
            return At<int>(found, 8) & 0xffff;
        }

        case 4: {
            const short which = At<short>(object, 4);
            if (which < 0) {
                return -1;
            }

            void* const found = ::nfs::audio::AudioGroupRegistry::FindRecord(which);
            if (found == nullptr) {
                return -1;
            }
            return static_cast<int>((At<unsigned>(found, 0) >> 0x15) & 0x3fu);
        }

        case 5:
            return At<int>(other, 4);

        // Four bits taken out of the middle of the word, and taken signed: the
        // shift up and the arithmetic shift down are what sign-extend them.
        case 6:
            return std::bit_cast<int>(At<unsigned>(other, 0x10) << 16) >> 0x1c;

        case 7:
            return static_cast<int>((At<unsigned>(object, 8) >> 0x1c) & 7u);

        case 8:
            return At<unsigned short>(object, 0xe);

        case 9:
            return static_cast<int>(At<unsigned>(object, 0xc) & 0xffffu);

        case 10:
            return static_cast<int>(At<unsigned>(object, 8) >> 0x1f);

        // Both arguments are read out of the object twice, once for each call,
        // rather than kept: the original spends two loads on each.
        case 11: {
            using LookupFn = int(int, unsigned, int);
            using ResolveFn = int(int, int, unsigned, int);
            const int found = ::nfs::CodeAt<LookupFn>(0x0082fe00u)(
                At<short>(object, 4), At<unsigned char>(object, 1), 0);
            return ::nfs::CodeAt<ResolveFn>(0x00830260u)(
                At<short>(object, 4), found, At<unsigned char>(object, 1), 0);
        }

        case 12:
            return static_cast<int>((At<unsigned>(object, 8) >> 0x1a) & 1u);

        case 13:
            ::nfs::CodeAt<DescribeFn>(0x00829230u)(object, frame);
            return At<int>(frame, 0x18);

        case 14:
            return static_cast<int>((At<unsigned>(object, 8) >> 0x19) & 1u);

        case 15: {
            void* const owner = At<void*>(object, 0x12c);
            if (owner == nullptr) {
                return 1;
            }
            return Slot(owner, 0x44)(owner);
        }

        case 16:
            ::nfs::CodeAt<DescribeFn>(0x00829230u)(object, frame);
            return At<int>(frame, 0);

        case 17: {
            using AskFn = int(void*);
            return ::nfs::CodeAt<AskFn>(0x0082e980u)(object);
        }

        // A division by a constant, left as the multiply and the shift the
        // original does it with: the reciprocal is not exact, and writing the
        // divisor instead would answer differently at the ends of its range.
        case 18: {
            using CountFn = unsigned();
            const unsigned counted = ::nfs::Named<CountFn>(&::nfs::audio::AccumulateCounter_830d40)();
            const unsigned long long wide =
                static_cast<unsigned long long>(counted) * 0xb21642c9ull;
            return static_cast<int>(static_cast<unsigned>(wide >> 36) &
                                    0xffffu);
        }

        case 19: {
            void* const owner = Global<void*>(NFS_AT(bss_009C29A8));
            return Slot(owner, 0x10)(owner);
        }

        case 20:
            ::nfs::CodeAt<DescribeFn>(0x00829230u)(object, frame);
            return At<int>(frame, 0x2c);

        case 21:
            ::nfs::CodeAt<DescribeFn>(0x00829230u)(object, frame);
            return At<int>(frame, 0x28);

        case 22:
            ::nfs::CodeAt<DescribeFn>(0x00829230u)(object, frame);
            return At<int>(frame, 0x24);

        // The byte is read before the word is looked at, and it is the answer
        // whenever the word is negative -- the shared exit carries it out.
        case 23: {
            const int plain = At<signed char>(object, 3);
            if (At<short>(object, 0x1a) < 0) {
                return plain;
            }
            void* const owner = At<void*>(object, 0x12c);
            return Slot(owner, 0x2c)(owner);
        }

        case 24: {
            void* const owner = At<void*>(object, 0x12c);
            if (owner == nullptr) {
                return 1;
            }
            return Slot(owner, 0x4c)(owner);
        }

        case 25:
            ::nfs::CodeAt<DescribeFn>(0x00829230u)(object, frame);
            return At<int>(frame, 0x1c);

        case 26:
            ::nfs::CodeAt<DescribeFn>(0x00829230u)(object, frame);
            return At<int>(frame, 0x20);

        default:
            return property;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082ea50, nfs::audio::GetVoiceProperty_82ea50);
NFS_DIAGNOSTIC_CODE(0x0082ea50, nfs::audio::GetVoiceProperty_82ea50);
