#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/sim/cinematic_storage.h"
#include "game/anim/resources/animation_library_allocators.h"
#include "game/sim/object_index_storage.h"
#include "game/array/element_lifetime.h"
#include "game/memory/runtime_memory.h"
#include "game/anim/skeleton/skeleton_pose.h"
#include "game/string/formatting/formatter.h"
#include "game/camera/controllers/camera_word_buffer.h"
#include "game/camera/controllers/ice_manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/dead/objects.h"
#include "game/math/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);;
using CopyMatrix4x4_444fe0Fn = void(void* destination, const void* source);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str
namespace nfs::sweep21 {
void* NFS_THISCALL FindMatchingEntry(void* self, void* owner, const char* name);
}  // namespace nfs::sweep21


namespace nfs::dead {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x004670B0, 166 bytes. Unless the word 0x00926120 is set, builds a 0x60
// byte message on the stack: 0x00911190 and 0 in the first two words, the
// object's matrix copied by 0x00444FE0 (cdecl, out and in) with its
// translation row +0x30..+0x38 scaled by 100.0f (ds:0x890FC8, each product
// stored back with fstp) and +0x3C set to 1.0f, moved into the message by
// `rep movs` of 16 words, then the name copied by bStrCpy (0x00460C70) to
// the message +0x48. The retail destination 0x004624A0 is empty.
// Thiscall, `ret 0x4`.
using Send4670b0MatrixFn = void(void* out, void* matrix);
using Send4670b0CopyFn = void(char* destination, const char* source);

void NFS_THISCALL SendMatrix_4670b0(void* self, const char* name) {
    if (Global<int>(NFS_AT(bss_00926120)) != 0) {
        return;
    }
    unsigned char matrix[0x40];
    unsigned char message[0x60];
    At<unsigned>(message, 0x0) = NFS_AT(bss_00911190);
    At<unsigned>(message, 0x4) = 0u;
    ::nfs::Named<::nfs::math::CopyMatrix4x4_444fe0Fn>(&::nfs::math::CopyMatrix4x4_444fe0)(matrix, self);
    const float scale = NFS_OBJ(earlySharedFloatHundred, .value);
    At<float>(matrix, 0x30) = At<float>(matrix, 0x30) * scale;
    At<unsigned>(matrix, 0x3c) = 0x3f800000u;
    At<float>(matrix, 0x34) = At<float>(matrix, 0x34) * scale;
    At<float>(matrix, 0x38) = At<float>(matrix, 0x38) * scale;
    ::nfs::CopyWords(message + 0x8, matrix, 0x10u);
    ::nfs::CodeAt<Send4670b0CopyFn>(0x00460c70u)(
        reinterpret_cast<char*>(message + 0x48), name);
}

// 0x0046C6E0, 182 bytes. Runs 0x0046C3E0 (cdecl: record, value, 0, 0) on
// the eight records +0x4, +0x30, +0x5C, +0x88, +0xB4, +0xE0, +0x10C and
// +0x138 of `self`; then, when 0x0046A520 (thiscall, bare `ret`) reports
// all eight idle and the callback +0x168 is set, calls it (cdecl) with the
// words +0x170 and +0x174. Cdecl, bare `ret`.
// The float words are forwarded as raw bits, as the original pushes them.
using Update46c6e0RecordFn = void(void* record, unsigned value,
                                  unsigned first, unsigned second);
using Update46c6e0IdleFn = int NFS_THISCALL(void* self);
using Update46c6e0CallbackFn = void(unsigned first, unsigned second);

// 0x0046E200, 142 bytes. Constructor: zeroes the words +0x0..+0x5C (0x44
// gets 3), stores bStringHash("") (0x00460BF0 on the empty string at
// 0x00890978) at +0x60, clears the bytes +0x64, +0x72, +0x78 and the word
// +0x24, sets +0x74 to -1, and clears the recent track history.
// Thiscall, bare `ret`, answers `this`.
using Construct46e200HashFn = unsigned(const char* text);

// 0x00478220, 103 bytes. Name for `hash`: "<NONE>" (0x00894930) for 0;
// otherwise walks the list +0x10 (count in its first word, nodes from
// bList::GetNode 0x0045D380, thiscall, `ret 0x4`, on the list +0x4) and
// answers the text at node +0xF whose bStringHash (0x00460BF0) equals
// `hash`, skipping null nodes and the list head itself; "<BAD>"
// (0x00894FB8) when none does. Thiscall, `ret 0x4`.
using Name478220NodeFn = void* NFS_THISCALL(void* list, int index);
using Name478220HashFn = unsigned(const char* text);

// 0x0047FB90, 196 bytes. Names up to eight cars: with the vector
// 0x0092CF5C (count 0x0092CF64) it walks the first min(count, 8) entries
// starting at the first element (0 when the count is 0), and for index i
// formats "car%d" (0x00893724) with i+1 into a 24-byte buffer (bSPrintf
// 0x004647C0), hashes it (stringhash32 0x005CC240) and hands hash and
// entry to the slot +0x4 (thiscall, two words) of [0x009885C8]. The next
// entry is the one after the current in the vector (the current converted
// by a null-checked -8 adjustment, `lea eax,[edi+0x8]` at 0x0047FC06), or
// 0 when it is missing or last. Cdecl, bare `ret`.
using Name47fb90FormatFn = int(char* out, const char* format, int value);
using Name47fb90HashFn = unsigned(const char* text);
using Name47fb90AssignFn = void NFS_THISCALL(void* registry, unsigned hash,
                                             unsigned entry);

// 0x00483BE0, 173 bytes. Frees the four arrays +0x0..+0xC, each a
// `new[]` block of 0x14-byte elements with the count in the word before
// the data: the elements are destroyed with 0x0047CAE0 through the vector
// destructor iterator 0x007C8F50 (stdcall, four words) and the block from
// the count word on is freed (0x00652B10, cdecl). Then +0x10 is torn down
// (0x0047CB70, thiscall) and freed (0x00652B00). Thiscall, bare `ret`.
using Free483be0IterateFn = void NFS_STDCALL(void* first, unsigned width,
                                             int count, void* destructor);

// 0x004863B0, 117 bytes. Appends a new 0x28-byte child (operator new
// 0x00652AC0, cdecl) built by 0x00486190 (thiscall, `ret 0x14`, answers
// `this`) from `first`, the word +0x0, `second`, the address +0x28 and
// the word +0x18, to the array +0x34 indexed by the count +0x30 (0 goes in
// when the allocation fails), and bumps the count. Thiscall, `ret 0x8`.

// 0x0048E550, 186 bytes. Constructor of an animation bank state: copies
// `name` into a block from the allocator pointer 0x008EE4D0 (cdecl: bytes,
// tag "EAGL4Anim::BankStat..." 0x008955A4) at +0x0, clears +0x4 and +0xC,
// takes the count +0x4 of `bank` into +0x8, allocates count*0x14+4 bytes
// (tag 0), stores the count in the first word and builds the elements
// after it with the vector constructor iterator 0x007C90A0 (stdcall: 0x14,
// count, 0x0048E0A0, 0x0048E0C0), storing the element array (or 0) at
// +0x10, and `bank` at +0x14. Thiscall, `ret 0x8`.
using Construct48e550AllocFn = void*(unsigned bytes, const char* tag);

void NFS_THISCALL Construct_48e550(void* self, void* bank,
                                   const char* name) {
    char* const copy = static_cast<char*>(
        ::nfs::anim::ReadAnimationAllocator<Construct48e550AllocFn>()(
            ::nfs::TextLength(name) + 1u,
            reinterpret_cast<const char*>(NFS_AT(rdata_008955A0, __builtin_offsetof(::nfs::copy::Rdata_008955A0, field_04)))));
    At<char*>(self, 0x0) = copy;
    ::nfs::CopyText(copy, name);
    At<unsigned>(self, 0x4) = 0u;
    const int count = At<int>(bank, 0x4);
    At<int>(self, 0x8) = count;
    At<unsigned>(self, 0xc) = 0u;
    void* const block = ::nfs::anim::ReadAnimationAllocator<Construct48e550AllocFn>()(
        static_cast<unsigned>(count) * 0x14u + 4u, nullptr);
    if (block == nullptr) {
        At<void*>(self, 0x10) = nullptr;
    } else {
        At<int>(block, 0x0) = count;
        void* const elements = &At<char>(block, 0x4);
        ::nfs::array::ConstructElements(elements, 0x14u,
            count, CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x0048e0a0u),
            CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x0048e0c0u));
        At<void*>(self, 0x10) = elements;
    }
    At<void*>(self, 0x14) = bank;
}
using Remove4922f0ReleaseFn = void(void* block, unsigned bytes);

