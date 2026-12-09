#include "game/audio/controllers/pathfinder_voice_table.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "game/memory/runtime_memory.h"
#include "game/audio/controllers/sound_controller.h"
#include "game/audio/music/pursuit_music_event_table.h"
#include "game/thread/system_mutex.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio
namespace nfs::math {
int ArcSine_45dd10(float sine);
}  // namespace nfs::math
namespace nfs::world {
}  // namespace nfs::world



// Leaves and near-leaves out of the 0x004B3170..0x004B68F0 run, which the
// image lays out as one block of gameplay objects: the 'STRM' header readers
// at the front, a family of small vtable slots that copy fields, clamp
// counters and answer yes or no, and the constructors that stamp a vtable
// and clear the rest. Nothing here allocates, so the rule about giving a
// block back where it came from does not reach this file; what did have to
// be read carefully is the arithmetic. MSVC kept sums, products and square
// roots on the x87 stack at eighty bits and only rounded them where it
// actually stored to a float, so the places that mirror that are written
// with `long double` and the places where the original stored are written
// with `float`. The three `_ftol` calls are spelled as a cast: the original
// jumps to 0x007C4B80, which is ours and naked, and a call by name from C++
// has no way to hand it an argument on the coprocessor stack.
//

namespace nfs::attrib {
void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);
void* DefaultValuePtr(unsigned size);
}  // namespace nfs::attrib

namespace nfs::math {
void NormalisePlanar(float* result, const float* source);
unsigned RandomBelow(unsigned bound);
}  // namespace nfs::math

namespace nfs::memory {
}  // namespace nfs::memory

namespace nfs::message {
unsigned* MPursuitBreaker__GetKind(unsigned* out);
}  // namespace nfs::message


namespace nfs::audio {
}  // namespace nfs::audio

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// fsqrt on the value the caller left in st(0), at the register's own width.
// The originals below take the root of a sum that never touched memory, so
// rounding the sum to a float first would not be the same number.
inline long double SquareRoot(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

// The four bytes 'S' 'T' 'R' 'M' as the header's first word.
constexpr unsigned kStreamTag = 0x4d525453u;

// One step of 0x004B5C70, kept apart so that the fourteen of them can be
// written out instead of looped.
inline void SpreadOneBit(void* self, unsigned bit) {
    const unsigned mask = SoundChannelFlags::Masks().collected;
    At<int*>(self, 0xc)[bit] = (((1u << bit) & mask) != 0) ? 0x7fff : 0;
}

}  // namespace

