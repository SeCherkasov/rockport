#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/pools/slotpool_manager.h"
#include "game/sim/activity.h"
#include "game/sim/object.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/message/events/hermes_handler.h"
#include "game/audio/legacy/class_008b24e4.h"
#include "game/memory/legacy/memory.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL DestroyWordVectors_70ea70(void* self);
}  // namespace nfs::audio
namespace nfs::sim {
}  // namespace nfs::sim



// TearDownObject, zSpeech.obj.

// 0x0070EBF0, 792 bytes -- the teardown pass of the 0x258-byte object whose
// deleting destructor is 0x0070F8D0 (slot 15 of the table at 0x008B24A8).
// Five function tables go back, then every
// piece the object owns is let go in the reverse of construction order, and
// the base destructor at 0x006F82F0 runs last.
//
// The subsystem is not proved. The pieces point in three directions at once --
// 0x0070EA70 and 0x006E9C90 are ours in `unknown/`, 0x00664CC0, 0x00652B00 and
// 0x00466330 are reached from three files of `audio/`, 0x0045A430 is the
// attribute handle release -- and the one global the body writes, 0x00993CC8,
// is read by `nis/` and by `math/`. None of that is two independent witnesses
// for one place, so the body stays in the debt directory rather than in a
// plausible one.
//
// What the body does, in its own order:
//
//   * five table words: +0x00 and +0x08 for the object, then +0x2C, +0x38 and
//     +0x48 for the sub-objects; and 0x00993CC8, the pointer the rest of the
//     game reaches this object through, is NOT cleared here but at the very
//     end, one instruction before the base destructor;
//   * 0x009922B4 takes nought straight away;
//   * the two blocks at +0x4C and +0x50 go back through 0x006E9C90. The first
//     of those calls has no `mov ecx` in front of it: `this` is still in ecx
//     from the prologue, and MSVC knew it;
//   * the pairs between +0x5C and +0x60 are walked eight bytes at a time and
//     the second word of each, when there is one, is given its own slot 0 with
//     the deleting flag set. The far end is re-read from +0x60 on every turn;
//   * three vectors are handed back to the pool -- +0x5C..+0x64 by eights,
//     +0xEC..+0xF4 by fours, and then those same two again further down, the
//     second time with +0xE4 set to 0x008967FC in between. The repetition is
//     the original's: MSVC wrote out the members' destructors after the body
//     had already emptied them, and the second pass finds the fields null;
//   * +0x238 through 0x00466330, and the +0x48 sub-object through 0x006F8180;
//   * five slots, +0x1FC through +0x20C, each released through its own slot 0
//     and each clearing the field BEFORE it, not its own -- +0xDC and +0xE0 are
//     cleared in front of the first of them;
//   * two blocks at +0x230 and +0x234 through 0x00652B00, and seven at +0x23C,
//     +0x240, +0x244, +0x248, +0x250, +0x24C and +0x254 through 0x00664CC0 --
//     in that order, with +0x250 ahead of +0x24C, which is the order the
//     original has and not a slip;
//   * the attribute handles at +0x190, +0x17C and +0x168;
//   * the word vectors at +0x68, and the base destructor at +0x00.
//
// The SEH frame is not reproduced: `push -1; push 0x87FCFD; mov eax,fs:0x0` at
// the head, and the state word the body walks through 7, 6, 5, 4, 3, 2, 1 and
// -1 at 0x0070EC43 and after. Its funclets walk the same members back when a
// destructor throws, and this module is built with -fno-exceptions.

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

