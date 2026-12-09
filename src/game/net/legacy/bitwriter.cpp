#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/world/triggers/world_publication.h"
#include "game/attrib/collections/shared_surface_storage.h"
#include "game/net/transport/callback_registry.h"
#include "game/world/roads/trackstreamer.h"
#include "platform/imports.h"
#include "game/containers/ordered_tree_sentinels.h"
#include "game/world/streaming/track_streaming_completion.h"
#include "game/world/streaming/track_streamer_user_memory.h"
#include "game/memory/runtime_memory.h"
#include "game/thread/system_mutex.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "game/net/transport/socket_subsystem.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/stl/trees/tree.h"
#include "game/string/string.h"
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/path_finder.h"
#include "game/world/legacy/wworldpos.h"
#include "game/net/legacy/class_008b5d9c.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void bCloseMemoryPool(int index);
}  // namespace nfs::memory
namespace nfs::net {
unsigned NFS_THISCALL BuildArtiRecords_789be0(void* self);
}  // namespace nfs::net
namespace nfs::world {
void NFS_THISCALL PublishUprightNormal_402690(void* self, float* result);
}  // namespace nfs::world



// The 0x00788700..0x0078B100 block: the collision probe, the bit writer that
// serialises a packet, and the pool bookkeeping that stands under both.
//
// What holds this file together is not one subsystem but one shape of code.
// Everything here is a leaf of the block: it reads a field, drains a list,
// hands a block back to the pool it came from, or feeds a value into the bit
// writer at 0x0078A310 -- which is already ours, and is therefore called by
// name rather than through OriginalAt, since our own jump stands at its first
// byte and a call by address would come straight back here.
//
// Four habits of the block decide how the C++ below is written.
//
// The x87 is used the way MSVC used it. Where the original loads a float and
// keeps the result in a register across several operations, the value is held
// as `long double` -- that is the name of the x87 register on this target --
// and it is rounded only where the original stores. Writing those chains in
// `float` would insert roundings the original does not have, and the
// truncation at 0x0078A700 sits right where an extra rounding would move
// the answer by one bin.
//
// The signed/unsigned split is not decoration. The bit-count loops compare
// with `jb`, so the span they measure is unsigned; the clamps at 0x0078A290
// and 0x0078A2D0 compare with `jge`/`jle`, so their bounds are signed. The
// return trip at 0x0078A7A0 converts its unsigned code through signed `fild`
// and a conditional 2^32 fixup.
//
// The list drains are written as the original wrote them -- a `while` over the
// sentinel at +0x4C, re-reading the head every turn, because the callee at
// 0x007886F0 unlinks the node it visits and the loop's own condition is the
// only thing that stops it.
//
// The blocks go back where they came from. Every free here is gFastMem's, with
// the size the instruction stream carries: FastMem::Free reads no header, it
// computes the free list from the size it is handed, so 0xC and 0x10 are part
// of the transcription and not an implementation detail.
//
// Six addresses of the batch are replaced elsewhere. Five of them --
// 0x00789000, 0x007890C0, 0x00789220, 0x00789290 and 0x00789420 -- open an
// exception frame through fs:0 in their prologue; they live in
// world/worldconninitservices.cpp, world/buildgrid2.cpp and
// world/findclosestface.cpp. The sixth, 0x00789870, is replaced in
// world/wcollisionmgr.cpp; src/game/race/legacy/session.cpp reaches it by address
// with CodeAt.



namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The far side of the boundary, by address.

// 0x00779170 and 0x00786750. The two halves of the probe: the first against a
// piece of geometry handed in, the second against the world. Same arity, same
// answer -- a byte saying whether anything was hit.
using ProbeFn = bool NFS_THISCALL(void*, void*, void*, void*);

// 0x00402690. Read the surface normal of the last hit out of the probe object
// into three floats of the caller's.
using NormalFn = void NFS_THISCALL(void*, float*);

