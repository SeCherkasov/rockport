#include "core/hook.h"
#include "game/audio/controllers/physics_sound_controller.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
unsigned HeapLargestFreeBlock(unsigned flags);
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory



// Another factory of zEAXSound.obj, the same three steps as audio/
// sndbasenew.cpp (0x004BF8C0) with 0xD0 bytes wanted and the object of
// 0x004C59D0 built in them. Its only reference is the word at 0x008EE730,
// a factory table, so nothing calls it by `call rel32`.

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    T* place = reinterpret_cast<T*>(address);
    __asm__("" : "+r"(place));
    return *place;
}

// 0x00464080 -- HeapLargestFreeBlock, cdecl, one word (memory/heap.cpp).
using Largest4c8620Fn = unsigned(unsigned pool);
// 0x00465A70 -- HeapAlloc, cdecl, size then tag (memory/heap.cpp).
using Alloc4c8620Fn = void*(unsigned size, unsigned tag);
// 0x00464A50 -- HeapDumpPool, cdecl, three words (memory/heap.cpp).
using Dump4c8620Fn = void(unsigned pool, int first, int last);

constexpr auto kPool4c8620 = NFS_DATA_LOCATION(data_008EE558);
constexpr unsigned kWanted4c8620 = 0xd0u;

void* Take4c8620(unsigned tag) {
    if (static_cast<int>(::nfs::Named<Largest4c8620Fn>(&::nfs::memory::HeapLargestFreeBlock)(
            Global<unsigned>(NFS_LOCATION_ADDRESS(kPool4c8620)))) >=
        static_cast<int>(kWanted4c8620)) {
        return ::nfs::Named<Alloc4c8620Fn>(&::nfs::memory::HeapAlloc)(
            kWanted4c8620, (Global<unsigned>(NFS_LOCATION_ADDRESS(kPool4c8620)) & 0xfu) + tag);
    }
    ::nfs::CodeAt<Dump4c8620Fn>(0x00464a50u)(Global<unsigned>(NFS_LOCATION_ADDRESS(kPool4c8620)),
                                             0, 0x7fffffff);
    return ::nfs::Named<Alloc4c8620Fn>(&::nfs::memory::HeapAlloc)(kWanted4c8620, tag);
}

}  // namespace

// 0x004C59D0 -- the sound object's constructor, thiscall, bare `ret`,
// answers self through PhysicsSoundController::Construct.

// 0x004C8620, 275 bytes. The argument picks the tag: nought 0x1000, else
// 0x1040. The pool at ds:0x008EE558 is asked for its largest block; below
// 0xD0 (signed, `jl`) it is dumped first and the tag goes in without the
// pool's index. No block answers nought; a block is built by 0x004C59D0 and
// its answer is ours. The store of ds:0x008EE728 into the argument's slot
// and the 0/1 state word are the EH frame's bookkeeping. cdecl, one word,
// bare `ret`.
void* Make_4c8620(int variant) {
    void* const block =
        variant == 0 ? Take4c8620(0x1000u) : Take4c8620(0x1040u);
    if (block == nullptr) {
        return nullptr;
    }
    return static_cast<PhysicsSoundController*>(block)->Construct();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004c8620, nfs::audio::Make_4c8620);
NFS_DIAGNOSTIC_CODE(0x004c8620, nfs::audio::Make_4c8620);
