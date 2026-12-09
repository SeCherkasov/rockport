#include "game/car/suspension/free_wheel_response.h"
#include "game/net/legacy/vehicle_fragment_keys.h"
#include "game/math/response_tuning_storage.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/field.h"
#include "game/math/vectors/vector_constants.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep01 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

inline char* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<char*>(self) + offset;
}

inline const char* Bytes(const void* self, unsigned offset) {
    return reinterpret_cast<const char*>(self) + offset;
}

// The two moves the original writes as instructions rather than as calls.
// Spelled as loops they would be handed to memcpy at -O3, and the original makes
// no call there; spelled this way they are also the only faithful reading of
// an overlapping forward run, which is what the unpacker below needs.
inline void CopyWords(void* destination, const void* source, unsigned count) {
    __asm__ volatile("rep movsl"
                     : "+D"(destination), "+S"(source), "+c"(count)
                     :
                     : "memory", "cc");
}

}  // namespace

// 0x00690100, `ret 0x4`: four channels at +0xE0..+0xEC and nothing after them.
void NFS_THISCALL RestartFourChannels_690100(void* self, float period) {
    for (unsigned slot = 0; slot < 4; ++slot) {
        void* const channel = At<void*>(self, 0xe0 + 4 * slot);
        At<float>(channel, 0xd0) = period / At<float>(channel, 0xc4);
        At<float>(channel, 0xf4) = period;
        At<float>(channel, 0x108) = 1.0f;
        At<unsigned char>(channel, 0x10c) = 0;
        At<unsigned>(channel, 0xe8) = 0;
        At<unsigned>(channel, 0x114) = 0;
        At<unsigned>(channel, 0x110) = 0;
        At<unsigned>(channel, 0xc8) = 0;
        At<unsigned>(channel, 0xcc) = 0;
    }
}

// 0x00691610, `ret 0x4`: four channels at +0x134..+0x140, a third layout again
// -- the period sits at +0xCC here and the raw time at +0xD8.
void NFS_THISCALL SuspensionSpline_MatchSpeed(void* self, float period) {
    for (unsigned slot = 0; slot < 4; ++slot) {
        void* const channel = At<void*>(self, 0x134 + 4 * slot);
        At<float>(channel, 0xd0) = period / At<float>(channel, 0xcc);
        At<unsigned>(channel, 0xd4) = 0;
        At<unsigned>(channel, 0xdc) = 0;
        At<unsigned>(channel, 0xe0) = 0;
        At<unsigned char>(channel, 0xc4) = 0;
        At<float>(channel, 0xd8) = period;
    }
}

// 0x00690050, `ret 0x4`: the step of the same curve. The gate is two questions
// -- the period is positive and the mode is one -- and it decides between
// restarting the phase and advancing it by a tenth of the rate.
void NFS_THISCALL StepCurve_690050(void* self, float elapsed) {
    ::nfs::car::StepFreeWheel(self,elapsed,NFS_OBJ(wheelResponseRate));
}

// 0x00681340, `ret 0x4`: a walk of a circular list whose nodes each carry a
// sorted vector of key-and-value pairs. The key is looked up in each with a
// binary search of the shape MSVC gives std::lower_bound, and the first
// non-null value found is the answer.
void* NFS_THISCALL LookupInLists_681340(void* self, unsigned key) {
    auto* const header = static_cast<::nfs::copy::Bss_0092C5B8*>(self);
    void* const head = header;
    void* node = header->field_00;
    if (node == head) {
        return nullptr;
    }
    do {
        const unsigned* const last = At<unsigned*>(node, 0x14);
        const unsigned* found = At<unsigned*>(node, 0x10);
        const unsigned firstAddress = reinterpret_cast<unsigned>(found);
        const unsigned lastAddress = reinterpret_cast<unsigned>(last);
        const unsigned bytes = lastAddress - firstAddress;
        // Original 0x0068135D subtracts DWORD pointer bits. C++ pointer
        // subtraction across unrelated or null storage is undefined; malformed
        // ranges also must not fall through to the key read at found[0].
        if (lastAddress < firstAddress || (bytes & 7u) != 0 ||
            bytes > 0x7fffffffu || (found == nullptr && bytes != 0)) {
            node = At<void*>(node, 0);
            continue;
        }
        int count = static_cast<int>(bytes / 8u);
        while (count > 0) {
            const int half = count / 2;
            if (found[half * 2] >= key) {
                count = half;
            } else {
                found += half * 2 + 2;
                count -= half + 1;
            }
        }
        if (found != last && found[0] == key) {
            void* const value = reinterpret_cast<void*>(found[1]);
            if (value != nullptr) {
                return value;
            }
        }
        node = At<void*>(node, 0);
    } while (node != head);
    return nullptr;
}