void* Member(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// Conventions read off the targets.
//
// 0x00466330 (`mov eax,[esp+0x4]`), 0x006F8180 and 0x00652B00 all
// end on a bare `ret` and the caller cleans up with `add esp,0x4`: cdecl, one
// word.
using FreeFn = void (void* block);
// 0x00664CC0 has the same cleanup, but consumes a raw subscription ID.
// 0x00466330 and 0x00652B00 answer in eax; the named seats drop it.
using One466330Fn = void*(void* block);

// 0x0045A430, 0x0070EA70 and 0x006F82F0 end on a bare `ret` and read ecx:
// thiscall with nothing on the stack.
using ThisFn = void NFS_THISCALL(void* self);

// 0x006E9C90 (`dec DWORD PTR [ecx+0x24]`) ends `ret 0x4`: thiscall, one word.

// Slot 0 of an owned object's own table: the deleting destructor. The flag is
// pushed and not cleaned up by the caller, so the callee takes it off itself.
using DeleteFn = void NFS_THISCALL(void* self, int deleting);

void ReleaseThroughSlotZero(void* object) {
    void* const table = At<void*>(object, 0x00u);
    At<DeleteFn*>(table, 0x00u)(object, 1);
}

// A vector of `Stride`-byte elements handed back to the pool, and its three
// pointers cleared. The count the original passes is the byte span, worked out
// as the element count and multiplied back up.
template <unsigned Stride>
void FreeVector(void* self, unsigned first, unsigned last, unsigned end) {
    unsigned char* const base = At<unsigned char*>(self, first);
    if (base != nullptr) {
        const unsigned count =
            static_cast<unsigned>((At<unsigned char*>(self, end) - base) /
                                  Stride);
        ::nfs::memory::PoolFree(base, count * Stride, nullptr);
    }
    At<unsigned char*>(self, first) = nullptr;
    At<unsigned char*>(self, last) = nullptr;
    At<unsigned char*>(self, end) = nullptr;
}

}  // namespace

// 0x007034E0: clears the active SoundAI instance during native unwind.
void Class_008B24E4::ClearCurrent() { Global<Class_008B24E4*>(NFS_ADDR(CurrentSoundAI())) = nullptr; }

void Class_008B24E4::Destroy() {
    auto* const object = this;
    void* const self = this;
    object->field_0 = NFS_AT(rdata_008B24A8, 0x3c);
    object->field_8 = NFS_AT(rdata_008B24A8, 0x34);
    object->field_2c = NFS_AT(rdata_008B24A8, 0x20);
    object->field_38 = NFS_AT(rdata_008B24A8, 0x4);
    object->field_48 = NFS_AT(rdata_008B24A8);

    NFS_OBJ(bss_009922B4, .field_00) = 0u;

    reinterpret_cast<::nfs::sim::SimObject*>(self)->RemoveTask(object->field_4c);
    reinterpret_cast<::nfs::sim::SimObject*>(self)->RemoveTask(object->field_50);

    // The far end is read again on every turn, as the original reads it.
    unsigned char* cursor = At<unsigned char*>(self, 0x5cu);
    if (cursor != At<unsigned char*>(self, 0x60u)) {
        do {
            void* const owned = At<void*>(cursor, 0x04u);
            if (owned != nullptr) {
                ReleaseThroughSlotZero(owned);
            }
            cursor += 8;
        } while (cursor != At<unsigned char*>(self, 0x60u));
    }

    FreeVector<8u>(self, 0x5cu, 0x60u, 0x64u);
    FreeVector<4u>(self, 0xecu, 0xf0u, 0xf4u);

    void* const owned238 = object->field_238;
    if (owned238 != nullptr) {
        ::nfs::memory::SlotPoolManager::DestroyCurrent(owned238);
    }

    ::nfs::CodeAt<FreeFn>(0x006f8180u)(Member(self, 0x48u));

    // Five slots, each clearing the field in front of it rather than its own.
    void* const slot1fc = object->field_1fc;
    At<void*>(self, 0x0dcu) = nullptr;
    At<void*>(self, 0x0e0u) = nullptr;
    if (slot1fc != nullptr) {
        ReleaseThroughSlotZero(slot1fc);
    }

    void* const slot200 = object->field_200;
    object->field_1fc = nullptr;
    if (slot200 != nullptr) {
        ReleaseThroughSlotZero(slot200);
    }

    void* const slot204 = object->field_204;
    object->field_200 = nullptr;
    if (slot204 != nullptr) {
        ReleaseThroughSlotZero(slot204);
    }

    void* const slot208 = object->field_208;
    object->field_204 = nullptr;
    if (slot208 != nullptr) {
        ReleaseThroughSlotZero(slot208);
    }

    void* const slot20c = object->field_20c;
    object->field_208 = nullptr;
    if (slot20c != nullptr) {
        ReleaseThroughSlotZero(slot20c);
    }

    void* const block230 = At<void*>(self, 0x230u);
    object->field_20c = nullptr;
    if (block230 != nullptr) {
        ::nfs::memory::runtime::Release(block230);
    }

    void* const block234 = At<void*>(self, 0x234u);
    At<void*>(self, 0x230u) = nullptr;
    if (block234 != nullptr) {
        ::nfs::memory::runtime::Release(block234);
    }

    void* const block23c = object->field_23c;
    At<void*>(self, 0x234u) = nullptr;
    if (block23c != nullptr) {
        ::nfs::message::Unsubscribe(
            reinterpret_cast<unsigned>(block23c));
    }

    // The remaining six carry no clearing at all, and +0x250 stands ahead of
    // +0x24C.
    void* const block240 = object->field_240;
    if (block240 != nullptr) {
        ::nfs::message::Unsubscribe(
            reinterpret_cast<unsigned>(block240));
    }
    void* const block244 = object->field_244;
    if (block244 != nullptr) {
        ::nfs::message::Unsubscribe(
            reinterpret_cast<unsigned>(block244));
    }
    void* const block248 = object->field_248;
    if (block248 != nullptr) {
        ::nfs::message::Unsubscribe(
            reinterpret_cast<unsigned>(block248));
    }
    void* const block250 = object->field_250;
    if (block250 != nullptr) {
        ::nfs::message::Unsubscribe(
            reinterpret_cast<unsigned>(block250));
    }
    void* const block24c = object->field_24c;
    if (block24c != nullptr) {
        ::nfs::message::Unsubscribe(
            reinterpret_cast<unsigned>(block24c));
    }
    void* const block254 = object->field_254;
    if (block254 != nullptr) {
        ::nfs::message::Unsubscribe(
            reinterpret_cast<unsigned>(block254));
    }

    ::nfs::attrib::HandleRelease(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(Member(self, 0x190u)));
    ::nfs::attrib::HandleRelease(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(Member(self, 0x17cu)));
    ::nfs::attrib::HandleRelease(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(Member(self, 0x168u)));

    // The members' own destructors, written out after the body has already
    // emptied the same two vectors.
    object->field_e4 = NFS_AT(soundObjectBaseDispatch);
    FreeVector<4u>(self, 0xecu, 0xf0u, 0xf4u);

    ::nfs::Named<ThisFn>(&::nfs::audio::DestroyWordVectors_70ea70)(Member(self, 0x68u));

    FreeVector<8u>(self, 0x5cu, 0x60u, 0x64u);

    ClearCurrent();
    reinterpret_cast<::nfs::sim::SimActivity*>(self)->Destroy();
}