// 0x004B3170. The handle's first word points at a header; unless that header
// carries the stream tag the answer is nothing at all.
void* Get_4b3170(void* handle) {
    if (handle == nullptr) {
        return nullptr;
    }
    void* const header = At<void*>(handle, 0x0);
    if (At<unsigned>(header, 0x0) != kStreamTag) {
        return nullptr;
    }
    return At<void*>(header, 0x58);
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x004B3190. Walk the chain that hangs off the header at +0x68 under the
// header's own critical section, following the link at +0x0C while the key
// from the handle keeps falling inside the span the walk is narrowing. Each
// step carries the previous node's bound down as the new low end; the node
// whose flag word at +0x04 reads one stops the walk, and so does a key that
// has left the span. The answer is the first word of the last node taken.
//
// The lock is entered at header+4 because the thunk adds four itself: the
// section proper sits at header+8.
void* LookupByBound_4b3190(void* handle) {
    if (handle == nullptr) {
        return nullptr;
    }
    void* const header = At<void*>(handle, 0x0);
    if (At<unsigned>(header, 0x0) != kStreamTag) {
        return nullptr;
    }
    if (At<void*>(handle, 0x8) == nullptr) {
        return nullptr;
    }

    void* const guard = static_cast<unsigned char*>(header) + 4;
    ::nfs::thread::SystemMutex::Lock(guard);

    const unsigned key = At<unsigned>(handle, 0xc);
    void* node = At<void*>(header, 0x68);
    void* next = At<void*>(node, 0xc);
    unsigned low = At<unsigned>(header, 0x5c);
    while (next != nullptr) {
        if (At<unsigned>(next, 0x4) == 1u) {
            break;
        }
        const unsigned bound = At<unsigned>(next, 0x124);
        bool take;
        if (low > bound) {
            if (key >= low) {
                break;
            }
            take = key >= bound;
        } else if (key < low) {
            take = true;
        } else {
            take = key >= bound;
        }
        if (!take) {
            break;
        }
        node = next;
        next = At<void*>(node, 0xc);
        low = bound;
    }

    ::nfs::thread::SystemMutex::Unlock(guard);
    return At<void*>(node, 0x0);
}

// 0x004B3210. Index a table of 0x128-byte records by the low byte of the
// key and hand back the record's second word, but only when the record's
// own first word is the whole key -- the low byte alone does not identify
// it. The count at +0x24 is compared signed, the key is not.
void* GetSlot_4b3210(void* handle, unsigned key) {
    if (handle == nullptr) {
        return nullptr;
    }
    void* const header = At<void*>(handle, 0x0);
    if (At<unsigned>(header, 0x0) != kStreamTag) {
        return nullptr;
    }
    const int index = static_cast<int>(key & 0xffu);
    if (index >= At<int>(header, 0x24)) {
        return nullptr;
    }
    unsigned char* const record =
        At<unsigned char*>(header, 0x20) + index * 0x128;
    if (At<unsigned>(record, 0x0) != key) {
        return nullptr;
    }
    return At<void*>(record, 0x4);
}


// 0x004B3420. Two of the three arms answer the same address; only the
// selector value two reaches the pair of fields inside the object itself,
// and there the first argument picks which of the two.

// 0x004B4390. Arm the object, and when the owner's kind reads three give it
// a countdown of five plus a random number below seven.
void NFS_THISCALL Arm_4b4390(void* self, unsigned) {
    void* const owner = At<void*>(self, 0x14);
    At<int>(self, 0xb8) = 1;
    if (At<int>(owner, 0x14) != 3) {
        return;
    }
    At<unsigned char>(self, 0xa0) = 1;
    At<unsigned>(self, 0xa4) = nfs::math::RandomBelow(7u) + 5u;
}

// 0x004B43D0.
void NFS_THISCALL Arm_4b43d0(void* self, unsigned) {
    At<unsigned>(self, 0xb8) = 1;
    At<unsigned>(self, 0xc4) = 0;
}

// 0x004B5900. Build a message: the cached "MPursuitBreaker" identifier into
// the first word, the length 0x14 at +0x08, and the argument's low byte at
// +0x10.
void* NFS_THISCALL Construct_4b5900(void* self, unsigned char flag) {
    unsigned identifier = 0;
    nfs::message::MPursuitBreaker__GetKind(&identifier);
    At<unsigned>(self, 0x0) = identifier;
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x8) = 0x14;
    At<unsigned char>(self, 0x10) = flag;
    return self;
}

// 0x004B5C50.
void* NFS_THISCALL Construct_4b5c50(void* self) {
    reinterpret_cast<::nfs::audio::SoundController*>(self)->Initialize();
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_00896DFC);
    return self;
}

// 0x004B5C70. Spread the low fourteen bits of the word at 0x00911FF0 into
// the array at +0x0C, one saturation word a bit. The mask is read again on
// every step, as the original does, and the steps are written out rather
// than looped.
void NFS_THISCALL SpreadBits_4b5c70(void* self) {
    SpreadOneBit(self, 0);
    SpreadOneBit(self, 1);
    SpreadOneBit(self, 2);
    SpreadOneBit(self, 3);
    SpreadOneBit(self, 4);
    SpreadOneBit(self, 5);
    SpreadOneBit(self, 6);
    SpreadOneBit(self, 7);
    SpreadOneBit(self, 8);
    SpreadOneBit(self, 9);
    SpreadOneBit(self, 10);
    SpreadOneBit(self, 11);
    SpreadOneBit(self, 12);
    SpreadOneBit(self, 13);
}

