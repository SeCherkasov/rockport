#include "game/render/particles/xbox360_particles.h"
#include "game/render/geometry/render_pools.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/memory/pools/slotpool.h"
// 0x0050C260 -- build one node per collection reference and hang them off
// the owner's ring.
//
// The owner keeps a bound handle at +0x70. Behind that handle is a record
// with two parallel arrays: references at +0x00, twelve bytes each, and a
// pair of floats at +0x50, eight bytes each. For every reference this body
// resolves the collection it names, takes a node out of the pool behind
// 0x00916064, constructs it against that collection, gives it the owner's
// transform and the matching float pair, and appends it to the doubly
// linked ring whose sentinel is the owner's +0x08.
//
// The two arrays are meant to be the same length. When they are not, the
// count is taken from the reference array alone and every node gets the
// literal range 0.0f .. 999999.0f instead of a pair of its own -- the test
// at 0x0050C2AB, whose answer is kept in a frame byte and read back inside
// the loop at 0x0050C360.
//
// Convention: `this` arrives in ecx (`mov ebp,ecx` at 0x0050C27A) and all
// three epilogues end on `ret 0x4` (0x0050C458, 0x0050C490, 0x0050C4A6) --
// thiscall with one stack argument. That argument is never read: the
// furthest frame slot the body touches is the handle at the top of its own
// locals. The answer is the byte in al -- 1 at 0x0050C447, 0 at 0x0050C47F
// and 0x0050C499.
//
// Note the register save: `push edi` at 0x0050C294 stands inside the first
// branch, so the early refusal at 0x0050C493 pops three registers where the
// other two epilogues pop four. That is scheduling, not two frames.
//
// The SEH frame (0x0050C260..0x0050C26E, the state words at 0x0050C31A,
// 0x0050C330, 0x0050C348, 0x0050C408 and 0x0050C46F, the unregistration at
// 0x0050C44E) is scaffolding of the C++ exception machinery -- it releases
// the handle when a throw crosses the loop -- and has no source form; the
// module is built -fno-exceptions and every ordinary path releases the
// handle itself.

#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emitter.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
unsigned NFS_THISCALL ArrayGetCount(const Array* array);
void NFS_THISCALL HandleRelease(CollectionHandle* self);
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib
namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}  // namespace nfs::math
namespace nfs::memory {
}  // namespace nfs::memory



