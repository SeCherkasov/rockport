#include "game/audio/controllers/sound_controller.h"
// 0x004BF8C0 -- the factory that makes the object of table 0x00896EA0, of
// zEAXSound.obj.
//
// cdecl, one stack argument, bare `ret` at two exits (0x004BF9E2 and
// 0x004BF9F5), answering the object or nought. It is the same three steps as
// the EAXCar factory next door (0x004B9E60, ours since audio/eaxcarnew.cpp),
// with 0x70 bytes wanted instead of 0x140 and another base underneath.
//
// The argument picks one of two allocation tags, 0x1000 or 0x1040. The pool
// behind ds:0x008EE558 is asked how large a block it could still hand out;
// if that is less than the 0x70 bytes wanted -- and the comparison is
// signed, as the original's `jl` says -- the pool is dumped first and the tag
// goes in without the pool's own index.
//
// A block that did not come back is answered as nought, without a
// constructor. One that did is opened by 0x004D61D0 (SndBase::SndBase, ours
// since audio/constructslot.cpp), given its own table word and eight zero
// fields, in the order the original writes them.
//
// Two stores of the original are not here. At 0x004BF8ED it reads
// ds:0x008EEA9C and puts it into a slot of its own frame, and at 0x004BF947
// and 0x004BF99F it marks that frame slot with 0 or 1; nothing reads either
// back. Those are the unwind bookkeeping of the C++ exception frame
// (0x004BF8C0..0x004BF8DB and the two unregistrations); the module is built
// -fno-exceptions.

#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio
namespace nfs::memory {
unsigned HeapLargestFreeBlock(unsigned flags);
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory



namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    T* place = reinterpret_cast<T*>(address);
    __asm__("" : "+r"(place));
    return *place;
}

// 0x00464080 -- HeapLargestFreeBlock, cdecl, one stack argument. Ours since
// memory/heap.cpp.
using LargestFn = unsigned(unsigned flags);
// 0x00465A70 -- HeapAlloc, cdecl, two stack arguments. Ours since the same.
using HeapAllocFn = void*(unsigned size, unsigned flags);
// 0x00464A50 -- HeapDumpPool, cdecl, three stack arguments. Ours since the
// same.
using DumpPoolFn = void(unsigned pool, int first, int last);
// 0x004D61D0 -- SndBase::SndBase, thiscall, no stack arguments, bare `ret`.
// Ours since audio/constructslot.cpp.

constexpr auto kPoolWord = NFS_DATA_LOCATION(data_008EE558);
constexpr unsigned kWanted = 0x70u;
constexpr auto kVtable = NFS_DATA_LOCATION(rdata_00896EA0);

void* Take(unsigned tag) {
    if (static_cast<int>(
            ::nfs::Named<LargestFn>(&::nfs::memory::HeapLargestFreeBlock)(Global<unsigned>(NFS_LOCATION_ADDRESS(kPoolWord))))
        >= static_cast<int>(kWanted)) {
        return ::nfs::Named<HeapAllocFn>(&::nfs::memory::HeapAlloc)(
            kWanted, (Global<unsigned>(NFS_LOCATION_ADDRESS(kPoolWord)) & 0xfu) + tag);
    }
    ::nfs::CodeAt<DumpPoolFn>(0x00464a50u)(Global<unsigned>(NFS_LOCATION_ADDRESS(kPoolWord)), 0,
                                           0x7fffffff);
    return ::nfs::Named<HeapAllocFn>(&::nfs::memory::HeapAlloc)(kWanted, tag);
}

}  // namespace

void* Make_4bf8c0(int variant) {
    void* const block = variant == 0 ? Take(0x1000u) : Take(0x1040u);
    if (block == nullptr) {
        return nullptr;
    }
    reinterpret_cast<::nfs::audio::SoundController*>(block)->Initialize();
    At<unsigned>(block, 0x28u) = 0;
    At<unsigned>(block, 0x00u) = NFS_LOCATION_ADDRESS(kVtable);
    At<unsigned>(block, 0x24u) = 0;
    At<unsigned>(block, 0x38u) = 0;
    At<unsigned>(block, 0x34u) = 0;
    At<unsigned>(block, 0x30u) = 0;
    At<unsigned>(block, 0x40u) = 0;
    At<unsigned>(block, 0x44u) = 0;
    At<unsigned>(block, 0x48u) = 0;
    return block;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004bf8c0, nfs::audio::Make_4bf8c0);
NFS_DIAGNOSTIC_CODE(0x004bf8c0, nfs::audio::Make_4bf8c0);