// 0x00789BE0. Publish the region just staked out at +0x18/+0x1C.
using PublishFn = unsigned NFS_THISCALL(void*);

// 0x00730BF0 and 0x00723A00. Reserve room in the arena at 0x009AA9D0, then
// carve the block out of it.

// 0x00465240 and 0x00465280. Register a heap pool by index, and drop it again.
using PoolOpenFn = void(int, void*, unsigned, const char*);
using PoolCloseFn = void(int);

// Platform lock operations use the game lock provider.
using InterlockedFn = long NFS_STDCALL(long*);

inline long CallInterlocked(unsigned slot, void* counter) {
    return (*Global<InterlockedFn*>(slot))(static_cast<long*>(counter));
}

// The tree hung off +0x08 of the three holders below is the STL-tagged one
// with an eighteen-byte node; _Tidy is the template in game/stl/trees/tree.h, and
// 0x00784BA0 -- the address the original calls -- is that instantiation.
using HeldTree = stl::TreeOf<stl::Node18Stl>;

inline void TidyAndFree(void* tree) {
    stl::Tidy<stl::Node18Stl>(static_cast<HeldTree*>(tree));
    memory::PoolFree(tree, 0xc, nullptr);
}

// The deadline the drain loops pass, 1000.0 in the instruction stream.
inline const float kDrainDeadline = 1000.0f;

}  // namespace

// ---------------------------------------------------------------------------
// The queue of pending entries.

// 0x00788770. Drain the whole list at +0x4C. The sentinel is the address of
// the link itself, so the loop runs until the head points back at it; the
// callee unlinks what it retires, which is what makes the condition move.
void NFS_THISCALL DrainAll_788770(void* self) {
    void* const sentinel = static_cast<unsigned char*>(self) + 0x4c;
    while (At<void*>(self, 0x4c) != sentinel) {
        static_cast<world::PathFinder*>(self)->Service(kDrainDeadline);
    }
}

// 0x007887A0, entry 13 of vtable 0x008B5C50. Answer whether the key handed in
// is the one this object holds at +0x40, and drain a second's worth of the
// list when it is.
//
// The drain runs on this minus eight, not on this: the entry is an adjustor
// for a base that sits eight bytes back, and the list it drains is that base's.
// The second argument is never read; it is in the signature only because the
// original takes it off the stack.
bool NFS_THISCALL MatchAndDrain_7887a0(void* self, void* key, void*) {
    if (key != At<void*>(self, 0x40)) {
        return false;
    }
    void* const base = static_cast<unsigned char*>(self) - 8;
    static_cast<world::PathFinder*>(base)->Service(1.0f);
    return true;
}

// ---------------------------------------------------------------------------
// The holder that owns one tree.

// 0x007890A0. Tear the tree down and hand its header back. The slot at +0x08
// is deliberately not cleared: the original leaves it pointing at freed
// memory, and every caller drops the holder straight after.
void NFS_THISCALL DestroyHeld_7890a0(void* self) {
    void* const tree = At<void*>(self, 0x8);
    if (tree != nullptr) {
        TidyAndFree(tree);
    }
}

// 0x007891B0. Build the holder: the vtable at 0x008B5D9C, then a fresh
// sentinel node whose three links all point at itself, and a size of zero.
//
// The node comes from the allocator at 0x00772030, which is ours; the byte at
// +0x15 marks it as the head rather than a real entry.
void* NFS_THISCALL Construct_7891b0(void* self) {
    auto* const obj = static_cast<::nfs::net::Class_008B5D9C*>(self);
    obj->field_0 = NFS_AT(worldConnectionAndNetTreeDispatch);

    void* const head = ::nfs::containers::AllocateSentinel_772030();
    obj->field_8 = head;
    At<unsigned char>(head, 0x15) = 1;
    At<void*>(head, 0x4) = head;
    At<void*>(head, 0x0) = head;
    At<void*>(head, 0x8) = head;
    obj->field_c = 0;
    return self;
}

