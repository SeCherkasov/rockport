#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/render/ivisualtreatment.h"
#include "game/memory/legacy/memory.h"

// 0x0074B8B0 -- the constructor of the object at 0x006DC350's `this`, and
// nothing but nine attribute bindings and a dozen scalar defaults.
//
// Three of the nine handles live inside the object; the other six are 20-byte
// handles taken from the current allocator and hung off 16-byte wrappers taken
// from the general heap. The three inline ones sit at +0x184, +0x198 and
// +0x1AC -- 20 bytes apart, which is what CollectionHandle measures -- and the
// six pointers at +0x1C0 through +0x1D4.
//
// Both binders are ours. 0x0074B810 and 0x006D27C0 are the same
// HandleBindByKey template attrib/bind.cpp registers, differing only in the
// class key their Lookup carries, so both are reached with CodeAt: the address
// no longer holds the game's code. Their argument order is the one the pushes
// give -- key first, then the two zeros -- and it matches the template's
// (self, collection_key, unknown_0c, unknown_00).
//
// None of the nine collection keys resolves in data/hash_names.txt, so none is
// named:
//
//   +0x184  0xEEC2271A   inline, through 0x0074B810
//   +0x198  0x681BEF75   inline, through 0x0074B810
//   +0x1AC  0xEE6074A3   inline, through 0x0074B810
//   +0x1C0  0x334F1E4D   wrapped, through 0x006D27C0
//   +0x1C4  0xBFA7B6AC   wrapped, through 0x006D27C0
//   +0x1C8  0x15746132   wrapped, through 0x006D27C0
//   +0x1CC  0x30656612   wrapped, through 0x006D27C0
//   +0x1D0  0x90D06C71   wrapped, through 0x006D27C0
//   +0x1D4  0x6B40EB80   wrapped, through 0x006D27C0
//
// The wrapper is sixteen bytes and comes in two shapes, which is why the six
// are not one loop. The first four end with the byte pair at +0x0C and +0x0D
// set and +0x0E cleared, leaving +0x0F untouched (0x0074B970..0x0074B977);
// the last two clear the whole word at +0x0C instead (0x0074BB32). The store
// order of each is the original's.
//
// Both shapes tolerate a refused allocation, and the two refusals are not the
// same. A refused 16-byte wrapper leaves the member null and skips the handle
// entirely (0x0074B97D); a refused 20-byte handle still builds the wrapper,
// with a null in its first word (0x0074B966). That is what the bytes do.
//
// The accounted allocation is written out rather than called: MSVC expanded it
// inline with a literal size, so the zero-size test folded away and the only
// call left is the one to Account at 0x0074B934, followed by the indirect slot
// 0 of the current allocator at 0x0074B947. memory::AllocAccounted would add a
// call the original does not make.
//
// The frame is an SEH frame -- the cleanup for the six new-expressions -- and
// it is not reproduced, the way attrib/load.cpp does not reproduce its own.
// The `mov BYTE PTR [esp+0x20], N` steps that number the live objects go with
// it.
//
// thiscall with nothing on the stack: the entry takes `this` in ecx
// (0x0074B8CE) and the exit is a bare `ret` at 0x0074BC1C. eax carries `this`
// back out (0x0074BC0E), which is the constructor convention, and the caller
// at 0x006DC350 is entitled to read it.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0074B810 and 0x006D27C0 -- attrib/bind.cpp's HandleBindByKey. thiscall,
// twelve bytes of stack arguments, `ret 0xC`. Ours, hence CodeAt.
using BindByKeyFn = CollectionHandle* NFS_THISCALL(CollectionHandle* self,
                                                   unsigned collection_key,
                                                   unsigned unknown_0c,
                                                   void* unknown_00);

constexpr unsigned kBindInline = 0x0074b810u;
constexpr unsigned kBindWrapped = 0x006d27c0u;

// 0x00652AD0 -- the general heap, one argument, cdecl. Ours since
// msvc/relay.cpp, hence CodeAt.
using AllocateFn = void*(unsigned size);
constexpr unsigned kAllocate = 0x00652ad0u;

constexpr unsigned kHandleSize = 0x14u;
constexpr unsigned kWrapperSize = 0x10u;

// One 20-byte handle, taken from the current allocator and bound. Null when
// the allocator refused, which is the branch at 0x0074B966.
inline CollectionHandle* TakeBoundHandle(unsigned collection_key) {
    memory::AttributeAllocation::AdjustAccountedBytes(kHandleSize, 1);
    CollectionHandle* const handle =
        static_cast<CollectionHandle*>(memory::Alloc(kHandleSize, nullptr));
    if (handle == nullptr) {
        return nullptr;
    }
    return ::nfs::CodeAt<BindByKeyFn>(kBindWrapped)(handle, collection_key, 0,
                                                    nullptr);
}