// 0x004A02D0, 221 bytes. World matrix of skeleton node `index`: collects
// the chain index, parent, ... (parent word +0x1C of each 0x70-byte node of
// `self`, until negative) into a 20-word frame array, builds `out` from
// the 0x30-byte record of the chain's root (0x00493FF0, thiscall, `ret
// 0x28`, the record's words +0x0..+0x8 and +0x10..+0x28 by value), then
// for each remaining link from the root side down builds a 64-byte
// temporary the same way and composes out = out x temp through the
// function pointer 0x008EE51C (cdecl: out, left, right). The original
// reads the word below the array for a negative `index` (uninitialised);
// here that word is 0. Thiscall, `ret 0xc`.
using Chain4a02d0BuildFn = void NFS_THISCALL(void* out, unsigned w0,
                                             unsigned w1, unsigned w2,
                                             unsigned w4, unsigned w5,
                                             unsigned w6, unsigned w7,
                                             unsigned w8, unsigned w9,
                                             unsigned w10);
using Chain4a02d0ComposeFn = void(void* out, const void* left,
                                  const void* right);

static inline void BuildFromRecord_4a02d0(void* out, unsigned char* records,
                                          int node) {
    unsigned char* const record = records + static_cast<unsigned>(node) * 0x30u;
    ::nfs::CodeAt<Chain4a02d0BuildFn>(0x00493ff0u)(
        out, At<unsigned>(record, 0x0), At<unsigned>(record, 0x4),
        At<unsigned>(record, 0x8), At<unsigned>(record, 0x10),
        At<unsigned>(record, 0x14), At<unsigned>(record, 0x18),
        At<unsigned>(record, 0x1c), At<unsigned>(record, 0x20),
        At<unsigned>(record, 0x24), At<unsigned>(record, 0x28));
}

