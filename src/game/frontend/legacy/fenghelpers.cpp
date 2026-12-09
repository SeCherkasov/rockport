#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/array/element_lifetime.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/frontend/scripts/fereflist.h"
#include "game/frontend/widgets/fe_object_callback_dispatch.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a2c30.h"
#include "game/frontend/legacy/class_008a2c68.h"
#include "game/frontend/legacy/class_008a2cc0.h"
#include "game/frontend/legacy/class_008a2cc8.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void PackStringEntries_5b1780(void* head, int* count, int* offset, unsigned char* buffer);
}  // namespace nfs::frontend
namespace nfs::memory {
}  // namespace nfs::memory
namespace nfs::str {
int CompareNoCase(const char* left, const char* right);
}  // namespace nfs::str

// Bodies of zFEng.obj that have no file of their own yet.

namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x005AEB00, 50 bytes. Interpolates between two integers: the span
// (second less first, as an integer) times the float factor plus the
// constant at 0x008933D4 is truncated by the CRT's _ftol (0x007C4B80,
// input st(0), answer edx:eax, low half used) straight off the
// coprocessor stack, at full width; the word behind the fourth argument
// and the first argument are added and the sum is stored through the
// fifth. cdecl, bare `ret`.
namespace {


}  // namespace

void Interpolate_5aeb00(int first, int last, float factor, const int* extra,
                        int* out) {
    const long double wide =
        static_cast<long double>(last - first) * factor +
        NFS_OBJ(sharedGeneralHalf);
    *out = ::nfs::math::IntegerConversion::ToInt32(wide) + *extra + first;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00652B10: a five-byte `jmp 0x7C7250` onto the CRT free; the original
// calls it cdecl with one word and clears it itself.

}  // namespace

// 0x005AEE60, 33 bytes. Destructor, called by 0x005B59A0: table 0x8A2C2C
// is stored, the block at +0xC (if any) freed through the CRT relay
// 0x652B10, and the base table 0x8A2C14 stored. Thiscall, no stack
// words, `ret`.
void NFS_THISCALL Destroy_5aee60(void* self) {
    void* const block = At<void*>(self, 0xc);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A2C14, 0x18);
    if (block != nullptr) {
        ::nfs::memory::runtime::Release(block);
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A2C14);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using Delete5af210Fn = void NFS_THISCALL(void* self, int flags);

}  // namespace