// The two wrapper shapes. always_inline because the original has no helper
// here at all -- MSVC expanded both six times over, and a call of ours where
// the original makes none is exactly what `make calls` counts.

// 0x0074B912..0x0074B97D, and three more copies. Store order is the
// original's: the handle, two words, then the three bytes.
__attribute__((always_inline)) inline void* TakeFlaggedWrapper(
    unsigned collection_key) {
    void* const wrapper = ::nfs::CodeAt<AllocateFn>(kAllocate)(kWrapperSize);
    if (wrapper == nullptr) {
        return nullptr;
    }
    ::nfs::StoreWord(wrapper, 0x0, TakeBoundHandle(collection_key));
    ::nfs::StoreWord(wrapper, 0x4, 0u);
    ::nfs::StoreWord(wrapper, 0x8, 0u);
    At<unsigned char>(wrapper, 0xd) = 1;
    At<unsigned char>(wrapper, 0xe) = 0;
    At<unsigned char>(wrapper, 0xc) = 1;
    return wrapper;
}

// 0x0074BB4E..0x0074BBC2, and one more copy. The tail word is cleared whole
// rather than by bytes, and the store order runs backwards from +0x0C.
__attribute__((always_inline)) inline void* TakeZeroedWrapper(
    unsigned collection_key) {
    void* const wrapper = ::nfs::CodeAt<AllocateFn>(kAllocate)(kWrapperSize);
    if (wrapper == nullptr) {
        return nullptr;
    }
    ::nfs::StoreWord(wrapper, 0x0, TakeBoundHandle(collection_key));
    ::nfs::StoreWord(wrapper, 0xc, 0u);
    ::nfs::StoreWord(wrapper, 0x8, 0u);
    ::nfs::StoreWord(wrapper, 0x4, 0u);
    return wrapper;
}

}  // namespace

void* NFS_THISCALL IVisualTreatment_IVisualTreatment(void* self) {
    auto* const visual_treatment = static_cast<IVisualTreatment*>(self);
    // The three inline handles, 0x0074B8CD..0x0074B912.
    ::nfs::CodeAt<BindByKeyFn>(kBindInline)(&visual_treatment->field_184,
                                            0xeec2271au, 0, nullptr);
    ::nfs::CodeAt<BindByKeyFn>(kBindInline)(&visual_treatment->field_198,
                                            0x681bef75u, 0, nullptr);
    ::nfs::CodeAt<BindByKeyFn>(kBindInline)(&visual_treatment->field_1ac,
                                            0xee6074a3u, 0, nullptr);

    // The six wrapped ones, 0x0074B912..0x0074BBC4.
    ::nfs::StoreWord(self, 0x1c0, TakeFlaggedWrapper(0x334f1e4du));
    ::nfs::StoreWord(self, 0x1c4, TakeFlaggedWrapper(0xbfa7b6acu));
    ::nfs::StoreWord(self, 0x1c8, TakeFlaggedWrapper(0x15746132u));
    ::nfs::StoreWord(self, 0x1cc, TakeFlaggedWrapper(0x30656612u));
    ::nfs::StoreWord(self, 0x1d0, TakeZeroedWrapper(0x90d06c71u));
    ::nfs::StoreWord(self, 0x1d4, TakeZeroedWrapper(0x6b40eb80u));

    // The scalar tail, 0x0074BBC8..0x0074BC04, in the original's order. The
    // three floats are stored as the bit patterns the original's immediates
    // carry: -1.0f twice and 1.0f once.
    ::nfs::StoreWord(self, 0x1d8, -1.0f);
    ::nfs::StoreWord(self, 0x1dc, -1.0f);
    // A negative value disables the optional visual-look override. The old
    // debug heap happened to supply a negative float here; native allocation
    // must not turn uninitialized storage into an active override.
    ::nfs::StoreWord(self, 0x1e0, -1.0f);
    ::nfs::StoreWord(self, 0x178, 0u);
    ::nfs::StoreWord(self, 0x180, 0u);
    ::nfs::StoreWord(self, 0x17c, 0u);
    ::nfs::StoreWord(self, 0x0, 0u);
    ::nfs::StoreWord(self, 0x1e4, 0u);
    ::nfs::StoreWord(self, 0x174, 1.0f);
    ::nfs::StoreWord(self, 0x1e8, 0xffffffffu);
    return self;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0074b8b0, nfs::attrib::IVisualTreatment_IVisualTreatment);
NFS_DIAGNOSTIC_CODE(0x0074b8b0, nfs::attrib::IVisualTreatment_IVisualTreatment);
