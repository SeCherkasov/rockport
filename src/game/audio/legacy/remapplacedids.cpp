#include "game/audio/legacy/cstate_base.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep24 {
}  // namespace nfs::sweep24



// RemapPlacedIds, zEAXSound2.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// A virtual slot read afresh at every call site, the way the original reads it:
// the object's first word is the table, the offset is the slot.
template <class Fn>
inline Fn* Vt(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn**>(table + offset);
}

// 0x004D9090 -- thiscall, no stack arguments, bare `ret`; it reads ecx as
// `this` with `mov ebp,ecx`. This is the tail of RemapPlacedIds below, so the
// value it leaves in eax is that body's own answer.
using FinishRemapFn = int NFS_THISCALL(void* self);
// Slots +0xc and +0x10 of a placement record: fetch the id at an index, and
// store the mapped id back. Both thiscall with one stack argument, `ret 4`.
// The fetch answers -1 once the index runs past the end.
using RecordIdFn = int NFS_THISCALL(void* record, int index);
using RecordSetIdFn = void NFS_THISCALL(void* record, int mapped);

}  // namespace

// One chain of placement records, walked the way the original walks it.
//
// The chain is singly linked through +0x04. For each record the ids are read
// through slot +0xc by index until it answers -1, and each one is mapped and
// written back through slot +0x10.
//
// The double read is not an oversight of the transcription: the original calls
// slot +0xc twice per turn -- once as the loop's own test and once to fetch
// what it is about to map -- and both calls are virtual, so dropping one would
// drop whatever the second one does. The shape is therefore a test before the
// loop and a test at the bottom, with the fetch inside, rather than a single
// read hoisted into a for-condition.
//
// The original has this loop inlined twice, once per chain; one helper called
// twice is the same work.
void RemapChain(void* self, void* chain) {
    for (void* record = chain; record != nullptr;
         record = At<void*>(record, 0x04)) {
        int index = 0;
        if (Vt<RecordIdFn>(record, 0x0c)(record, index) == -1) continue;
        do {
            const int id = Vt<RecordIdFn>(record, 0x0c)(record, index);
            // The record consumes the full returned control pointer as a raw word.
            const int mapped = __builtin_bit_cast(int, reinterpret_cast<unsigned>(
                CSTATE_Base::AddControl(static_cast<CSTATE_Base*>(self), id)));
            Vt<RecordSetIdFn>(record, 0x10)(record, mapped);
            ++index;
        } while (Vt<RecordIdFn>(record, 0x0c)(record, index) != -1);
    }
}

// 0x004F2C60 -- remap every id held by the two placement chains after a world
// load. thiscall, no stack arguments.
//
// The convention is read off the tail rather than off an epilogue: the body
// ends `mov ecx,ebx; jmp 0x004D9090`, and 0x004D9090 is thiscall with a bare
// `ret`, so nothing is taken off the stack and the sole call site at 0x004F4AC0
// pushes nothing. The value that call leaves in eax is this function's answer,
// so the body returns it rather than being declared void.
//
// +0x30 is cleared first, +0x24 is the chain of one kind and +0x20 of the
// other.
int NFS_THISCALL RemapPlacedIds_4f2c60(void* self) {
    At<unsigned>(self, 0x30) = 0;
    RemapChain(self, At<void*>(self, 0x24));
    RemapChain(self, At<void*>(self, 0x20));
    return ::nfs::CodeAt<FinishRemapFn>(0x004d9090u)(self);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004f2c60, nfs::audio::RemapPlacedIds_4f2c60);
NFS_DIAGNOSTIC_CODE(0x004f2c60, nfs::audio::RemapPlacedIds_4f2c60);