// 0x007893E0. The deleting destructor: the tree first, then the holder itself
// when bit 0 of the flags says the caller wants the block gone. Sixteen bytes
// back to the pool, which is the size the instruction stream carries.
void* NFS_THISCALL Destroy_7893e0(void* self, int flags) {
    void* const tree = At<void*>(self, 0x8);
    if (tree != nullptr) {
        TidyAndFree(tree);
    }
    if ((flags & 1) != 0) {
        memory::PoolFree(self, 0x10, nullptr);
    }
    return self;
}

// 0x0078A010. Drop the holder the global at 0x009B3904 names, tree and all.
// The global is cleared on both paths, the null one included.
void Shutdown_78a010() {
    void* const holder = NFS_OBJ(publishedWorldTriggerManager);
    if (holder != nullptr) {
        void* const tree = At<void*>(holder, 0x8);
        if (tree != nullptr) {
            TidyAndFree(tree);
        }
        memory::PoolFree(holder, 0x10, nullptr);
    }
    NFS_OBJ(publishedWorldTriggerManager) = nullptr;
}

// ---------------------------------------------------------------------------
// The probe.

// 0x007897C0. Drop a ray onto the world under one point and answer the height
// of what it lands on, and, when asked, the surface normal there.
//
// The probe object is sixty bytes of the frame -- exactly what the original
// reserves above the three floats it fills, and no more, because the callee at
// 0x00786750 writes no further than the original's own return address. The
// constructor at 0x00449320 is ours and takes the tolerance as its second
// argument: 0x3CCCCCCD in the instruction stream, which is 0.025 read as a
// float, and it is stored rather than dereferenced.
//
// The division is guarded by comparing the normal's y against zero, and the
// guard is what the fucompp/test ah,0x44 pair spells: equal falls through to
// the plain height, anything else -- unordered included -- takes the slope
// correction. Both stay on the x87 stack until the single store.
bool NFS_STDCALL WCollisionMgr_GetWorldHeightAtPoint([[maybe_unused]] const float* point, [[maybe_unused]] float* height, [[maybe_unused]] float* normal) {
    // Preserve the original frame, true incoming scratch words, x87 order,
    // status masks and direct wide CRT/callee boundaries.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0x48\n\t"
        "push esi\n\t"
        "push 0x3ccccccd\n\t"
        "lea ecx,[esp+0x14]\n\t"
        "call " NFS_ASM_CODE(4494112) "\n\t"  // 0x00449320
        "mov esi,DWORD PTR [esp+0x50]\n\t"
        "push 0x1\n\t"
        "push esi\n\t"
        "push 0x0\n\t"
        "lea ecx,[esp+0x1c]\n\t"
        "call " NFS_ASM_CODE(7890768) "\n\t"  // 0x00786750
        "mov al,BYTE PTR [esp+0x40]\n\t"
        "test al,0x1\n\t"
        "je L_0078985d_%=\n\t"
        "lea eax,[esp+0x4]\n\t"
        "push eax\n\t"
        "lea ecx,[esp+0x14]\n\t"
        "call " NFS_ASM_CODE(4204176) "\n\t"  // 0x00402690
        "fld DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "fld DWORD PTR [esp+0x8]\n\t"
        "fucompp\n\t"
        "fnstsw ax\n\t"
        "test ah,0x44\n\t"
        "jp L_00789813_%=\n\t"
        "fld DWORD PTR [esp+0x14]\n\t"
        "jmp L_00789832_%=\n\t"
        "L_00789813_%=:\n\t"
        "fld DWORD PTR [esi+0x8]\n\t"
        "fsub DWORD PTR [esp+0x18]\n\t"
        "fmul DWORD PTR [esp+0xc]\n\t"
        "fld DWORD PTR [esi]\n\t"
        "fsub DWORD PTR [esp+0x10]\n\t"
        "fmul DWORD PTR [esp+0x4]\n\t"
        "faddp st(1),st\n\t"
        "fdiv DWORD PTR [esp+0x8]\n\t"
        "fsubr DWORD PTR [esp+0x14]\n\t"
        "L_00789832_%=:\n\t"
        "mov eax,DWORD PTR [esp+0x58]\n\t"
        "test eax,eax\n\t"
        "mov ecx,DWORD PTR [esp+0x54]\n\t"
        "fstp DWORD PTR [ecx]\n\t"
        "je L_00789854_%=\n\t"
        "mov edx,DWORD PTR [esp+0x4]\n\t"
        "mov ecx,DWORD PTR [esp+0x8]\n\t"
        "mov DWORD PTR [eax],edx\n\t"
        "mov edx,DWORD PTR [esp+0xc]\n\t"
        "mov DWORD PTR [eax+0x4],ecx\n\t"
        "mov DWORD PTR [eax+0x8],edx\n\t"
        "L_00789854_%=:\n\t"
        "mov al,0x1\n\t"
        "pop esi\n\t"
        "add esp,0x48\n\t"
        "ret 0xc\n\t"
        "L_0078985d_%=:\n\t"
        "xor al,al\n\t"
        "pop esi\n\t"
        "add esp,0x48\n\t"
        "ret 0xc\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00789C90. Pick which half of the probe to run and go straight into it: the
// geometry one when a piece was named, the world one otherwise. The original
// rewrites its own first argument in place and jumps, so the arity and the
// answer are the callee's.
bool NFS_THISCALL ProbeEither_789c90(void* self, void* piece, void* second,
                                     void* third) {
    if (piece != nullptr) {
        return ::nfs::CodeAt<ProbeFn>(0x00779170u)(
            self, static_cast<unsigned char*>(piece) + 0x5c, second, third);
    }
    return ::nfs::CodeAt<ProbeFn>(0x00786750u)(self, nullptr, second, third);
}

// 0x00789CC0. The same choice, followed by the bookkeeping the caller needs:
// the flag at bit 0 of +0x30, the normal, and the distance along it.
//
// Three things about this one are worth spelling out.
//
// The flag is read twice. What is called `held` below is the flag as it stood
// before the probe ran; the second read is of the flag as the probe left it,
// and only the pair of them decides whether the flag is set for good.
//
// The failure path writes -1 into the fourth word of the normal and answers
// false. That word is the distance, and every other path ends by overwriting
// it -- the zero stored just before the dot product included.
//
// The dot product is summed in the original's order, z then y then x, because
// the x87 adds in the order the instruction stream names.
bool NFS_THISCALL WWorldPos_Update(void* self, void* point, void* normal,
                                         void* third, void* piece, int commit) {
    auto* const pos = static_cast<::nfs::world::WWorldPos*>(self);
    const bool held = (At<unsigned char>(self, 0x30) & 1) != 0;

    bool hit;
    if (piece != nullptr) {
        hit = ::nfs::CodeAt<ProbeFn>(0x00779170u)(
            self, static_cast<unsigned char*>(piece) + 0x5c, point, third);
    } else {
        hit = ::nfs::CodeAt<ProbeFn>(0x00786750u)(self, nullptr, point, third);
    }

    if ((At<unsigned char>(self, 0x30) & 1) == 0) {
        pos->field_38 = Global<unsigned>(::nfs::attrib::SharedSurfaceCollectionAddress());
        if ((commit & 0xff) == 0 || !held) {
            At<float>(normal, 0xc) = -1.0f;
            return false;
        }
        At<unsigned>(self, 0x30) |= 1u;
    }

    if (hit) {
        if ((At<unsigned char>(self, 0x30) & 1) != 0) {
            ::nfs::Named<NormalFn>(&::nfs::world::PublishUprightNormal_402690)(self, static_cast<float*>(normal));
        } else {
            ::nfs::StoreWord(normal, 0x8, 0);
            ::nfs::StoreWord(normal, 0x0, 0);
            At<float>(normal, 0x4) = 1.0f;
        }
        ::nfs::StoreWord<unsigned>(normal, 0xc, 0);
    }

    const long double along =
        (static_cast<long double>(pos->field_8) -
         At<float>(point, 0x8)) *
            At<float>(normal, 0x8) +
        (static_cast<long double>(pos->field_4) -
         At<float>(point, 0x4)) *
            At<float>(normal, 0x4);
    At<float>(normal, 0xc) = static_cast<float>(
        along + (static_cast<long double>(pos->field_0) -
                 At<float>(point, 0x0)) *
                    At<float>(normal, 0x0));
    return true;
}

// ---------------------------------------------------------------------------
// The region the reader stakes out over a loaded chunk.

namespace {

// The body of 0x0078A0E0 and 0x0078A120, which are the same code over
// different objects: the first works on the one handed in ecx, the second on
// the one the global at 0x009B3918 names.
//
// The chunk is accepted only when its first word is the tag 0x0003B800. What
// follows is the alignment the original spells out: the payload starts at the
// header plus 0x17 rounded down to a multiple of sixteen, and the end is the
// header plus eight plus the chunk's length less that same rounded base.
inline int StakeOut(void* self, void* chunk) {
    if (At<unsigned>(chunk, 0x0) != 0x0003b800u) {
        return 0;
    }
    const unsigned base = (reinterpret_cast<unsigned>(chunk) + 0x17u) &
                          0xfffffff0u;
    At<unsigned>(self, 0x18) = base;
    At<unsigned>(self, 0x1c) = At<unsigned>(chunk, 0x4) - base +
                               reinterpret_cast<unsigned>(chunk) + 8u;
    ::nfs::Named<PublishFn>(&::nfs::net::BuildArtiRecords_789be0)(self);
    return 1;
}

}  // namespace

// 0x0078A0E0.
int NFS_THISCALL StakeOut_78a0e0(void* self, void* chunk) {
    return StakeOut(self, chunk);
}

// 0x0078A120. Loads its object out of the global before the tag is tested,
// which is why the read is unconditional here too.
int StakeOut_78a120(void* chunk) {
    void* const self = NFS_OBJ(publishedWorldState);
    return StakeOut(self, chunk);
}

// ---------------------------------------------------------------------------
// The bit writer and the field descriptors in front of it.

// 0x0078A1C0. Lower-case one letter of ASCII and nothing else. The bounds are
// compared signed, so a byte with the high bit set is left alone.
char ToLower_78a1c0(char letter) {
    if (letter >= 0x41 && letter <= 0x5a) {
        return static_cast<char>(letter | 0x20);
    }
    return letter;
}

// 0x0078A2D0. The clamp on its own, without the subtraction. The two loads
// come in the other order than 0x0078A290's, and nothing else differs.
int NFS_THISCALL Clamp_78a2d0(void* self, int value) {
    int clamped = value;
    const int low = At<int>(self, 0x130);
    if (clamped < low) {
        clamped = low;
    }
    const int high = At<int>(self, 0x134);
    if (clamped > high) {
        clamped = high;
    }
    return clamped;
}

// 0x0078A2F0. Bits written since the last mark: the cursor at +0x400 less the
// mark at +0x404.
int NFS_THISCALL BitsSinceMark_78a2f0(void* self) {
    const auto* const record = static_cast<const BitStreamRecord*>(self);
    const unsigned difference = static_cast<unsigned>(record->field_400) -
                                static_cast<unsigned>(record->field_404);
    int result;
    __builtin_memcpy(&result, &difference, 4);
    return result;
}

// 0x0078A450. Take over a buffer somebody else filled: copy it in, set the
// cursor to its length in bits, and clear the writing flag -- this one is
// being read, not written. The copy is rep movsd plus rep movsb in the
// original, counted in bytes.
void* NFS_THISCALL Adopt_78a450(void* self, const void* source,
                                unsigned length) {
    ::nfs::CopyBlock(self, source, length);
    auto* const record = static_cast<BitStreamRecord*>(self);
    const unsigned bitLength = length * 8u;
    __builtin_memcpy(&record->field_400, &bitLength, 4);
    record->field_408 = 0;
    return self;
}

// 0x0078A490. Start over: an empty first byte, both counters at zero, and the
// writing flag back on.
void NFS_THISCALL Reset_78a490(void* self) {
    auto* const record = static_cast<BitStreamRecord*>(self);
    record->payload[0] = 0;
    record->field_400 = 0;
    record->field_404 = 0;
    record->field_408 = 1;
}

// 0x0078A700. Which code a value falls into: clamp it to the described range,
// divide the distance from the low bound by the unit, and truncate the half
// added onto it.
//
// The two clamps are not the same comparison. The low one replaces the value
// only when it is strictly below the bound -- the jp on test ah,0x5 leaves
// equal and unordered alone -- and the high one only when it is strictly
// above. A NaN therefore comes through both untouched, which is what the C++
// below does as well.
int NFS_THISCALL CodeOf_78a700(void* self, float value) {
    const float low = At<float>(self, 0x130);
    float clamped = value;
    if (clamped < low) {
        clamped = low;
    }
    const float high = At<float>(self, 0x134);
    if (clamped > high) {
        clamped = high;
    }
    const long double offset =
        static_cast<long double>(clamped) - static_cast<long double>(low);
    return static_cast<int>(offset / At<float>(self, 0x13c) + 0.5L);
}

// 0x0078A7A0. The value that code stands for: the same clamp and the same
// code, then back out through the unit and clamped a second time.
//
// The code is read as unsigned on the way back -- the test/jge pair before the
// fild adds 2^32 when the sign bit is set -- and the whole of the return trip
// stays on the x87 stack.
//
// Nothing rounds it there either, and the type has to say so. The single `ret`
// at 0x0078A835 is reached with one of three things in st(0): the sum
// `fadd DWORD PTR [esi+0x130]` left at 0x0078A804, or one of the two bounds
// reloaded whole by 0x0078A819 and 0x0078A82E. Only the two bounds are four
// bytes wide; the computed value is not, and declaring the answer `float`
// rounds it on the way out.
long double NFS_THISCALL QuantiseTo_78a7a0(void* self, float value) {
    const float low = At<float>(self, 0x130);
    float clamped = value;
    if (clamped < low) {
        clamped = low;
    }
    const float high = At<float>(self, 0x134);
    if (clamped > high) {
        clamped = high;
    }

    const float unit = At<float>(self, 0x13c);
    const long double offset =
        static_cast<long double>(clamped) - static_cast<long double>(low);
    const int code = static_cast<int>(offset / unit + 0.5L);

    long double back = static_cast<long double>(static_cast<unsigned>(code)) *
                           static_cast<long double>(unit) +
                       static_cast<long double>(low);
    if (back < low) {
        back = low;
    }
    if (back > high) {
        back = high;
    }
    return back;
}

// 0x0078A8C0. Clear the twelve words of the header. The original writes them
// back to front, one instruction each, and nothing reads them in between.
void NFS_THISCALL ClearHeader_78a8c0(void* self) {
    At<unsigned>(self, 0x2c) = 0;
    At<unsigned>(self, 0x28) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x0) = 0;
}