// 0x004B5D70. Re-aim the heading held at 0x00912138. The difference between
// the pair at 0x00912828 and the pair the object at 0x00912134 carries is
// normalised into a local, projected onto the pair 0x00912130 names, and the
// angle of that projection is taken away from a quarter turn. The cross
// product of the same two pairs decides the sign: below the floor at
// 0x00890968 the heading is mirrored.
//
// Both 0x00912134 and 0x00912130 hold a pointer and not the pair itself.
// 0x004B5E50 fills them with addresses it works out from the flag at +0x44
// of its own object -- `lea eax,[edx*8+0x9144A0]` on 0x004B5EA3 and
// `lea edx,[ecx*8+0x9144C0]` on 0x004B5EB2 -- and the original reads them
// as `mov eax,ds:0x912130` followed by `[eax]` and `[eax+4]`. Taking
// 0x00912130 for the pair itself reads the pointer word as the first
// component: a denormal about 1.3e-38 whose sign is all that survives the
// products, so the projection collapses to nothing, the angle sticks at a
// quarter turn, and the cross product flips the mirror on and off as the
// listener turns.
//
// The mirror reads the heading back as a full word although only its low
// half was ever written; the store that follows keeps a half again, and a
// borrow only travels upwards, so the half that lands is the same either
// way.
void NFS_THISCALL UpdateHeading_4b5d70(void* /*self*/) {
    void* const source = NFS_OBJ(bss_00912134);
    float target[2] = {0.0f, 0.0f};
    float delta[2];
    delta[0] = NFS_OBJ(bss_00912828, .field_00) - At<float>(source, 0x0);
    delta[1] = NFS_OBJ(bss_00912828, .field_04) - At<float>(source, 0x4);

    nfs::math::NormalisePlanar(target, delta);

    const float* axis = Global<const float*>(NFS_AT(bss_00912130));
    const float along = static_cast<float>(
        static_cast<long double>(target[0]) * static_cast<long double>(axis[0]) +
        static_cast<long double>(target[1]) * static_cast<long double>(axis[1]));

    // `CodeAt` and not `OriginalAt`: 0x0045DD10 is one of ours
    // (`nfs::math::ArcSine_45dd10`), and the original calls it by
    // address here too, so the call must land on whatever lives there.
    // The answer is the whole of eax: the original reads it with
    // `sub ecx,eax` at 0x004B5DF2 and then keeps only `cx`.
    const int angle = ::nfs::Named<int(float)>(&::nfs::math::ArcSine_45dd10)(along);
    NFS_OBJ(bss_00912138, .field_00) =
        static_cast<unsigned short>(0x4000 - angle);

    axis = Global<const float*>(NFS_AT(bss_00912130));
    const long double across =
        static_cast<long double>(target[0]) * static_cast<long double>(axis[1]) -
        static_cast<long double>(target[1]) * static_cast<long double>(axis[0]);
    if (across < static_cast<long double>(Constant(NFS_AT(sharedFloatZero)))) {
        NFS_OBJ(bss_00912138, .field_00) = static_cast<unsigned short>(
            0xffff - NFS_OBJ(bss_00912138, .field_00));
    }
}






// 0x004B6310. Find the key among twenty-one eight-byte entries of the bank
// the word at 0x009121E8 selects; the banks are 0xA8 bytes apart starting
// at 0x008EE7E8, and anything but one, two or three selects the first.
int IndexOf_4b6310(unsigned, unsigned key) {
    const unsigned selector = ::nfs::audio::pathfinder_voices::PursuitMusicSelector();
    unsigned bank = 0;
    if (selector == 1u) {
        bank = 1;
    } else if (selector == 2u) {
        bank = 2;
    } else if (selector == 3u) {
        bank = 3;
    }

    const auto& entries = PursuitMusicEvents().banks[bank];
    for (unsigned index = 0; index != PursuitMusicEventTable::kEventsPerBank; ++index) {
        if (entries[index].pathKey == key) return static_cast<int>(index);
    }
    return -1;
}

