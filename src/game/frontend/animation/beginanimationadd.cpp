#include "core/field.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL Resize_5b1e80(void* self, unsigned count);
}  // namespace nfs::frontend



// Batch 16, part Y.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x005B1F80 -- thiscall, one stack argument, `ret 4`.
using AlreadyHeldFn = void* NFS_THISCALL(void* self, void* subject);
// 0x005B1E80 -- thiscall, one stack argument, `ret 4`.
using ReserveFn = void NFS_THISCALL(void* self, unsigned wanted);
// 0x005B5B10 -- thiscall, two stack arguments, `ret 8`.
using TakeFreeFn = void* NFS_THISCALL(void* pool, int size, void* tag);
// 0x00652AC0 -- five bytes of relay, and the call site pops one argument.
// 0x005B59C0 -- thiscall, one stack argument, `ret 4`.
using SizeItFn = void NFS_THISCALL(void* node, int size);
// 0x0050D700 -- thiscall, one stack argument, `ret 4`.
using LinkFn = void NFS_THISCALL(void* pool, void* node);

}  // namespace


// ---------------------------------------------------------------------------
// 0x005B8B70 -- add one binding to the table, unless it is already there.
//
// thiscall, three stack arguments, `ret 0xC`; the answer is a byte and every
// caller reads it.
//
// The count is at +0x84 and the rows are twelve bytes apart from the base at
// +0x88, three words each: the first argument, the node's +0x10, and the
// second. 0x005B1E80 is asked to make room for one more before anything is
// written, and the count itself is not stepped here -- that call owns it, and
// the index used below is the count as it was on entry.
//
// The node comes out of the pool at +0x74, sized by the third argument's +0x38
// plus two and tagged with +0x7C. When the pool has none, twenty bytes are
// taken from the allocator and stamped by hand: the table pointer 0x008A2C2C,
// two words of 0xABADCAFE, and two of nothing. If the allocator answers
// nothing the original carries straight on with a null node and reads through
// it two instructions later; that is reproduced rather than guarded, because
// the guard would hide the allocator failing.
// ---------------------------------------------------------------------------
unsigned char NFS_THISCALL AddRowBinding_5b8b70(void* self, void* subject,
                                                void* extra, void* shape) {
    if (::nfs::CodeAt<AlreadyHeldFn>(0x005b1f80u)(self, subject) != nullptr) {
        return 0;
    }

    const unsigned index = At<unsigned>(self, 0x84);
    ::nfs::Named<ReserveFn>(&::nfs::frontend::Resize_5b1e80)(self, index + 1);

    void* const pool = &At<void*>(self, 0x74);
    void* node = ::nfs::CodeAt<TakeFreeFn>(0x005b5b10u)(
        pool, At<int>(shape, 0x38) + 2, At<void*>(self, 0x7c));

    if (node == nullptr) {
        void* const fresh = ::nfs::memory::runtime::Allocate(0x14);
        if (fresh != nullptr) {
            At<void*>(fresh, 0x0c) = nullptr;
            At<void*>(fresh, 0x10) = nullptr;
            At<unsigned>(fresh, 0x04) = 0xabadcafeu;
            At<unsigned>(fresh, 0x08) = 0xabadcafeu;
            At<unsigned>(fresh, 0x00) = NFS_AT(rdata_008A2C14, 0x18);
            node = fresh;
        }
        ::nfs::CodeAt<SizeItFn>(0x005b59c0u)(node, At<int>(shape, 0x38) + 2);
        ::nfs::CodeAt<LinkFn>(0x0050d700u)(pool, node);
    }

    unsigned char* const row =
        At<unsigned char*>(self, 0x88) + index * 12u;
    At<void*>(row, 0) = subject;
    At<void*>(row, 4) = At<void*>(node, 0x10);
    At<void*>(row, 8) = extra;
    return 1;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b8b70, nfs::frontend::AddRowBinding_5b8b70);
NFS_DIAGNOSTIC_CODE(0x005b8b70, nfs::frontend::AddRowBinding_5b8b70);