// 0x004A08F0, 139 bytes. Prints the animation bank statistics through the
// debug printer 0x00492070 (cdecl, format first): "BankName: %s\n" with
// +0x0, "#AnimNameLookups: %d\n" with +0xC, "#Loads: %d\n" with +0x4,
// "#Anims: %d\n" with +0x8, the table header (0x00895E60), and one line
// (0x00895E3C) per animation: its index and the five words of each
// 0x14-byte record of +0x10. Thiscall, bare `ret`.
using Print4a08f0Fn = void(const char* format, ...);

void NFS_THISCALL PrintStats_4a08f0(void* self) {
    Print4a08f0Fn* const print = ::nfs::CodeAt<Print4a08f0Fn>(0x00492070u);
    print(reinterpret_cast<const char*>(NFS_AT(rdata_00895EE0)), At<unsigned>(self, 0x0));
    print(reinterpret_cast<const char*>(NFS_AT(rdata_00895EC8)), At<unsigned>(self, 0xc));
    print(reinterpret_cast<const char*>(NFS_AT(rdata_00895EBC)), At<unsigned>(self, 0x4));
    print(reinterpret_cast<const char*>(NFS_AT(rdata_00895EB0)), At<unsigned>(self, 0x8));
    print(reinterpret_cast<const char*>(NFS_AT(rdata_00895E60)));
    for (int index = 0; index < At<int>(self, 0x8); ++index) {
        unsigned char* const record = static_cast<unsigned char*>(
            At<void*>(self, 0x10)) + static_cast<unsigned>(index) * 0x14u;
        print(reinterpret_cast<const char*>(NFS_AT(rdata_00895E3C)), index,
              At<unsigned>(record, 0x0), At<unsigned>(record, 0x4),
              At<unsigned>(record, 0x8), At<unsigned>(record, 0xc),
              At<unsigned>(record, 0x10));
    }
}

// 0x004A09B0, 108 bytes. Looks `bank`/`name` up (0x0048E740, thiscall,
// `ret 0x8`); when missing, bumps the count +0x0, takes 0x18 zeroed bytes
// from the allocator pointer 0x008EE4D0 (tag 0), builds them with
// 0x0048E550 (called even on a failed allocation, as in the original) and
// stores the entry in slot [count] (+0x4 on). The entry's +0x4 is
// incremented and +0x14 set to `bank`. Thiscall, `ret 0x8`; eax is the new
// +0x4 value.
using Acquire4a09b0FindFn = void* NFS_THISCALL(void* self, void* bank,
                                               const char* name);
using Acquire4a09b0BuildFn = void NFS_THISCALL(void* entry, void* bank,
                                               const char* name);

// 0x004A84F0, 183 bytes. For each of the [+0x8] bones builds a 4x4 matrix
// in the output (64 bytes each): identity rotation, the bone's 12-byte offset
// from the first argument as translation, 1.0f last; a bone whose parent
// index (+0x1C, 0x70 bytes per bone) is not negative is then composed with
// its parent's matrix through the word 0x008EE51C (cdecl; out, parent, out).
// Ends with 0x0049FE50 (thiscall, `ret 0xc`) on (matrices, matrices, 0).
// Thiscall, `ret 0x8`.
using Build4a84f0ComposeFn = void(void* out, const void* first,
                                  const void* second);

}  // namespace nfs::dead

NFS_BIND_CODE(0x004670b0, nfs::dead::SendMatrix_4670b0);
NFS_DIAGNOSTIC_CODE(0x004670b0, nfs::dead::SendMatrix_4670b0);
NFS_BIND_CODE(0x0048e550, nfs::dead::Construct_48e550);
NFS_DIAGNOSTIC_CODE(0x0048e550, nfs::dead::Construct_48e550);
NFS_BIND_CODE(0x004a08f0, nfs::dead::PrintStats_4a08f0);
NFS_DIAGNOSTIC_CODE(0x004a08f0, nfs::dead::PrintStats_4a08f0);
