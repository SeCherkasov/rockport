#include "game/render/particles/xbox360_particles.h"
#include "game/render/geometry/render_pools.h"
#include "game/render/device/scene_effect_settings.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/memory/pools/slotpool.h"
#include "core/field.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emittersystem.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/pools/objpool.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
unsigned NFS_THISCALL ArrayGetCount(const Array* array);
unsigned NFS_THISCALL HandleGetCollectionKey(CollectionHandle* self);
void NFS_THISCALL HandleRelease(CollectionHandle* self);
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib
namespace nfs::file {
}  // namespace nfs::file
namespace nfs::memory {
}  // namespace nfs::memory
namespace nfs::render {
}  // namespace nfs::render
namespace nfs::stl {
unsigned NFS_THISCALL EmitterSystem_FindLibrary(void* self, unsigned key);
}  // namespace nfs::stl



// 0x0050C7B0 -- admit one node, described by an attribute collection, into the
// manager's ring at +0x378, refusing it when the manager is over budget.
//
// Ten call sites, and 0x0050CBE0 shows the shape of every one of them: look a
// collection up by name inside class 0xABA86E60, and if it is there, hand the
// collection itself and a word of flags to this function. So the first stack
// argument is a `Collection*`, not a key -- the bind at 0x0050C801 is
// `HandleBind<Bind_4fd630>`, whose source is a resolved collection.
//
// thiscall with two stack arguments and `ret 8` at 0x0050CA04 and 0x0050CADC;
// the answer in eax is the node, or null on every refusal (`xor eax,eax` at
// 0x0050C9F1, and `mov eax,esi` at 0x0050CACE reached with esi still nought).
//
// The body is four stages:
//
//   * the gates. The master byte at 0x008F86EC (0x0050C7CE), a null collection
//     (0x0050C7F2), the class's default collection (0x0050C813 -- the same
//     0xEEC2271A that bind.cpp names), and a nameless one (0x0050C829);
//   * the refs. The handle's base is an Array of twelve-byte CollectionRefs,
//     and every one of them has to resolve (0x0050C850..0x0050C88C). One that
//     does not stops the walk and refuses the node;
//   * the budget. Two ceilings, either of which alone counts as over: the
//     running total at +0x394 plus this collection's element count above 500,
//     or the live node count at +0x390 at 200 or more (0x0050C8A7). Bit 18 of
//     the flags word licenses an eviction pass before the ceiling is asked
//     again;
//   * the node. A block out of the pool whose pointer lives at 0x00916068,
//     built by 0x0050C650, given a zero vector and whatever the manager's
//     sorted table holds for the collection's name, then linked at the tail.
//
// Two things the original does that read oddly and are kept because they are
// what the bytes do:
//
//   * the collection key is asked for twice at the head (0x0050C80E and
//     0x0050C822) and the element count twice per iteration (0x0050C838 and
//     0x0050C85A). MSVC folded neither, and folding them here would lose a
//     call `make calls` counts;
//   * the eviction pass subtracts sizes from a shortfall that is negative
//     from the start whenever the node-count ceiling, and not the total, is
//     what put the manager over. `lea edi,[ecx-0x1F4]` at 0x0050C8EA does not
//     ask which ceiling tripped.
//
// The SEH frame is unwind bookkeeping for the handle and is not reproduced;
// the module is built `-fno-exceptions`. Its state writes -- [esp+0x5C] at
// 0x0050C80A, 0x0050C9E4, 0x0050CA1C, 0x0050CA3A and 0x0050CABC -- go with it.