namespace nfs::render {
namespace {
using ::nfs::attrib::Array;
using ::nfs::attrib::Collection;
using ::nfs::attrib::CollectionRef;
using ::nfs::attrib::CollectionHandle;
using ::nfs::attrib::kArrayHeaderSize;

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The owner is an EmitterGroup (render/emittergroup.h). The handle it holds
// is field_70: its +0x04 is the collection and its +0x08 the record, which is
// what makes the two `[esi+0x4]` / `[esi+0x8]` reads at 0x0050C280 and
// 0x0050C291 a CollectionHandle rather than anything else. The ring sentinel
// is field_8 (+0x08 next, +0x0C prev), the ring count the word field_1c
// (0x0050C400), the transform starts at field_20 and field_64 takes the
// record's trailing word (0x0050C443).

// The node's own fields.
constexpr unsigned kNodeTransformAt = 0x20u;
constexpr unsigned kNodeLowAt       = 0x70u;
constexpr unsigned kNodeHighAt      = 0x74u;

// The two arrays inside the record, and the eight-byte header each carries.
constexpr unsigned kRefArrayAt  = 0x00u;
constexpr unsigned kPairArrayAt = 0x50u;
constexpr unsigned kRefStride   = 0x0cu;   // sizeof(CollectionRef)
constexpr unsigned kPairStride  = 0x08u;

// The pool the nodes come out of, and the once-only complaint flag raised
// when it is empty (0x0050C45B).
constexpr auto kNodePoolAt = [] { return ::nfs::render::kEmitterPool.Address(); };
constexpr auto kPoolEmptyAt = NFS_DATA_LOCATION(bss_0091C1A0);

// The range a node gets when the two arrays disagree in length, 0x0050C3E2.
constexpr float kDefaultLow  = 0.0f;
constexpr float kDefaultHigh = 999999.0f;

using CountFn        = unsigned NFS_THISCALL(const Array*);
using DefaultValueFn = void*(unsigned);
using BindFn         = CollectionHandle* NFS_THISCALL(CollectionHandle*,
                                                      Collection*, unsigned,
                                                      void*);
using AllocateFn     = void*(void*);
using CopyTransformFn = void(void*, const void*);
using ReleaseFn      = void NFS_THISCALL(CollectionHandle*);

unsigned Count(const void* array) {
    return ::nfs::Named<CountFn>(&::nfs::attrib::ArrayGetCount)(
        static_cast<const Array*>(array));
}

}  // namespace

bool EmitterGroup::CreateEmitters() {
    void* const self = this;
    EmitterGroup* const group = this;

    // 0x0050C27D. An unbound handle has nothing to walk.
    CollectionHandle* const source =
        static_cast<CollectionHandle*>(group->field_70);
    if (source->collection == nullptr) {  // 0x0050C285
        return false;
    }

    void* const record = xbox360_particles::EmitterAttributeBase(source);
    const int count = static_cast<int>(Count(record));

    // 0x0050C2A6. The pair array is only used when it is exactly as long as
    // the reference array; a short one is not walked short, it is ignored.
    const bool paired =
        Count(static_cast<unsigned char*>(record) + kPairArrayAt) ==
        static_cast<unsigned>(count);

    // 0x0050C2BA. An empty reference array is a refusal, not an empty walk.
    if (count == 0) {
        return false;
    }

    for (int index = 0; index < count; ++index) {
        // 0x0050C2D2. Both the record and the count are read again every
        // step, because MSVC folded neither.
        void* const refs = record;
        CollectionRef* reference;
        if (static_cast<unsigned>(index) < Count(refs)) {
            reference = reinterpret_cast<CollectionRef*>(
                static_cast<unsigned char*>(refs) + kArrayHeaderSize +
                static_cast<unsigned>(index) * kRefStride);
        } else {
            reference = static_cast<CollectionRef*>(
                ::nfs::Named<DefaultValueFn>(&::nfs::attrib::DefaultValuePtr)(kRefStride));
        }

        // External profile records are immutable, including RefSpec caches.
        CollectionRef retained{};
        const bool overlay = record != reinterpret_cast<void*>(source->base);
        if (overlay) retained.CopyFrom(reference);
        Collection* const collection = overlay ? retained.Resolve() : reference->Resolve();
        if (collection == nullptr) {  // 0x0050C2FD
            if (overlay) retained.Release();
            continue;
        }

        // 0x0050C30E. The handle exists only so that the node's constructor
        // has the collection bound while it reads it.
        CollectionHandle handle;
        ::nfs::CodeAt<BindFn>(0x004fd750u)(&handle, collection, 0, nullptr);
        if (overlay) retained.Release();

        // 0x0050C313. The pool pointer is the word at 0x00916064, not the
        // address itself.
        void* const block =
            reinterpret_cast<::nfs::memory::SlotPool*>(Global<void*>(NFS_LOCATION_ADDRESS(kNodePoolAt)))->Allocate();
        void* const node =
            block != nullptr
                ? static_cast<Emitter*>(block)->Initialize(
                      reinterpret_cast<unsigned>(collection), self)
                : nullptr;
        if (node == nullptr) {  // 0x0050C34D
            // 0x0050C45B. Complained about once for the life of the process.
            if (Global<unsigned char>(NFS_LOCATION_ADDRESS(kPoolEmptyAt)) == 0) {
                Global<unsigned char>(NFS_LOCATION_ADDRESS(kPoolEmptyAt)) = 1;
            }
            ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
            return false;
        }

        // 0x0050C35B. Sixteen floats, the owner's transform into the node's.
        ::nfs::Named<CopyTransformFn>(&::nfs::math::CopyMatrix4x4_444fe0)(
            static_cast<unsigned char*>(node) + kNodeTransformAt,
            &group->field_20);

        if (paired) {
            // 0x0050C36F. The pair array carries its own header, so its
            // elements start at +0x58 of the record.
            void* const pairs =
                static_cast<unsigned char*>(record) + kPairArrayAt;
            const float* pair;
            if (static_cast<unsigned>(index) < Count(pairs)) {
                pair = reinterpret_cast<const float*>(
                    static_cast<unsigned char*>(record) + kPairArrayAt +
                    kArrayHeaderSize +
                    static_cast<unsigned>(index) * kPairStride);
            } else {
                pair = static_cast<const float*>(
                    ::nfs::Named<DefaultValueFn>(&::nfs::attrib::DefaultValuePtr)(kPairStride));
            }

            float low = pair[0];
            float high = pair[1];
            // 0x0050C3A6 and 0x0050C3B3. Two comparisons of the same two
            // values: the first sends `equal` to the reset, the second sends
            // `greater` there as well and leaves `less` alone. An unordered
            // pair reaches neither -- 0x44 leaves only `equal` on its branch
            // and 0x41 with `jne` tests ZF, not parity -- so a NaN keeps
            // whatever it read, and `low >= high` says exactly that in C++.
            if (low >= high) {  // 0x0050C3BE
                low = 0.0f;
                high = 1.0f;
            }
            At<float>(node, kNodeLowAt) = low;
            At<float>(node, kNodeHighAt) = high;
        } else {
            // 0x0050C3E2.
            At<float>(node, kNodeLowAt) = kDefaultLow;
            At<float>(node, kNodeHighAt) = kDefaultHigh;
        }

        // 0x0050C3F0. Append at the tail of the ring: the sentinel is the
        // owner's +0x08, its +0x00 the next link and its +0x04 the previous.
        void* const sentinel = &group->field_8;
        void* const tail = group->field_c;
        At<void*>(tail, 0) = node;
        At<void*>(sentinel, 4) = node;
        At<void*>(node, 4) = tail;
        At<void*>(node, 0) = sentinel;
        ++group->field_1c;  // 0x0050C400, a word

        ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
    }

    // 0x0050C438. The record's own trailing word goes to the owner.
    group->field_64 = At<unsigned>(record, 0x84);
    return true;
}

}  // namespace nfs::render