// 0x0078AE10. Clear the table: 0x91 words from +0x08, and the word behind
// them. The first is a rep stosd in the original and the second a store of its
// own, which is why the two are spelled apart here.
void NFS_THISCALL ClearTable_78ae10(void* self) {
    ::nfs::ZeroWordsBlock(static_cast<unsigned char*>(self) + 8, 0x91u);
    At<unsigned>(self, 0x24c) = 0;
}

// ---------------------------------------------------------------------------
// The pool this block runs out of.

// 0x0078AE80. Reserve 0x34800 bytes in the arena at 0x009AA9D0, carve them
// out, keep the block in the global at 0x009B4168, and register it as heap
// pool 8. The global is set before the registration, not after.
void OpenPool_78ae80() {
    void* const arena = &::nfs::world::TrackStreamer::Current();
    ::nfs::world::MakeTrackStreamingSpace(
        static_cast<::nfs::world::TrackStreamer*>(arena), 0x34800, 1u);

    void* const block = ::nfs::world::AllocateTrackUserMemory(
        arena, 0x34800u, reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B6890)), 0);
    NFS_OBJ(bss_009B4168) = block;
    ::nfs::CodeAt<PoolOpenFn>(0x00465240u)(
        8, block, 0x34800u, reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B6888)));
}