namespace nfs::render {
namespace {
using ::nfs::attrib::Array;
using ::nfs::attrib::Collection;
using ::nfs::attrib::CollectionHandle;
using ::nfs::attrib::CollectionRef;
using ::nfs::attrib::kArrayHeaderSize;

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x004FD630 -- thiscall, three stack arguments, `ret 0xC`. Ours since
// attrib/bind.cpp as HandleBind<Bind_4fd630>, hence CodeAt.
using BindFn = CollectionHandle* NFS_THISCALL(CollectionHandle* self,
                                              Collection* source,
                                              unsigned unknown_0c,
                                              void* unknown_00);

// 0x00452430 Attrib_HandleGetCollectionKey -- thiscall, no stack arguments,
// bare `ret`. Ours since attrib/handle.cpp.
using HandleKeyFn = unsigned NFS_THISCALL(CollectionHandle* handle);

// 0x0045A430 Attrib_HandleRelease -- thiscall, no stack arguments, bare `ret`.
// Ours since attrib/handle.cpp.
using ReleaseFn = void NFS_THISCALL(CollectionHandle* handle);

// 0x00452940 Attrib_ArrayGetCount -- thiscall, no stack arguments, bare `ret`;
// reads the sixteen-bit count at +0x02. Ours since attrib/attrib.cpp.
using ArrayCountFn = unsigned NFS_THISCALL(const Array* array);

// 0x006269B0 Attrib_DefaultValuePtr -- cdecl, one stack argument, bare `ret`.
// Two instructions: the argument is ignored and the shared block of zeros
// comes back. Ours since attrib/defaults.cpp.
using DefaultValueFn = void*(unsigned size);

// 0x005094C0 -- thiscall, no stack arguments, bare `ret`. Takes the node off
// whatever it is standing on before the block goes back to the pool. Not ours,
// hence OriginalAt.

// 0x00463CA0 Pool_Free -- cdecl, two stack arguments, bare `ret`. Ours since
// memory/objpool.cpp.
using PoolFreeFn = void(void* pool, void* block);

// 0x00466340 -- cdecl, one stack argument; an adapter that moves the argument
// into ecx and tail-jumps into the allocator at 0x00465F70. Ours since
// memory/adapter.cpp.
using PoolAllocFn = void*(void* pool);

// 0x0050C650 -- thiscall, two stack arguments, `ret 8`; the answer is `this`.
// Ours since attrib/ecstasyhelpers.cpp as ConstructNode_50c650.

// 0x00503C30 -- thiscall, no stack arguments, bare `ret`; raises bit 4 across
// the node's child ring. Ours since render/clearpair.cpp.

// 0x00503C00 -- thiscall, one stack argument, `ret 4`; the argument is three
// floats. Ours since render/resetemittergroupsetinheritvelocity.cpp.

// 0x00503BC0 -- thiscall, one stack argument, `ret 4`. Ours since
// file/chunkbindings.cpp.

// 0x00509540 -- thiscall, one stack argument, `ret 4`; the manager's own
// sorted table, at +0x39C and +0x3A0. Ours since stl/sortedmap.cpp.
using SortedFindFn = unsigned NFS_THISCALL(void* self, unsigned key);

// The manager. Only the tail of it is touched here, so it is spelled as
// offsets rather than as a structure.
constexpr unsigned kRingAt = 0x378u;      // sentinel: next at +0x378, previous
                                          // at +0x37C
constexpr unsigned kLiveCountAt = 0x390u;
constexpr unsigned kTotalAt = 0x394u;

// A node. +0x00 and +0x04 are the ring this function links it into; +0x18 is
// the flag word ConstructNode_50c650 writes; +0x1C is the sixteen-bit size the
// eviction pass subtracts.
constexpr unsigned kNodeNextAt = 0x00u;
constexpr unsigned kNodePreviousAt = 0x04u;
constexpr unsigned kNodeFlagsAt = 0x18u;
constexpr unsigned kNodeSizeAt = 0x1cu;

// The three bits the eviction pass asks about. A node is a candidate only when
// the first is set and neither of the other two is (0x0050C910, 0x0050C91D,
// 0x0050C924). The `jbe` at 0x0050C91B is `je`: `test` clears CF, so CF|ZF is
// ZF alone.
constexpr unsigned kNodeEvictable = 0x08000000u;
constexpr unsigned kNodePinned = 0x00040000u;
constexpr unsigned kNodeBusy = 0x04000000u;

// Bit 18 of the caller's flag word: `shr eax,0x12; and al,1` at 0x0050C8C4.
constexpr unsigned kFlagMayEvict = 0x00040000u;

// The collection every class keeps for the case where the asked-for one is
// not there. bind.cpp and lookup.cpp know it by the same number; it is spelled
// again here rather than shared because neither of them puts it in a header.
constexpr unsigned kDefaultCollectionKey = 0xeec2271au;

// The two ceilings, 0x0050C8A7 and 0x0050C8AF.
constexpr unsigned kTotalCeiling = 0x1f4u;
constexpr unsigned kLiveCeiling = 0xc8u;

void* Pool() { return Global<void*>(::nfs::render::kEmitterGroupPool.Address()); }

// 0x0050C9D0 -- the complaint is a latch, not a counter: it is set once and
// nothing here ever clears it.
void Complain() {
    if (Global<unsigned char>(NFS_AT(bss_0091C1A1)) == 0) {
        Global<unsigned char>(NFS_AT(bss_0091C1A1)) = 1;
    }
}

// 0x0050C8D9..0x0050C9A7 -- the eviction pass, in two walks of the same ring.
//
// The first walk frees every evictable node until the shortfall is met and at
// least one node has gone; the second runs only if the first reached the
// sentinel without freeing enough, and frees the first node that is not
// pinned, whatever else it is.
//
// Both read the successor before the free, because the block goes back to the
// pool and the link is inside it.
void Evict(void* self, unsigned total) {
    auto* const system = static_cast<EmitterSystem*>(self);
    void* const sentinel = &system->field_378;
    void* node = system->field_378;

    unsigned shortfall = total - kTotalCeiling;
    unsigned budget = 1;
    bool done = false;

    while (node != sentinel) {
        auto* const group = static_cast<volatile ::nfs::render::EmitterGroup*>(node);
        const unsigned flags = group->field_18;
        void* const next = group->field_0;

        if ((flags & kNodeEvictable) != 0 && (flags & kNodePinned) == 0 &&
            (flags & kNodeBusy) == 0) {
            shortfall -= reinterpret_cast<::nfs::render::EmitterGroup*>(node)->field_1c;
            --budget;
            static_cast<EmitterGroup*>(node)->ReleaseResources();
            ::nfs::CodeAt<PoolFreeFn>(0x00463ca0u)(Pool(), node);
            if (static_cast<int>(shortfall) <= 0 && static_cast<int>(budget) <= 0) {
                done = true;
            }
        }

        if (done) {
            return;
        }
        node = next;
    }

    // 0x0050C969 -- the sentinel came round and nothing has stopped the walk.
    node = system->field_378;
    while (node != sentinel) {
        auto* const group = static_cast<volatile ::nfs::render::EmitterGroup*>(node);
        const unsigned flags = group->field_18;
        void* const next = group->field_0;
        if ((flags & kNodePinned) == 0) {
            static_cast<EmitterGroup*>(node)->ReleaseResources();
            ::nfs::CodeAt<PoolFreeFn>(0x00463ca0u)(Pool(), node);
            return;
        }
        node = next;
    }
}

}  // namespace

EmitterGroup* EmitterSystem::CreateGroup(::nfs::attrib::Collection* source,
                                         unsigned flags) {
    void* const self = this;
    auto* const system = static_cast<EmitterSystem*>(self);
    // 0x0050C7CE -- the master gate. Nothing is admitted while it is clear,
    // and this path is taken before the handle exists, so nothing is released.
    if (::nfs::render::ParticleEmissionEnabled() == 0) {
        return nullptr;
    }

    // 0x0050C7E4 -- read once into a frame byte and consulted at 0x0050C9AB,
    // after the eviction pass rather than before it. Set, it waives the
    // ceiling entirely.
    const unsigned char waive = EmitterCinematicActive();

    // 0x0050C7F2 -- likewise before the bind.
    if (source == nullptr) {
        return nullptr;
    }

    CollectionHandle handle;
    CodeAt<BindFn>(0x004fd630u)(&handle, source, 0u, nullptr);

    // 0x0050C813 -- the handle landed on the class's default collection, which
    // means the asked-for one is not there.
    if (::nfs::Named<HandleKeyFn>(&::nfs::attrib::HandleGetCollectionKey)(&handle) == kDefaultCollectionKey) {
        ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
        return nullptr;
    }
    // 0x0050C822 -- asked a second time, and MSVC did not fold it away.
    if (::nfs::Named<HandleKeyFn>(&::nfs::attrib::HandleGetCollectionKey)(&handle) == 0) {
        ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
        return nullptr;
    }

    // 0x0050C838 -- the handle's base is an Array of CollectionRefs, and its
    // count is what the budget is measured in.
    const unsigned count =
        ::nfs::Named<ArrayCountFn>(&::nfs::attrib::ArrayGetCount)(reinterpret_cast<Array*>(xbox360_particles::EmitterAttributeBase(&handle)));

    // 0x0050C850..0x0050C88C -- every reference has to resolve. The walk stops
    // at the first that does not, and the node is refused.
    bool resolved = true;
    unsigned offset = 0;
    for (int index = 0; index < static_cast<int>(count); ++index) {
        auto* const array = reinterpret_cast<Array*>(xbox360_particles::EmitterAttributeBase(&handle));

        // 0x0050C85A -- the count again, off the same header, and unsigned
        // here where the outer bound is signed. Past the end the original
        // reads the shared block of zeros instead of the element.
        CollectionRef* element;
        if (static_cast<unsigned>(index) <
            ::nfs::Named<ArrayCountFn>(&::nfs::attrib::ArrayGetCount)(array)) {
            element = reinterpret_cast<CollectionRef*>(
                reinterpret_cast<unsigned char*>(array) + kArrayHeaderSize +
                offset);
        } else {
            element = static_cast<CollectionRef*>(
                ::nfs::Named<DefaultValueFn>(&::nfs::attrib::DefaultValuePtr)(sizeof(CollectionRef)));
        }

        if (reinterpret_cast<void*>(array) != reinterpret_cast<void*>(handle.base)) {
            CollectionRef local{};
            local.CopyFrom(element);
            resolved = local.Resolve() != nullptr;
            local.Release();
        } else if (element->Resolve() == nullptr) {
            resolved = false;
        }

        offset += sizeof(CollectionRef);
        if (!resolved) {
            break;
        }
    }

    // 0x0050C893
    if (!resolved) {
        ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
        return nullptr;
    }

    // 0x0050C89F -- either ceiling alone puts the manager over.
    const unsigned total = static_cast<unsigned>(system->field_394) + count;
    const bool over = total > kTotalCeiling ||
                      static_cast<unsigned>(system->field_390) >= kLiveCeiling;

    // 0x0050C8C4
    const bool may_evict = ((flags >> 18) & 1u) != 0;
    static_assert(kFlagMayEvict == (1u << 18),
                  "bit 18 is the licence to evict");

    if (over && may_evict) {
        Evict(self, total);
    }

    // 0x0050C9AB -- the ceiling is asked again on the numbers the eviction
    // left behind, and the waiver skips the question altogether.
    if (waive == 0) {
        const unsigned again = static_cast<unsigned>(system->field_394) + count;
        if (again > kTotalCeiling ||
            static_cast<unsigned>(system->field_390) >= kLiveCeiling) {
            Complain();
            ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
            return nullptr;
        }
    }

    // 0x0050CA07
    void* const block = reinterpret_cast<::nfs::memory::SlotPool*>(Pool())->Allocate();
    void* node = nullptr;
    if (block != nullptr) {
        node = static_cast<EmitterGroup*>(block)->Initialize(
            reinterpret_cast<int>(source), static_cast<int>(flags));
    }
    if (node == nullptr) {
        // 0x0050CA3F -- a refused block joins the budget refusal, latch and
        // all.
        Complain();
        ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
        return nullptr;
    }

    // 0x0050CA43
    reinterpret_cast<::nfs::render::EmitterGroup*>(node)->EnableEmission();

    // 0x0050CA4C -- twelve bytes of frame, pushed and then zeroed word by
    // word, which is a vector of three at the origin.
    const float origin[3] = {0.0f, 0.0f, 0.0f};
    static_cast<EmitterGroup*>(node)->SetInheritedVelocity(origin);

    // 0x0050CA6E -- whatever the manager's sorted table holds under the
    // collection's name, offset by sixteen.
    const unsigned key = ::nfs::Named<HandleKeyFn>(&::nfs::attrib::HandleGetCollectionKey)(&handle);
    const unsigned found = ::nfs::Named<SortedFindFn>(&::nfs::stl::EmitterSystem_FindLibrary)(self, key);
    if (found != 0) {
        reinterpret_cast<::nfs::render::EmitterGroup*>(node)->SetTransform(reinterpret_cast<void*>(found + 0x10u));
    }

    // 0x0050CA8A -- the two counters, then the tail of the ring.
    auto* const ordered_system = static_cast<volatile EmitterSystem*>(self);
    const unsigned raised = static_cast<unsigned>(ordered_system->field_394) + count;
    ordered_system->field_390 = static_cast<int>(static_cast<unsigned>(ordered_system->field_390) + 1u);
    ordered_system->field_394 = static_cast<int>(raised);

    void* const sentinel = &system->field_378;
    void* const tail = ordered_system->field_37c;
    reinterpret_cast<::nfs::render::EmitterGroup*>(tail)->field_0 = static_cast<unsigned char*>(node);
    system->field_37c = node;
    reinterpret_cast<::nfs::render::EmitterGroup*>(node)->field_4 = static_cast<unsigned char*>(tail);
    reinterpret_cast<::nfs::render::EmitterGroup*>(node)->field_0 = static_cast<unsigned char*>(sentinel);

    // 0x0050CAB8
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
    return static_cast<EmitterGroup*>(node);
}

}  // namespace nfs::render

namespace nfs::attrib {
void* NFS_THISCALL AdmitNode_50c7b0(void* self, Collection* source, unsigned flags) {
    return static_cast<::nfs::render::EmitterSystem*>(self)->CreateGroup(source, flags);
}
}

NFS_BIND_CODE(0x0050c7b0, nfs::attrib::AdmitNode_50c7b0);
NFS_DIAGNOSTIC_CODE(0x0050c7b0, nfs::attrib::AdmitNode_50c7b0);