// 0x006798F0, `ret 0x4`: a push into a ring of two hundred and sixty-four byte
// slots. Three indices are carried -- the fill at +0x0, the write at +0x4 and
// the read at +0x8 -- and the capacity at +0xC. The record is two words and
// then sixty-four more.
void NFS_THISCALL RingPush_6798f0(void* self, const unsigned* record) {
    const int capacity = At<int>(self, 0xc);
    const int last = capacity - 1;

    At<int>(self, 4) = At<int>(self, 4) + 1;
    if (At<int>(self, 4) > last) {
        At<int>(self, 4) = 0;
    }
    At<int>(self, 0) = At<int>(self, 0) + 1;
    if (At<int>(self, 0) > capacity) {
        At<int>(self, 8) = At<int>(self, 8) + 1;
        if (At<int>(self, 8) > last) {
            At<int>(self, 8) = 0;
        }
        At<int>(self, 0) = capacity;
    }

    unsigned* const slot = reinterpret_cast<unsigned*>(
        Bytes(self, 0x10) + At<int>(self, 4) * 0x108);
    slot[0] = record[0];
    slot[1] = record[1];
    CopyWords(slot + 2, record + 2, 0x40);
}

// 0x0068FFE0, `ret 0xC`: three arguments put away and a three-word constant
// read out of 0x008A2FB4 into +0x5C.
void NFS_THISCALL SuspensionSimple_Tire_BeginFrame(void* self, unsigned first, unsigned second,
                              unsigned third) {
    At<unsigned>(self, 0x118) = first;
    At<unsigned>(self, 0xe0) = 0;
    At<unsigned>(self, 0x5c) = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    At<unsigned>(self, 0x60) = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    At<unsigned>(self, 0x64) = ::nfs::math::vectorConstants.ZeroVectorBits(2);
    At<unsigned>(self, 0xe4) = third;
    At<unsigned>(self, 0xd8) = 0;
    At<unsigned>(self, 0xdc) = 0;
    At<unsigned>(self, 0x11c) = second;
    At<unsigned char>(self, 0x10d) = 0;
}

// 0x0068CEE0, `ret`: thirty-six bytes at +0x8 put back to zero. MSVC built the
// value on the stack and copied nine words over; the last two bytes of that
// value it never wrote, so the original carries two bytes of the stack into
// the object. Zero is written there instead: the field is padding of the
// record, the reach of the write is the same thirty-six bytes, and the
// alternative is to copy whatever the stack held.

// 0x0068CAB0, `ret 0x4`: ten slots of one block, picked by index. The block
// hangs at +0x78 and the offsets are not in order of the index -- they come
// from the jump table at 0x0068CB20 and are read off it. Anything past nine
// answers with the fixed address 0x00938674.
void* NFS_THISCALL SlotOf_68cab0(void* self, unsigned index) {
    char* const block = At<char*>(self, 0x78);
    switch (index) {
        case 0: return block + 0x08;
        case 1: return block + 0x38;
        case 2: return block + 0x18;
        case 3: return block + 0x30;
        case 4: return block + 0x00;
        case 5: return block + 0x48;
        case 6: return block + 0x28;
        case 7: return block + 0x20;
        case 8: return block + 0x40;
        case 9: return block + 0x10;
        default: break;
    }
    return reinterpret_cast<void*>(NFS_AT(vehicleFragmentKeyStorage, offsetof(copy::VehicleFragmentKeyStorage, fallbackWords)));
}