void NFS_THISCALL Class_008B24E4::DestroyEntry(Class_008B24E4* self) {
    self->Destroy();
}

Class_008B24E4* Class_008B24E4::DeleteIncoming(
    Class_008B24E4* self, const volatile unsigned char* flags) {
    self->Destroy();
    if ((*flags & 1u) != 0u && Opaque(self) != nullptr) {
        memory::FastMem::Global().Free(self, sizeof(Class_008B24E4), nullptr);
    }
    return self;
}

Class_008B24E4* NFS_THISCALL Class_008B24E4::DeleteEntry(Class_008B24E4*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&DeleteIncoming) : "memory");
}

namespace {

template <unsigned Offset>
__attribute__((naked, noipa))
Class_008B24E4* NFS_THISCALL DeleteSpeechInterface(void*, unsigned) {
    asm volatile("sub %0,%%ecx\n\tjmp %P1"
        : : "i"(Offset), "i"(&Class_008B24E4::DeleteEntry));
}

}  // namespace

}  // namespace nfs::audio

NFS_BIND_CODE(0x0070ebf0, nfs::audio::Class_008B24E4::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0070ebf0, nfs::audio::Class_008B24E4::DestroyEntry);
NFS_BIND_CODE(0x0070f8d0, nfs::audio::Class_008B24E4::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x0070f8d0, nfs::audio::Class_008B24E4::DeleteEntry);
NFS_BIND_CODE(0x0070ef10, nfs::audio::DeleteSpeechInterface<0x08>);
NFS_DIAGNOSTIC_CODE(0x0070ef10, nfs::audio::DeleteSpeechInterface<0x08>);
NFS_BIND_CODE(0x0070ef20, nfs::audio::DeleteSpeechInterface<0x2c>);
NFS_DIAGNOSTIC_CODE(0x0070ef20, nfs::audio::DeleteSpeechInterface<0x2c>);
NFS_BIND_CODE(0x0070ef30, nfs::audio::DeleteSpeechInterface<0x38>);
NFS_DIAGNOSTIC_CODE(0x0070ef30, nfs::audio::DeleteSpeechInterface<0x38>);

NFS_BIND_CODE(0x007034e0, nfs::audio::Class_008B24E4::ClearCurrent);
NFS_DIAGNOSTIC_CODE(0x007034e0, nfs::audio::Class_008B24E4::ClearCurrent);