// 0x0078AED0. The reverse: drop pool 8 and give the block back to the heap it
// came from. The global is read a second time for the free, which is what the
// original does.
void ClosePool_78aed0() {
    if (NFS_OBJ(bss_009B4168) != nullptr) {
        ::nfs::Named<PoolCloseFn>(&::nfs::memory::bCloseMemoryPool)(8);
        memory::HeapFree(NFS_OBJ(bss_009B4168));
        NFS_OBJ(bss_009B4168) = nullptr;
    }
}

// 0x0078AF00. Allocate out of pool 0x40, counting the request in the global at
// 0x00905E10. The counter goes up before the allocation, so a failed one is
// counted too.
void* Alloc_78af00(unsigned size) {
    ++Global<int>(NFS_AT(data_00905E10));
    return memory::HeapAlloc(size, 0x40);
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x0078AF80 and 0x0078AFA0. The reference count at +0x1C, taken and released
// under the critical section four bytes into the object.
//
// The two are not mirror images. The retain enters the section and then counts
// up, and its answer is the count; the release counts down and then leaves, so
// whatever InterlockedDecrement gave back is gone by the time the caller sees
// eax -- which is why the second one answers nothing.
//
// Both take an argument off the stack that neither reads. The thunks at
// 0x007EC1BD and 0x007EC1C8 are ours and are called by name.
long NFS_THISCALL Retain_78af80(void* self, void*) {
    ::nfs::thread::SystemMutex::Lock(self);
    return CallInterlocked(NFS_IMPORT_AT(InterlockedIncrement),
                           static_cast<unsigned char*>(self) + 0x1c);
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

void NFS_THISCALL Release_78afa0(void* self, void*) {
    CallInterlocked(NFS_IMPORT_AT(InterlockedDecrement), static_cast<unsigned char*>(self) + 0x1c);
    ::nfs::thread::SystemMutex::Unlock(self);
}

// The native caller pushed an unused name; the socket service takes no name.
bool Start_78b020() {
    SocketSubsystem::Start();
    ::nfs::net::CallbackRegistry::Poll();
    return true;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00788770, nfs::net::DrainAll_788770);
NFS_DIAGNOSTIC_CODE(0x00788770, nfs::net::DrainAll_788770);
NFS_BIND_CODE(0x007887a0, nfs::net::MatchAndDrain_7887a0);
NFS_DIAGNOSTIC_CODE(0x007887a0, nfs::net::MatchAndDrain_7887a0);
NFS_BIND_CODE(0x007890a0, nfs::net::DestroyHeld_7890a0);
NFS_DIAGNOSTIC_CODE(0x007890a0, nfs::net::DestroyHeld_7890a0);
NFS_BIND_CODE(0x007891b0, nfs::net::Construct_7891b0);
NFS_DIAGNOSTIC_CODE(0x007891b0, nfs::net::Construct_7891b0);
NFS_BIND_CODE(0x007893e0, nfs::net::Destroy_7893e0);
NFS_DIAGNOSTIC_CODE(0x007893e0, nfs::net::Destroy_7893e0);
NFS_BIND_CODE(0x007897c0, nfs::net::WCollisionMgr_GetWorldHeightAtPoint);
NFS_DIAGNOSTIC_CODE(0x007897c0, nfs::net::WCollisionMgr_GetWorldHeightAtPoint);
NFS_BIND_CODE(0x00789c90, nfs::net::ProbeEither_789c90);
NFS_DIAGNOSTIC_CODE(0x00789c90, nfs::net::ProbeEither_789c90);
NFS_BIND_CODE(0x00789cc0, nfs::net::WWorldPos_Update);
NFS_DIAGNOSTIC_CODE(0x00789cc0, nfs::net::WWorldPos_Update);
NFS_BIND_CODE(0x0078a010, nfs::net::Shutdown_78a010);
NFS_DIAGNOSTIC_CODE(0x0078a010, nfs::net::Shutdown_78a010);
NFS_BIND_CODE(0x0078a0e0, nfs::net::StakeOut_78a0e0);
NFS_DIAGNOSTIC_CODE(0x0078a0e0, nfs::net::StakeOut_78a0e0);
NFS_BIND_CODE(0x0078a120, nfs::net::StakeOut_78a120);
NFS_DIAGNOSTIC_CODE(0x0078a120, nfs::net::StakeOut_78a120);
NFS_BIND_CODE(0x0078a1c0, nfs::net::ToLower_78a1c0);
NFS_DIAGNOSTIC_CODE(0x0078a1c0, nfs::net::ToLower_78a1c0);
NFS_BIND_CODE(0x0078a2d0, nfs::net::Clamp_78a2d0);
NFS_DIAGNOSTIC_CODE(0x0078a2d0, nfs::net::Clamp_78a2d0);
NFS_BIND_CODE(0x0078a2f0, nfs::net::BitsSinceMark_78a2f0);
NFS_DIAGNOSTIC_CODE(0x0078a2f0, nfs::net::BitsSinceMark_78a2f0);
NFS_BIND_CODE(0x0078a450, nfs::net::Adopt_78a450);
NFS_DIAGNOSTIC_CODE(0x0078a450, nfs::net::Adopt_78a450);
NFS_BIND_CODE(0x0078a490, nfs::net::Reset_78a490);
NFS_DIAGNOSTIC_CODE(0x0078a490, nfs::net::Reset_78a490);
NFS_BIND_CODE(0x0078a700, nfs::net::CodeOf_78a700);
NFS_DIAGNOSTIC_CODE(0x0078a700, nfs::net::CodeOf_78a700);
NFS_BIND_CODE(0x0078a7a0, nfs::net::QuantiseTo_78a7a0);
NFS_DIAGNOSTIC_CODE(0x0078a7a0, nfs::net::QuantiseTo_78a7a0);
NFS_BIND_CODE(0x0078a8c0, nfs::net::ClearHeader_78a8c0);
NFS_DIAGNOSTIC_CODE(0x0078a8c0, nfs::net::ClearHeader_78a8c0);
NFS_BIND_CODE(0x0078ae10, nfs::net::ClearTable_78ae10);
NFS_DIAGNOSTIC_CODE(0x0078ae10, nfs::net::ClearTable_78ae10);
NFS_BIND_CODE(0x0078ae80, nfs::net::OpenPool_78ae80);
NFS_DIAGNOSTIC_CODE(0x0078ae80, nfs::net::OpenPool_78ae80);
NFS_BIND_CODE(0x0078aed0, nfs::net::ClosePool_78aed0);
NFS_DIAGNOSTIC_CODE(0x0078aed0, nfs::net::ClosePool_78aed0);
NFS_BIND_CODE(0x0078af00, nfs::net::Alloc_78af00);
NFS_DIAGNOSTIC_CODE(0x0078af00, nfs::net::Alloc_78af00);
NFS_BIND_CODE(0x0078af80, nfs::net::Retain_78af80);
NFS_DIAGNOSTIC_CODE(0x0078af80, nfs::net::Retain_78af80);
NFS_BIND_CODE(0x0078afa0, nfs::net::Release_78afa0);
NFS_DIAGNOSTIC_CODE(0x0078afa0, nfs::net::Release_78afa0);
NFS_BIND_CODE(0x0078b020, nfs::net::Start_78b020);
NFS_DIAGNOSTIC_CODE(0x0078b020, nfs::net::Start_78b020);