// 0x005AF210, 94 bytes. Destructor: vtable 0x008A2C30, the block at +0xC
// back through 0x00652B10 when there is one, the object at +0x14 deleted
// through its slot 0 with 1 when there is one, then the base vtable
// 0x008A2C14. The EH frame only unwinds. thiscall, bare `ret`.
void NFS_THISCALL Destroy_5af210(void* self) {
    auto* const obj = static_cast<Class_008A2C30*>(self);
    obj->field_0 = NFS_AT(rdata_008A2C14, 0x1c);
    void* const block = At<void*>(self, 0xc);
    if (block != nullptr) {
        ::nfs::memory::runtime::Release(block);
    }
    void* const owned = At<void*>(self, 0x14);
    if (owned != nullptr) {
        Slot<Delete5af210Fn>(owned, 0x0)(owned, 1);
    }
    obj->field_0 = NFS_AT(rdata_008A2C14);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005AFC30, 78 bytes. When a column with the key exists (+0x14 of the
// 0x1C-byte entries at +0x24, counted at +0x18, unsigned), nine bytes are
// allocated (0x00652AD0, cdecl) and the text copied into them by bStrNCpy
// (0x00460CA0, cdecl); the block is not kept anywhere, as in the
// original. The original also rejects a found index of -1, which the
// bounded walk cannot produce. thiscall, `ret 0x8`, answers in al.
using CopyN5afc30Fn = char*(char* destination, const char* source,
                            int count);

bool NFS_THISCALL CopyForKey_5afc30(void* self, unsigned key,
                                    const char* text) {
    const unsigned count = At<unsigned>(self, 0x18);
    unsigned char* const entries = At<unsigned char*>(self, 0x24);
    for (unsigned at = 0; at < count; ++at) {
        if (At<unsigned>(entries + at * 0x1cu, 0x14) == key) {
            char* const block =
                static_cast<char*>(::nfs::memory::runtime::Allocate(9u));
            ::nfs::CodeAt<CopyN5afc30Fn>(0x00460ca0u)(block, text, 9);
            return true;
        }
    }
    return false;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
void FEObjectCallbackDispatch::RestoreBaseDispatch() {
    static_cast<volatile FEObjectCallbackDispatch*>(this)->table =
        NFS_AT(rdata_0089B05C, 0x8);
}

__attribute__((naked, noipa))
FEObjectCallbackDispatch* NFS_THISCALL DeleteFrontendResourceBase(FEObjectCallbackDispatch*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(rdata_0089B05C, 0x8), &memory::runtime::ReleaseUnspecified);
}

// 0x005B0440, 38 bytes. Destructor: table 0x8A2C68 is stored, the blocks
// at +0x4 and +0x8 are freed (0x652B10 twice, one `add esp,0x8`), and the
// base table 0x89B064 is stored last. Called by 0x005B0470. Thiscall, no
// stack words, `ret`.
void NFS_THISCALL Destroy_5b0440(void* self) {
    auto* const obj = static_cast<Class_008A2C68*>(self);
    void* const first = At<void*>(self, 0x4);
    obj->field_0 = NFS_AT(rdata_008A2C68);
    ::nfs::memory::runtime::Release(first);
    ::nfs::memory::runtime::Release(At<void*>(self, 0x8));
    obj->field_0 = NFS_AT(rdata_0089B05C, 0x8);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

using Elements5ba370Fn = void NFS_STDCALL(void* array, unsigned width,
                                          int count, unsigned destructor);

}  // namespace

// 0x005B04B0, 89 bytes. Deleting destructor, the array twin of 0x005BA370
// with element destructor 0x005AD810; a single object frees its block at
// +0xC through 0x00652B10 (null or not) and, with bit 0, itself through
// 0x00652B00. thiscall, `ret 0x4`, answers the block freed or the object.
void* NFS_THISCALL Delete_5b04b0(void* self, unsigned char flags) {
    if ((flags & 2u) != 0) {
        unsigned char* const block = static_cast<unsigned char*>(self) - 4;
        ::nfs::array::DestroyElements(
            self, 0x10u, At<int>(block, 0x0), reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(CodeAddress(0x005ad810u)));
        if ((flags & 1u) != 0) {
            ::nfs::memory::runtime::Release(block);
        }
        return block;
    }
    ::nfs::memory::runtime::Release(At<void*>(self, 0xc));
    if ((flags & 1u) != 0) {
        ::nfs::memory::runtime::Release(self);
    }
    return self;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005B0BB0, 34 bytes. Forwards to slot +0x18 of the object at +0x108
// (thiscall, four words) with the last two arguments swapped: frame
// arithmetic gives pushes of entry+0xC, +0x10, +0x8, +0x4, so the callee
// gets (first, second, fourth, third). Its answer stays in eax.
// Thiscall, four stack words, `ret 0x10`.
unsigned NFS_THISCALL Forward_5b0bb0(void* self, unsigned first,
                                     unsigned second, unsigned third,
                                     unsigned fourth) {
    using SlotFn = unsigned NFS_THISCALL(void* self, unsigned first,
                                         unsigned second, unsigned third,
                                         unsigned fourth);
    void* const target = At<void*>(self, 0x108);
    return Slot<SlotFn>(target, 0x18)(target, first, second, fourth, third);
}

}  // namespace nfs::frontend

namespace nfs::frontend {

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {using AttachFn_5b14d0 = void* NFS_THISCALL(void* self, void* owner,
                                           unsigned first, unsigned second);

}  // namespace

// 0x005B14D0, 29 bytes. With a target, calls its slot +0x08 (thiscall,
// three words: this, +0x64, +0x68); without one eax is this. Thiscall,
// one stack word, `ret 0x4`.
void* NFS_THISCALL Attach_5b14d0(void* self, void* target) {
    if (target == nullptr) {
        return self;
    }
    return Slot<AttachFn_5b14d0>(target, 0x8u)(
        target, self, At<unsigned>(self, 0x64u), At<unsigned>(self, 0x68u));
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {using MeasureFn_5b1880 = unsigned(void* head, void* count, void* length);

}  // namespace

// 0x005B1880, 29 bytes, slot 8 of 0x008A2CA4. Counts and measures the
// list at +0x3C of the argument into the cells held at +0x04 and +0x08
// (0x005B16F0, cdecl); al is one, the upper bytes of eax stay the
// callee's. Thiscall, one stack word, `ret 0x4`.
unsigned NFS_THISCALL Measure_5b1880(void* self, void* source) {
    auto* const obj = static_cast<Class_008A2CC0*>(self);
    const unsigned result = ::nfs::CodeAt<MeasureFn_5b1880>(0x005b16f0u)(
        At<void*>(source, 0x3cu), obj->field_4,
        obj->field_8);
    return (result & 0xffffff00u) | 1u;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005B18D0, 33 bytes. Packs the string entries starting at the word
// +0x3C of the argument, using the three words +0x4, +0x8, +0xC of this
// object as the count, offset and buffer (0x5B1780, cdecl, four words;
// pushes +0xC, +0x8, +0x4 and then the head). Answers 1. Thiscall, one
// stack word, `ret 0x4`.
unsigned char NFS_THISCALL Pack_5b18d0(void* self, void* source) {
    auto* const obj = static_cast<Class_008A2CC8*>(self);
    using PackFn = void(void* head, int* count, int* offset,
                        unsigned char* buffer);
    ::nfs::Named<PackFn>(&::nfs::frontend::PackStringEntries_5b1780)(At<void*>(source, 0x3c),
                                       obj->field_4,
                                       obj->field_8,
                                       obj->field_c);
    return 1;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005BDD20, 74 bytes. Destructor: vtable 0x008A2E1C goes to +0x0, the
// blocks at +0x8C, +0xA0 and +0x9C are released when present (0x00652B10,
// cdecl), and the base destructor 0x005BC0C0 (thiscall, bare `ret`) is
// reached by tail jump. Thiscall, bare `ret`.

// 0x005B2C50, 70 bytes. Replaces the block at +0x20 with a copy of the
// argument: the old one is released (0x00652B10, cdecl) and cleared; with
// a size at +0x18 a new block is allocated (0x00652AD0, cdecl), stored,
// and the size (read again) copied in as words and a byte tail. Thiscall,
// `ret 0x4`.

void NFS_THISCALL SetData_5b2c50(void* self, const void* source) {
    ::nfs::memory::runtime::Release(At<void*>(self, 0x20));
    At<void*>(self, 0x20) = nullptr;
    const unsigned size = At<unsigned>(self, 0x18);
    if (size == 0) {
        return;
    }
    void* const block = ::nfs::memory::runtime::Allocate(size);
    At<void*>(self, 0x20) = block;
    ::nfs::CopyBlock(block, source, At<unsigned>(self, 0x18));
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005B2D10, 53 bytes. The node of the chain at +0x1C (link +0x4) whose
// name (+0xC) matches the argument without case (bStrICmp 0x00460DD0,
// cdecl, zero on a match), or null. thiscall, `ret 0x4`.
using ICmp5b2d10Fn = int(const char* first, const char* second);

void* NFS_THISCALL FindByName_5b2d10(void* self, const char* name) {
    void* node = At<void*>(self, 0x1c);
    while (node != nullptr) {
        if (::nfs::Named<ICmp5b2d10Fn>(&::nfs::str::CompareNoCase)(
                At<const char*>(node, 0xc), name) == 0) {
            break;
        }
        node = At<void*>(node, 0x4);
    }
    return node;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005aeb00, nfs::frontend::Interpolate_5aeb00);
NFS_DIAGNOSTIC_CODE(0x005aeb00, nfs::frontend::Interpolate_5aeb00);
NFS_BIND_CODE(0x005aee60, nfs::frontend::Destroy_5aee60);
NFS_DIAGNOSTIC_CODE(0x005aee60, nfs::frontend::Destroy_5aee60);
NFS_BIND_CODE(0x005b59a0,
            nfs::memory::DeleteOwnedStorage<0x005b59a0,
                &nfs::frontend::Destroy_5aee60>);
NFS_DIAGNOSTIC_CODE(0x005b59a0,
            nfs::memory::DeleteOwnedStorage<0x005b59a0,
                &nfs::frontend::Destroy_5aee60>);
NFS_BIND_CODE(0x005af210, nfs::frontend::Destroy_5af210);
NFS_DIAGNOSTIC_CODE(0x005af210, nfs::frontend::Destroy_5af210);
NFS_BIND_CODE(0x005b5b90,
            nfs::memory::DeleteOwnedStorage<0x005b5b90,
                &nfs::frontend::Destroy_5af210>);
NFS_DIAGNOSTIC_CODE(0x005b5b90,
            nfs::memory::DeleteOwnedStorage<0x005b5b90,
                &nfs::frontend::Destroy_5af210>);
NFS_BIND_CODE(0x005afc30, nfs::frontend::CopyForKey_5afc30);
NFS_DIAGNOSTIC_CODE(0x005afc30, nfs::frontend::CopyForKey_5afc30);
NFS_BIND_CODE(0x005b0440, nfs::frontend::Destroy_5b0440);
NFS_DIAGNOSTIC_CODE(0x005b0440, nfs::frontend::Destroy_5b0440);
NFS_BIND_CODE(0x005b0470,
            nfs::memory::DeleteOwnedStorage<0x005b0470,
                &nfs::frontend::Destroy_5b0440>);
NFS_DIAGNOSTIC_CODE(0x005b0470,
            nfs::memory::DeleteOwnedStorage<0x005b0470,
                &nfs::frontend::Destroy_5b0440>);
NFS_BIND_CODE(0x005b04b0, nfs::frontend::Delete_5b04b0);
NFS_DIAGNOSTIC_CODE(0x005b04b0, nfs::frontend::Delete_5b04b0);
NFS_BIND_CODE(0x005b0bb0, nfs::frontend::Forward_5b0bb0);
NFS_DIAGNOSTIC_CODE(0x005b0bb0, nfs::frontend::Forward_5b0bb0);
NFS_BIND_CODE(0x005b14d0, nfs::frontend::Attach_5b14d0);
NFS_DIAGNOSTIC_CODE(0x005b14d0, nfs::frontend::Attach_5b14d0);
NFS_BIND_CODE(0x005b1880, nfs::frontend::Measure_5b1880);
NFS_DIAGNOSTIC_CODE(0x005b1880, nfs::frontend::Measure_5b1880);
NFS_BIND_CODE(0x005b18d0, nfs::frontend::Pack_5b18d0);
NFS_DIAGNOSTIC_CODE(0x005b18d0, nfs::frontend::Pack_5b18d0);
NFS_BIND_CODE(0x005b2c50, nfs::frontend::SetData_5b2c50);
NFS_DIAGNOSTIC_CODE(0x005b2c50, nfs::frontend::SetData_5b2c50);
NFS_BIND_CODE(0x005b2d10, nfs::frontend::FindByName_5b2d10);
NFS_DIAGNOSTIC_CODE(0x005b2d10, nfs::frontend::FindByName_5b2d10);
NFS_BIND_CODE(0x0050da70, nfs::frontend::DeleteFrontendResourceBase);
NFS_DIAGNOSTIC_CODE(0x0050da70, nfs::frontend::DeleteFrontendResourceBase);

namespace nfs::frontend {
namespace {

// Preserve the full incoming register reply on these original base-dispatch
// entries. Each derived vtable keeps its own destructor identity.
template <unsigned EntryAddress>
__attribute__((naked, noipa))
void NFS_THISCALL RestoreObjectCallbackDispatch(FEObjectCallbackDispatch*) {
    asm volatile("movl $%c[table],%c[dispatch](%%ecx)\n\tret"
                 :
                 : [table] "i"(NFS_AT(rdata_0089B05C, 0x8)),
                   [dispatch] "i"(offsetof(FEObjectCallbackDispatch, table))
                 : "memory");
}

}  // namespace
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00515c90, nfs::frontend::RestoreObjectCallbackDispatch<0x00515c90>);
NFS_DIAGNOSTIC_CODE(0x00515c90, nfs::frontend::RestoreObjectCallbackDispatch<0x00515c90>);
NFS_BIND_CODE(0x00515ca0, nfs::memory::DeleteOwnedStorage<0x00515ca0, &nfs::frontend::RestoreObjectCallbackDispatch<0x00515c90>>);
NFS_DIAGNOSTIC_CODE(0x00515ca0, nfs::memory::DeleteOwnedStorage<0x00515ca0, &nfs::frontend::RestoreObjectCallbackDispatch<0x00515c90>>);
NFS_BIND_CODE(0x00515df0, nfs::frontend::RestoreObjectCallbackDispatch<0x00515df0>);
NFS_DIAGNOSTIC_CODE(0x00515df0, nfs::frontend::RestoreObjectCallbackDispatch<0x00515df0>);
NFS_BIND_CODE(0x00515e00, nfs::memory::DeleteOwnedStorage<0x00515e00, &nfs::frontend::RestoreObjectCallbackDispatch<0x00515df0>>);
NFS_DIAGNOSTIC_CODE(0x00515e00, nfs::memory::DeleteOwnedStorage<0x00515e00, &nfs::frontend::RestoreObjectCallbackDispatch<0x00515df0>>);
NFS_BIND_CODE(0x00516730, nfs::frontend::RestoreObjectCallbackDispatch<0x00516730>);
NFS_DIAGNOSTIC_CODE(0x00516730, nfs::frontend::RestoreObjectCallbackDispatch<0x00516730>);
NFS_BIND_CODE(0x00516740, nfs::memory::DeleteOwnedStorage<0x00516740, &nfs::frontend::RestoreObjectCallbackDispatch<0x00516730>>);
NFS_DIAGNOSTIC_CODE(0x00516740, nfs::memory::DeleteOwnedStorage<0x00516740, &nfs::frontend::RestoreObjectCallbackDispatch<0x00516730>>);
NFS_BIND_CODE(0x00516770, nfs::frontend::RestoreObjectCallbackDispatch<0x00516770>);
NFS_DIAGNOSTIC_CODE(0x00516770, nfs::frontend::RestoreObjectCallbackDispatch<0x00516770>);
NFS_BIND_CODE(0x005167a0, nfs::memory::DeleteOwnedStorage<0x005167a0, &nfs::frontend::RestoreObjectCallbackDispatch<0x00516770>>);
NFS_DIAGNOSTIC_CODE(0x005167a0, nfs::memory::DeleteOwnedStorage<0x005167a0, &nfs::frontend::RestoreObjectCallbackDispatch<0x00516770>>);
NFS_BIND_CODE(0x00516790, nfs::frontend::RestoreObjectCallbackDispatch<0x00516790>);
NFS_DIAGNOSTIC_CODE(0x00516790, nfs::frontend::RestoreObjectCallbackDispatch<0x00516790>);
NFS_BIND_CODE(0x005167c0, nfs::memory::DeleteOwnedStorage<0x005167c0, &nfs::frontend::RestoreObjectCallbackDispatch<0x00516790>>);
NFS_DIAGNOSTIC_CODE(0x005167c0, nfs::memory::DeleteOwnedStorage<0x005167c0, &nfs::frontend::RestoreObjectCallbackDispatch<0x00516790>>);
NFS_BIND_CODE(0x00516d00, nfs::frontend::RestoreObjectCallbackDispatch<0x00516d00>);
NFS_DIAGNOSTIC_CODE(0x00516d00, nfs::frontend::RestoreObjectCallbackDispatch<0x00516d00>);
NFS_BIND_CODE(0x00516d10, nfs::memory::DeleteOwnedStorage<0x00516d10, &nfs::frontend::RestoreObjectCallbackDispatch<0x00516d00>>);
NFS_DIAGNOSTIC_CODE(0x00516d10, nfs::memory::DeleteOwnedStorage<0x00516d10, &nfs::frontend::RestoreObjectCallbackDispatch<0x00516d00>>);
NFS_BIND_CODE(0x00514c00, nfs::frontend::RestoreObjectCallbackDispatch<0x00514c00>);
NFS_DIAGNOSTIC_CODE(0x00514c00, nfs::frontend::RestoreObjectCallbackDispatch<0x00514c00>);
NFS_BIND_CODE(0x005247f0, nfs::memory::DeleteOwnedStorage<0x005247f0, &nfs::frontend::RestoreObjectCallbackDispatch<0x00514c00>>);
NFS_DIAGNOSTIC_CODE(0x005247f0, nfs::memory::DeleteOwnedStorage<0x005247f0, &nfs::frontend::RestoreObjectCallbackDispatch<0x00514c00>>);
NFS_BIND_CODE(0x00514c30, nfs::frontend::RestoreObjectCallbackDispatch<0x00514c30>);
NFS_DIAGNOSTIC_CODE(0x00514c30, nfs::frontend::RestoreObjectCallbackDispatch<0x00514c30>);
NFS_BIND_CODE(0x00524810, nfs::memory::DeleteOwnedStorage<0x00524810, &nfs::frontend::RestoreObjectCallbackDispatch<0x00514c30>>);
NFS_DIAGNOSTIC_CODE(0x00524810, nfs::memory::DeleteOwnedStorage<0x00524810, &nfs::frontend::RestoreObjectCallbackDispatch<0x00514c30>>);
NFS_BIND_CODE(0x00514c60, nfs::frontend::RestoreObjectCallbackDispatch<0x00514c60>);
NFS_DIAGNOSTIC_CODE(0x00514c60, nfs::frontend::RestoreObjectCallbackDispatch<0x00514c60>);
NFS_BIND_CODE(0x00524830, nfs::memory::DeleteOwnedStorage<0x00524830, &nfs::frontend::RestoreObjectCallbackDispatch<0x00514c60>>);
NFS_DIAGNOSTIC_CODE(0x00524830, nfs::memory::DeleteOwnedStorage<0x00524830, &nfs::frontend::RestoreObjectCallbackDispatch<0x00514c60>>);
NFS_BIND_CODE(0x005b04a0, nfs::frontend::RestoreObjectCallbackDispatch<0x005b04a0>);
NFS_DIAGNOSTIC_CODE(0x005b04a0, nfs::frontend::RestoreObjectCallbackDispatch<0x005b04a0>);
NFS_BIND_CODE(0x005b0510, nfs::memory::DeleteOwnedStorage<0x005b0510, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b04a0>>);
NFS_DIAGNOSTIC_CODE(0x005b0510, nfs::memory::DeleteOwnedStorage<0x005b0510, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b04a0>>);
NFS_BIND_CODE(0x005b0820, nfs::frontend::RestoreObjectCallbackDispatch<0x005b0820>);
NFS_DIAGNOSTIC_CODE(0x005b0820, nfs::frontend::RestoreObjectCallbackDispatch<0x005b0820>);
NFS_BIND_CODE(0x005b0830, nfs::memory::DeleteOwnedStorage<0x005b0830, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b0820>>);
NFS_DIAGNOSTIC_CODE(0x005b0830, nfs::memory::DeleteOwnedStorage<0x005b0830, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b0820>>);
NFS_BIND_CODE(0x005b0910, nfs::frontend::RestoreObjectCallbackDispatch<0x005b0910>);
NFS_DIAGNOSTIC_CODE(0x005b0910, nfs::frontend::RestoreObjectCallbackDispatch<0x005b0910>);
NFS_BIND_CODE(0x005b0920, nfs::memory::DeleteOwnedStorage<0x005b0920, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b0910>>);
NFS_DIAGNOSTIC_CODE(0x005b0920, nfs::memory::DeleteOwnedStorage<0x005b0920, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b0910>>);
NFS_BIND_CODE(0x005b15e0, nfs::frontend::RestoreObjectCallbackDispatch<0x005b15e0>);
NFS_DIAGNOSTIC_CODE(0x005b15e0, nfs::frontend::RestoreObjectCallbackDispatch<0x005b15e0>);
NFS_BIND_CODE(0x005b15f0, nfs::memory::DeleteOwnedStorage<0x005b15f0, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b15e0>>);
NFS_DIAGNOSTIC_CODE(0x005b15f0, nfs::memory::DeleteOwnedStorage<0x005b15f0, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b15e0>>);
NFS_BIND_CODE(0x005b1640, nfs::frontend::RestoreObjectCallbackDispatch<0x005b1640>);
NFS_DIAGNOSTIC_CODE(0x005b1640, nfs::frontend::RestoreObjectCallbackDispatch<0x005b1640>);
NFS_BIND_CODE(0x005b1650, nfs::memory::DeleteOwnedStorage<0x005b1650, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b1640>>);
NFS_DIAGNOSTIC_CODE(0x005b1650, nfs::memory::DeleteOwnedStorage<0x005b1650, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b1640>>);
NFS_BIND_CODE(0x005b16c0, nfs::frontend::RestoreObjectCallbackDispatch<0x005b16c0>);
NFS_DIAGNOSTIC_CODE(0x005b16c0, nfs::frontend::RestoreObjectCallbackDispatch<0x005b16c0>);
NFS_BIND_CODE(0x005b16d0, nfs::memory::DeleteOwnedStorage<0x005b16d0, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b16c0>>);
NFS_DIAGNOSTIC_CODE(0x005b16d0, nfs::memory::DeleteOwnedStorage<0x005b16d0, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b16c0>>);
NFS_BIND_CODE(0x005b1a60, nfs::frontend::RestoreObjectCallbackDispatch<0x005b1a60>);
NFS_DIAGNOSTIC_CODE(0x005b1a60, nfs::frontend::RestoreObjectCallbackDispatch<0x005b1a60>);
NFS_BIND_CODE(0x005b1a70, nfs::memory::DeleteOwnedStorage<0x005b1a70, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b1a60>>);
NFS_DIAGNOSTIC_CODE(0x005b1a70, nfs::memory::DeleteOwnedStorage<0x005b1a70, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b1a60>>);
NFS_BIND_CODE(0x005b1af0, nfs::frontend::RestoreObjectCallbackDispatch<0x005b1af0>);
NFS_DIAGNOSTIC_CODE(0x005b1af0, nfs::frontend::RestoreObjectCallbackDispatch<0x005b1af0>);
NFS_BIND_CODE(0x005b1b20, nfs::memory::DeleteOwnedStorage<0x005b1b20, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b1af0>>);
NFS_DIAGNOSTIC_CODE(0x005b1b20, nfs::memory::DeleteOwnedStorage<0x005b1b20, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b1af0>>);
NFS_BIND_CODE(0x005b1b10, nfs::frontend::RestoreObjectCallbackDispatch<0x005b1b10>);
NFS_DIAGNOSTIC_CODE(0x005b1b10, nfs::frontend::RestoreObjectCallbackDispatch<0x005b1b10>);
NFS_BIND_CODE(0x005b1b40, nfs::memory::DeleteOwnedStorage<0x005b1b40, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b1b10>>);
NFS_DIAGNOSTIC_CODE(0x005b1b40, nfs::memory::DeleteOwnedStorage<0x005b1b40, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b1b10>>);
NFS_BIND_CODE(0x005ada10, nfs::frontend::RestoreObjectCallbackDispatch<0x005ada10>);
NFS_DIAGNOSTIC_CODE(0x005ada10, nfs::frontend::RestoreObjectCallbackDispatch<0x005ada10>);
NFS_BIND_CODE(0x005b3eb0, nfs::memory::DeleteOwnedStorage<0x005b3eb0, &nfs::frontend::RestoreObjectCallbackDispatch<0x005ada10>>);
NFS_DIAGNOSTIC_CODE(0x005b3eb0, nfs::memory::DeleteOwnedStorage<0x005b3eb0, &nfs::frontend::RestoreObjectCallbackDispatch<0x005ada10>>);
NFS_BIND_CODE(0x005ada20, nfs::frontend::RestoreObjectCallbackDispatch<0x005ada20>);
NFS_DIAGNOSTIC_CODE(0x005ada20, nfs::frontend::RestoreObjectCallbackDispatch<0x005ada20>);
NFS_BIND_CODE(0x005b3f10, nfs::memory::DeleteOwnedStorage<0x005b3f10, &nfs::frontend::RestoreObjectCallbackDispatch<0x005ada20>>);
NFS_DIAGNOSTIC_CODE(0x005b3f10, nfs::memory::DeleteOwnedStorage<0x005b3f10, &nfs::frontend::RestoreObjectCallbackDispatch<0x005ada20>>);
NFS_BIND_CODE(0x005b18a0, nfs::frontend::RestoreObjectCallbackDispatch<0x005b18a0>);
NFS_DIAGNOSTIC_CODE(0x005b18a0, nfs::frontend::RestoreObjectCallbackDispatch<0x005b18a0>);
NFS_BIND_CODE(0x005b86a0, nfs::memory::DeleteOwnedStorage<0x005b86a0, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b18a0>>);
NFS_DIAGNOSTIC_CODE(0x005b86a0, nfs::memory::DeleteOwnedStorage<0x005b86a0, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b18a0>>);
NFS_BIND_CODE(0x005b1900, nfs::frontend::RestoreObjectCallbackDispatch<0x005b1900>);
NFS_DIAGNOSTIC_CODE(0x005b1900, nfs::frontend::RestoreObjectCallbackDispatch<0x005b1900>);
NFS_BIND_CODE(0x005b86c0, nfs::memory::DeleteOwnedStorage<0x005b86c0, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b1900>>);
NFS_DIAGNOSTIC_CODE(0x005b86c0, nfs::memory::DeleteOwnedStorage<0x005b86c0, &nfs::frontend::RestoreObjectCallbackDispatch<0x005b1900>>);