namespace nfs::attrib {
bool NFS_THISCALL EmitterGroup_SetEmitters(void* self, void* unused) {
    static_cast<void>(unused);
    return static_cast<::nfs::render::EmitterGroup*>(self)->CreateEmitters();
}
}

NFS_BIND_CODE(0x0050c260, nfs::attrib::EmitterGroup_SetEmitters);
NFS_DIAGNOSTIC_CODE(0x0050c260, nfs::attrib::EmitterGroup_SetEmitters);

namespace nfs::render {
// 0x00503C00. Copy a three-float vector into +0x60 of every node of the ring
// whose sentinel is +0x8. The first component moves as an integer word --
// the original uses a general register for it and x87 only for the other two.
void EmitterGroup::SetInheritedVelocity(const float* value) {
    void* const self = this;
    EmitterGroup* const group = this;
    char* const sentinel = static_cast<char*>(self) + 0x8;
    char* node = reinterpret_cast<char*>(group->field_8);
    while (node != sentinel) {
        const unsigned raw = *reinterpret_cast<const unsigned*>(&value[0]);
        const float second = value[1];
        const float third = value[2];
        At<unsigned>(node, 0x60) = raw;
        At<float>(node, 0x64) = second;
        At<float>(node, 0x68) = third;
        node = At<char*>(node, 0);
    }
}

void NFS_THISCALL EmitterGroup_SetInheritVelocity(void* self, const float* value) {
    static_cast<EmitterGroup*>(self)->SetInheritedVelocity(value);
}
}

NFS_BIND_CODE(0x00503c00, nfs::render::EmitterGroup_SetInheritVelocity);
NFS_DIAGNOSTIC_CODE(0x00503c00, nfs::render::EmitterGroup_SetInheritVelocity);