// 0x004B6780.
void* NFS_THISCALL Construct_4b6780(void* self) {
    reinterpret_cast<::nfs::audio::SoundController*>(self)->Initialize();
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x28) = 0;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_00896EA0);
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x34) = 0;
    At<unsigned>(self, 0x38) = 0;
    At<unsigned>(self, 0x40) = 0;
    At<unsigned>(self, 0x44) = 0;
    At<unsigned>(self, 0x48) = 0;
    return self;
}

// 0x004B67C0. `sete` doubled and stepped back by one: a null argument
// answers one, anything else minus one. `this` is overwritten by the read
// and never used.
int NFS_THISCALL Compare_4b67c0(void*, void* other) {
    return (other == nullptr) ? 1 : -1;
}

// 0x004B68F0. The element the index at +0x0C names in the twelve-byte
// array at +0x04.
void* NFS_THISCALL ElementAt_4b68f0(void* self) {
    return At<unsigned char*>(self, 0x4) + At<unsigned>(self, 0xc) * 12u;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b3170, nfs::audio::Get_4b3170);
NFS_DIAGNOSTIC_CODE(0x004b3170, nfs::audio::Get_4b3170);
NFS_BIND_CODE(0x004b3190, nfs::audio::LookupByBound_4b3190);
NFS_DIAGNOSTIC_CODE(0x004b3190, nfs::audio::LookupByBound_4b3190);
NFS_BIND_CODE(0x004b3210, nfs::audio::GetSlot_4b3210);
NFS_DIAGNOSTIC_CODE(0x004b3210, nfs::audio::GetSlot_4b3210);
NFS_BIND_CODE(0x004b4390, nfs::audio::Arm_4b4390);
NFS_DIAGNOSTIC_CODE(0x004b4390, nfs::audio::Arm_4b4390);
NFS_BIND_CODE(0x004b43d0, nfs::audio::Arm_4b43d0);
NFS_DIAGNOSTIC_CODE(0x004b43d0, nfs::audio::Arm_4b43d0);
NFS_BIND_CODE(0x004b5900, nfs::audio::Construct_4b5900);
NFS_DIAGNOSTIC_CODE(0x004b5900, nfs::audio::Construct_4b5900);
NFS_BIND_CODE(0x004b5c50, nfs::audio::Construct_4b5c50);
NFS_DIAGNOSTIC_CODE(0x004b5c50, nfs::audio::Construct_4b5c50);
NFS_BIND_CODE(0x004b5c70, nfs::audio::SpreadBits_4b5c70);
NFS_DIAGNOSTIC_CODE(0x004b5c70, nfs::audio::SpreadBits_4b5c70);
NFS_BIND_CODE(0x004b5d70, nfs::audio::UpdateHeading_4b5d70);
NFS_DIAGNOSTIC_CODE(0x004b5d70, nfs::audio::UpdateHeading_4b5d70);
NFS_BIND_CODE(0x004b6310, nfs::audio::IndexOf_4b6310);
NFS_DIAGNOSTIC_CODE(0x004b6310, nfs::audio::IndexOf_4b6310);
NFS_BIND_CODE(0x004b6780, nfs::audio::Construct_4b6780);
NFS_DIAGNOSTIC_CODE(0x004b6780, nfs::audio::Construct_4b6780);
NFS_BIND_CODE(0x004b67c0, nfs::audio::Compare_4b67c0);
NFS_DIAGNOSTIC_CODE(0x004b67c0, nfs::audio::Compare_4b67c0);
NFS_BIND_CODE(0x004b68f0, nfs::audio::ElementAt_4b68f0);
NFS_DIAGNOSTIC_CODE(0x004b68f0, nfs::audio::ElementAt_4b68f0);

// Copies `make twins` found: byte for byte the same body at another address,
// with every relative operand still landing inside it. MSVC 7.1 instantiated
// each of these once per translation unit and the linker folded none of them.
NFS_BIND_CODE(0x004dc120, nfs::audio::Compare_4b67c0);
NFS_DIAGNOSTIC_CODE(0x004dc120, nfs::audio::Compare_4b67c0);
