#include "core/original_data/shared/split_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/memory/pools/fast_memory.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "game/memory/runtime_memory.h"
#include "game/containers/ordered_tree_construction.h"
#include "game/containers/ordered_tree_sentinels.h"
#include "game/world/vehicles/car_state_record.h"
#include "game/sim/world.h"
#include "game/thread/system_mutex.h"
#include "game/sim/clock.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void NFS_THISCALL ReadWordTo_78f980(void* self, unsigned* out);
}  // namespace nfs::net
namespace nfs::time {
unsigned NFS_THISCALL TicksSinceEpoch(void* /*self*/);
}  // namespace nfs::time
namespace nfs::world {
int NFS_THISCALL CountSteps_732e40(void* self);
void* NFS_THISCALL Construct_74d510(void* self, void* description);
}  // namespace nfs::world


// 0x0075F200 -- take one peer's record off the bit stream, put it into the
// ring this object keeps, and walk down into whatever the packet says is
// attached to it.
//
// thiscall, `ret 0x8`: the object in ecx, the stream and a flag word on the
// stack. Two callers, and they agree on the shape. 0x0075F4F0 picks
// `[this + index*4 + 8]` out of a table of these objects and hands the chosen
// one the same stream and the same flag word (0x0075F552); and this body calls
// itself at 0x0075F4BD with the child it has just found or made. The recursion
// is not a tail call -- the lock is given back after it returns -- so it is
// written here as an ordinary recursive call.
//
// -- why net -------------------------------------------------------------
//
// Everything read here comes off the bit reader: 0x0078F980 and 0x0078A3A0,
// both ours and both in src/game/net (sessiontable.cpp, and pure11.cpp for the
// reader itself). The two field decoders at 0x0075F425 and 0x0075F43A go
// through 0x00732F90, which is that same reader plus 0x0078A2C0 driven by a
// description object: the bit count is `[spec+0x12C]` and the two descriptions
// are the fixed objects at 0x009B1710 and 0x009B15CC -- the quantizers of
// src/game/net/legacy/quantizers.cpp. The dispatcher above it, 0x0075F4F0, is reached
// from 0x00791F70 and 0x007A0540, and the sibling dispatcher 0x00758E90 of the
// same band is called from src/game/net/legacy/fragmentring.cpp. The band verdict
// `net` and the body agree.
//
// -- the object ------------------------------------------------------------
//
// The first 0xE80 bytes are a ring of thirty-two records, 0x74 bytes each: the
// write index is at +0xF88, the read index at +0xF8C, and 0x0075F2C3 forms the
// record address as `this + index*0x74` -- so the ring starts at offset zero,
// and the staging record at +0xE80 is exactly what follows it. +0xF7C is the
// record being written; +0xF90 the lock; +0xEEC the stamp already accepted;
// +0xF80 the stamp of the packet that last carried the flag bit; +0xF98 the
// latency; +0xF9D and +0xF9E two bytes of state; +0xF6C the tree of children.
//
// -- the SEH frame ---------------------------------------------------------
//
// `push -1`, the scope table at 0x0088166D, the old `fs:0`. Not reproduced:
// the module is built `-fno-exceptions` and there is no unwinder beside the
// game. The try level says exactly what it guards, and it is two `new`s and
// nothing else: level nought over `call 0x0075F1D0` at 0x0075F40E (the twelve
// bytes from FastMem one instruction earlier) and level one over
// `call 0x0074D510` at 0x0075F4A0 (the 0xFA4 bytes from 0x00652AC0). Both
// constructors would give the block back on a throw. Neither can throw here,
// and both allocators answer null rather than throw -- which is why the body
// tests for null right at the call.
//
// -- the stack cookie ------------------------------------------------------
//
// There is none: MSVC 7.1 put /GS checks only on frames holding an array it
// could see, and this frame holds six words.
//
// -- what the body does ----------------------------------------------------
//
// Nothing at all unless 0x006E8D20 answers three, and nothing unless the stamp
// on the packet is past the one already accepted. The stamp comparison at
// 0x0075F24A is `test ah,0x41` with `jnp` to the exit, so the two branches are
// "greater or unordered" against "less or equal" -- which is `stamp <=
// accepted` spelled in C++, false on a not-a-number and so falling through the
// same way the original does.
//
// With the lock held: if the record being written has a positive value at
// +0x68 the ring is stepped on, and a full ring gives the lock back and
// returns without reading another bit. The staging record is copied into the
// ring slot; then, depending on how far the clock has moved since +0xF80, the
// slot is either carried forward to the packet's stamp (0x00740A30) or built
// from scratch (0x00733EC0). 0x007343C0 reads the record proper and answers a
// byte; one more bit follows it, and that bit becomes +0xF9E. When the byte
// differs from the one at +0xF9D, or when the clock has moved far enough past
// the slot's own +0x6C, the slot is blended a fifth of the way towards the
// staging record and the byte is kept. The slot then goes back into staging,
// and the latency at +0xF98 becomes the tick less 0x009B0FC0.
//
// Two floating comparisons decide those two things, and their polarity is not
// the same. 0x0075F303 is `test ah,0x5` with `jp`, which is `!(delta < K)` --
// a not-a-number goes the way of "greater", to 0x00733EC0. 0x0075F385 is
// `test ah,0x41` with `jne` past the block, so the block runs on "greater"
// alone and a not-a-number skips it -- plain `>` in C++.
//
// Finally, if the stream says there is more than one level left, the child
// tree is made if it is not there, two quantized fields are read, the second
// indexes the table of descriptions at 0x008B2BE0, and the first is the key
// the child is looked up or inserted under. A child that was newly inserted
// gets a 0xFA4-byte object built on that description. Then this same body runs
// on the child.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void* Inside(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// Read the cell where the original reads it, at every use, so that GCC keeps
// neither the address nor the value across the two comparisons that want it.
float Constant(unsigned address) {
    return *::nfs::OpaqueAt<const float>(address);
}