// 0x00696F20, `ret 0x8`: a bit is set or cleared on every entry of two lists
// that names the given track. The first list carries the mark in bit three of
// the word at +0x44, the second in bit zero of the byte at +0xE -- and the
// clear there is written on the halfword, not the byte, which is where the
// original's `and word ptr, 0xFFFE` reaches.
void NFS_THISCALL MarkEntries_696f20(void* self, unsigned track,
                                     unsigned char clear) {
    if (track == NFS_OBJ(sharedNullGameKey)) {
        return;
    }

    void* const first_head = Bytes(self, 0xc0);
    void* node = At<void*>(self, 0xc0);
    while (node != first_head) {
        if (At<unsigned>(node, 0x34) == track) {
            unsigned flags = At<unsigned>(node, 0x44);
            flags = (clear != 0) ? (flags & 0xfffffff7u) : (flags | 8u);
            At<unsigned>(node, 0x44) = flags;
        }
        node = At<void*>(node, 0);
    }

    void* const second_head = Bytes(self, 0xd0);
    node = At<void*>(self, 0xd0);
    while (node != second_head) {
        if (At<unsigned>(node, 0x14) == track) {
            if (clear != 0) {
                At<unsigned short>(node, 0xe) =
                    static_cast<unsigned short>(At<unsigned short>(node, 0xe) &
                                                0xfffeu);
            } else {
                At<unsigned char>(node, 0xe) = static_cast<unsigned char>(
                    At<unsigned char>(node, 0xe) | 1u);
            }
        }
        node = At<void*>(node, 0);
    }
}

}  // namespace nfs::sweep01

NFS_BIND_CODE(0x00690100, nfs::sweep01::RestartFourChannels_690100);
NFS_DIAGNOSTIC_CODE(0x00690100, nfs::sweep01::RestartFourChannels_690100);
NFS_BIND_CODE(0x00691610, nfs::sweep01::SuspensionSpline_MatchSpeed);
NFS_DIAGNOSTIC_CODE(0x00691610, nfs::sweep01::SuspensionSpline_MatchSpeed);
NFS_BIND_CODE(0x00690050, nfs::sweep01::StepCurve_690050);
NFS_DIAGNOSTIC_CODE(0x00690050, nfs::sweep01::StepCurve_690050);
NFS_BIND_CODE(0x00681340, nfs::sweep01::LookupInLists_681340);
NFS_DIAGNOSTIC_CODE(0x00681340, nfs::sweep01::LookupInLists_681340);
NFS_BIND_CODE(0x006798f0, nfs::sweep01::RingPush_6798f0);
NFS_DIAGNOSTIC_CODE(0x006798f0, nfs::sweep01::RingPush_6798f0);
NFS_BIND_CODE(0x0068ffe0, nfs::sweep01::SuspensionSimple_Tire_BeginFrame);
NFS_DIAGNOSTIC_CODE(0x0068ffe0, nfs::sweep01::SuspensionSimple_Tire_BeginFrame);


NFS_BIND_CODE(0x0068cab0, nfs::sweep01::SlotOf_68cab0);
NFS_DIAGNOSTIC_CODE(0x0068cab0, nfs::sweep01::SlotOf_68cab0);
NFS_BIND_CODE(0x00696f20, nfs::sweep01::MarkEntries_696f20);
NFS_DIAGNOSTIC_CODE(0x00696f20, nfs::sweep01::MarkEntries_696f20);