constexpr unsigned kRecordWords = 0x1du;   // 0x74 bytes
constexpr unsigned kRecordBytes = 0x74u;
constexpr unsigned kRingSlots = 0x20u;

constexpr unsigned kStagingAt = 0xe80u;
constexpr unsigned kAcceptedAt = 0xeecu;
constexpr unsigned kChildrenAt = 0xf6cu;
constexpr unsigned kCurrentAt = 0xf7cu;
constexpr unsigned kMarkedStampAt = 0xf80u;
constexpr unsigned kWriteIndexAt = 0xf88u;
constexpr unsigned kReadIndexAt = 0xf8cu;
constexpr unsigned kLockAt = 0xf90u;
constexpr unsigned kLatencyAt = 0xf98u;
constexpr unsigned kKeptByteAt = 0xf9du;
constexpr unsigned kBitAt = 0xf9eu;

// Inside one record.
constexpr unsigned kRecordGateAt = 0x68u;
constexpr unsigned kRecordWhenAt = 0x6cu;

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);      // 0.0f
constexpr auto kInterval = NFS_DATA_LOCATION(sharedFloat1p2);  // the clock window
constexpr unsigned kBlendStep = 0x3e4ccccdu; // 0.2f, pushed as a literal

// The table of descriptions the second quantized field indexes.
constexpr auto kDescriptions = NFS_DATA_LOCATION(rdata_008B2BE0);

// The two quantizer descriptions the two fields are read through.
constexpr auto kFirstQuantizer = NFS_DATA_LOCATION(onlineManagerStorage, 0x770);
constexpr auto kSecondQuantizer = NFS_DATA_LOCATION(onlineManagerStorage, 0x62c);

// The epoch the latency is measured from, and the pool the child node comes
// out of.
constexpr auto kFastMem = NFS_DATA_LOCATION(fastMemoryPool);

// SimulationWorld::CurrentState returns the full current state word.
// The `mov ebp,ecx` above it is this body's own prologue, not an argument.

// 0x0078F980, nfs::net::ReadWordTo_78f980. This in ecx, `ret 0x4`.
using ReadWordToFn = void NFS_THISCALL(void* self, unsigned* out);


// 0x007EC1BD and 0x007EC1C8, SystemMutex::Lock / SystemMutex::Unlock. This in
// ecx, bare `ret`.
using LockFn = void NFS_THISCALL(void* self);

// 0x006E8DE0, nfs::math::LoadGlobal9885d8 -- `fld ds:0x009885D8; ret`, the
// clock. Cdecl, and the value is already four bytes wide, so the `fstp
// DWORD PTR` the original puts it through loses nothing.
using ClockFn = float();

// 0x00740A30, nfs::sweep41::CarryForwardToTime. This in ecx, `ret 0x4`. The
// word the original pushes is the stamp it read at the top, and the stamp is
// a float: 0x0075F240 loads that very slot with `fld DWORD PTR`.

// 0x00733EC0, nfs::sweep28::Construct_733ec0. This in ecx, bare `ret`.

// 0x007349B0, nfs::sweep41::BlendRecordTowardSelf. This in ecx, `ret 0x8`.

// 0x0078B2C0, nfs::time::TicksSinceEpoch -- cdecl, no arguments. The
// `mov ecx,0x009B42A4` the original puts in front of it is dead: the thirteen
// bytes there read the tick slot and the epoch and nothing else.
using TicksFn = NFS_THISCALL unsigned (void* /*self*/);

// 0x00732E40. This in ecx, bare `ret`, and it ends in a tail jump to the
// CRT's `_ftol`, so the answer is an integer in eax.
using DepthFn = int NFS_THISCALL(void* stream);

// 0x005D29D0, nfs::memory::FastMemAlloc. This in ecx on the pool at
// 0x00925B30, `ret 0x8`.

// 0x0075F1D0, the native constructor. This in ecx, bare `ret`, and the
// object comes back in eax.

// 0x00732F90. This in ecx on the stream, `ret 0x8`. Reads `[spec+0x12C]` bits
// and hands them to 0x0078A2C0 on the description; the answer goes through the
// pointer. The `push ecx` at its head is MSVC reserving four bytes, not an
// argument -- ecx is the stream, and it is never written before the nested
// call.
using DecodeFieldFn = void NFS_THISCALL(void* stream, unsigned* out,
                                        const void* spec);

// 0x0075DB90, nfs::stl::TreeInsertUnique<nfs::stl::Node18>. This in ecx,
// `ret 0x8`. The pair comes back through the buffer the caller pushes first
// and in eax as well, which is why the original reads `[eax]` and `[eax+4]`.
struct InsertResult {
    void* node;
    unsigned char added;
};
using InsertFn = InsertResult* NFS_THISCALL(void* self, InsertResult* result,
                                            const unsigned* value);

// 0x0074D510. This in ecx, `ret 0x4`: the constructor half of the second
// `new`, taking the description the table gave.
using MakeFn = void* NFS_THISCALL(void* self, void* description);

}  // namespace

void NFS_THISCALL StepRecord_75f200(void* self, void* stream, unsigned flags) {
    if (::nfs::sim::SimulationWorld::CurrentState() != 3u) {
        return;
    }

    // Not cleared first: 0x0078F980 writes the word on every path.
    unsigned stampBits;
    ::nfs::Named<ReadWordToFn>(&::nfs::net::ReadWordTo_78f980)(stream, &stampBits);
    const float stamp = __builtin_bit_cast(float, stampBits);

    // `test ah,0x41` with `jnp` to the exit: the two arms are "greater or
    // unordered" against "less or equal", and this is the second of them.
    if (stamp <= At<float>(self, kAcceptedAt)) {
        return;
    }

    // Written as a word and read below as a float, so it goes through the
    // byte copy: two access types over one place is what `make types` calls a
    // hazard, and at -O3 the read is free to miss the write without it.
    if ((flags & 8u) != 0u) {
        ::nfs::StoreWord(self, kMarkedStampAt, stampBits);
    }

    ::nfs::thread::SystemMutex::Lock(At<void*>(self, kLockAt));

    if (At<float>(At<void*>(self, kCurrentAt), kRecordGateAt) > Constant(NFS_LOCATION_ADDRESS(kZero))) {
        const int write = At<int>(self, kWriteIndexAt);
        const int next =
            (write + 1 >= static_cast<int>(kRingSlots)) ? 0 : (write + 1);
        if (next == At<int>(self, kReadIndexAt)) {
            ::nfs::thread::SystemMutex::Unlock(At<void*>(self, kLockAt));
            return;
        }
        // The record taken is the one the write index still names; the index
        // only moves on afterwards.
        At<void*>(self, kCurrentAt) =
            Inside(self, static_cast<unsigned>(write) * kRecordBytes);
        At<int>(self, kWriteIndexAt) = next;
    }

    const float now = ::nfs::sim::SimulationClock::ElapsedSeconds();

    ::nfs::CopyWords(At<void*>(self, kCurrentAt), Inside(self, kStagingAt),
                     kRecordWords);

    // `test ah,0x5` with `jp`: the jump is `!(delta < K)`, so a not-a-number
    // goes with "greater" and lands on the builder.
    if (static_cast<long double>(now) - At<float>(self, kMarkedStampAt) <
        Constant(NFS_LOCATION_ADDRESS(kInterval))) {
        ::nfs::world::CarStateRecord::AdvanceTo(static_cast<::nfs::world::CarStateRecord*>(At<void*>(self, kCurrentAt)), stamp);
    } else {
        ::nfs::world::CarStateRecord::Initialize(static_cast<::nfs::world::CarStateRecord*>(At<void*>(self, kCurrentAt)));
    }

    const unsigned char absorbed = ::nfs::world::CarStateRecord::Decode(
        static_cast<::nfs::world::CarStateRecord*>(At<void*>(self, kCurrentAt)),
        __builtin_bit_cast(unsigned, stamp), stream, flags);

    unsigned bit = 0u;
    ::nfs::net::BitStreamRecord::Read(stream, &bit, 1);
    At<unsigned char>(self, kBitAt) = bit != 0u ? 1u : 0u;

    // `test ah,0x41` with `jne` past the block: the block is reached on
    // "greater" alone, which is what `>` says in C++.
    if (absorbed != At<unsigned char>(self, kKeptByteAt) ||
        static_cast<long double>(now) -
                At<float>(At<void*>(self, kCurrentAt), kRecordWhenAt) >
            Constant(NFS_LOCATION_ADDRESS(kInterval))) {
        ::nfs::world::CarStateRecord::BlendInto(
            static_cast<::nfs::world::CarStateRecord*>(At<void*>(self, kCurrentAt)),
            static_cast<::nfs::world::CarStateRecord*>(Inside(self, kStagingAt)),
            __builtin_bit_cast(float, kBlendStep));
        At<unsigned char>(self, kKeptByteAt) = absorbed;
    }

    ::nfs::CopyWords(Inside(self, kStagingAt), At<void*>(self, kCurrentAt),
                     kRecordWords);

    At<unsigned>(self, kLatencyAt) =
        ::nfs::Named<TicksFn>(&::nfs::time::TicksSinceEpoch)(nullptr) - NFS_OBJ(onlineManagerStorage, .field_1C[1]);

    if (::nfs::Named<DepthFn>(&::nfs::world::CountSteps_732e40)(stream) > 1) {
        if (At<void*>(self, kChildrenAt) == nullptr) {
            void* node = ::nfs::memory::FastMemAlloc(
                reinterpret_cast<::nfs::memory::FastMem*>(NFS_LOCATION_ADDRESS(kFastMem)), 0xcu, nullptr);
            if (node != nullptr) {
                static_cast<containers::OrderedTreeStorage*>(node)->ConstructEmpty(
                    {&containers::AllocateSentinel_74cd10, 0x15});
            }
            At<void*>(self, kChildrenAt) = node;
        }

        unsigned key[2];
        ::nfs::CodeAt<DecodeFieldFn>(0x00732f90u)(
            stream, &key[0], reinterpret_cast<const void*>(NFS_LOCATION_ADDRESS(kFirstQuantizer)));
        const unsigned first = key[0];

        unsigned which = 0u;
        ::nfs::CodeAt<DecodeFieldFn>(0x00732f90u)(
            stream, &which, reinterpret_cast<const void*>(NFS_LOCATION_ADDRESS(kSecondQuantizer)));
        void* const description = ::nfs::OpaqueAt<void*>(NFS_LOCATION_ADDRESS(kDescriptions))[which];

        // The key is two words: what the first field decoded to, and nought.
        key[0] = first;
        key[1] = 0u;

        InsertResult result;
        ::nfs::CodeAt<InsertFn>(0x0075db90u)(At<void*>(self, kChildrenAt),
                                             &result, key);
        void* const node = result.node;

        if (result.added != 0u) {
            void* made = ::nfs::memory::runtime::Allocate(0xfa4u);
            made = made != nullptr
                       ? ::nfs::Named<MakeFn>(&::nfs::world::Construct_74d510)(made,
                                                                description)
                       : nullptr;
            At<void*>(node, 0x10u) = made;
        }

        StepRecord_75f200(At<void*>(node, 0x10u), stream, flags);
    }

    ::nfs::thread::SystemMutex::Unlock(At<void*>(self, kLockAt));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0075f200, nfs::net::StepRecord_75f200);
NFS_DIAGNOSTIC_CODE(0x0075f200, nfs::net::StepRecord_75f200);
