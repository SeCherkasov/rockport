#include "core/field.h"
#include "game/video/playback/movie_memory_hooks.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/video/legacy/class_008c27c0.h"
#include "core/original_data/shared/objects.h"
#include "game/video/original_data/objects.h"

// AddNode, Allocate, Attach, Construct and others, EA library unit 14.

namespace nfs::video {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007F87FA, 77 bytes. Fills a settings block with defaults: +0x00 =
// 0x20, +0x04 = 0x15E, +0x08 = 0x258, +0x0C = 0x32, +0x10/+0x14 = -1,
// +0x18/+0x1C = 2, bytes +0x24..+0x27 = 0xFF, +0x20/+0x28/+0x2C/+0x30 = 0.
// thiscall, `ret`; answers the block.
void* NFS_THISCALL Defaults_7f87fa(void* self) {
    At<int>(self, 0x10) = -1;
    At<int>(self, 0x14) = -1;
    At<unsigned>(self, 0x18) = 2u;
    At<unsigned>(self, 0x1c) = 2u;
    At<unsigned>(self, 0x0) = 0x20u;
    At<unsigned>(self, 0x4) = 0x15eu;
    At<unsigned>(self, 0x8) = 0x258u;
    At<unsigned>(self, 0xc) = 0x32u;
    At<unsigned char>(self, 0x24) = 0xffu;
    At<unsigned char>(self, 0x25) = 0xffu;
    At<unsigned char>(self, 0x26) = 0xffu;
    At<unsigned char>(self, 0x27) = 0xffu;
    At<unsigned>(self, 0x20) = 0u;
    At<unsigned>(self, 0x28) = 0u;
    At<unsigned>(self, 0x2c) = 0u;
    At<unsigned>(self, 0x30) = 0u;
    return self;
}
namespace {

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x007F9A79, 30 bytes. Stores the sink (first word) at +0x18 and the
// value (second word) at +4, then hands self and the value to the sink's
// slot +4 (thiscall on the sink, which stays in ecx; two words popped by
// the callee -- `pop esi` follows directly). Answers its result.
// thiscall, ret 0x8.
using Attach7f9a79Fn = int NFS_THISCALL(void* sink, void* source,
                                        unsigned value);

int NFS_THISCALL Attach_7f9a79(void* self, void* sink, unsigned value) {
    At<void*>(self, 0x18) = sink;
    At<unsigned>(self, 0x4) = value;
    return Slot<Attach7f9a79Fn>(sink, 0x4)(sink, self, value);
}
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007FA2B8, 62 bytes. Counted allocation: adds the size to the total at
// +0xC (raising the signed peak at +8), bumps the count at +0x10 and takes
// size + 4 bytes from the allocator hook at 0x00909E54 (tag
// "MyAllocator::Alloc" at 0x008C27D4, alignment 4, pool word 0x00909E5C);
// the size goes to the first word and the block after it is answered.
// The second argument is not read. thiscall, ret 0x8.
using Alloc7fa2b8Fn = void*(const char* tag, int size, int flags,
                            int alignment, int pool);

void* NFS_THISCALL Allocate_7fa2b8(void* self, int size, int) {
    auto* const obj = static_cast<::nfs::video::Class_008C27C0*>(self);
    At<int>(self, 0xc) += size;
    const int total = At<int>(self, 0xc);
    if (total > obj->field_8) {
        obj->field_8 = total;
    }
    obj->field_10 += 1;
    int* const block = static_cast<int*>(::nfs::video::MovieAllocationHook<Alloc7fa2b8Fn>()(
        reinterpret_cast<const char*>(NFS_AT(rdata_008C27D4)), size + 4, 0, 4,
        static_cast<int>(::nfs::video::MovieMemoryHookState().context)));
    *block = size;
    return block + 1;
}
// 0x007FA62E, 32 bytes. Constructor: the vtable 0x008C2930, two empty
// self-linked list heads at +0x20 and +0x28, 1 at +0xC. Answers self.
// thiscall, `ret`.
void* NFS_THISCALL Construct_7fa62e(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    At<unsigned>(at, 0x0) = NFS_AT(rdata_008C28D0, __builtin_offsetof(::nfs::copy::Rdata_008C28D0, field_60));
    void* const first = at + 0x20;
    At<void*>(first, 0x0) = first;
    At<void*>(first, 0x4) = first;
    void* const second = at + 0x28;
    At<void*>(second, 0x0) = second;
    At<void*>(second, 0x4) = second;
    At<unsigned>(at, 0xc) = 1;
    return self;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007f87fa, nfs::video::Defaults_7f87fa);
NFS_DIAGNOSTIC_CODE(0x007f87fa, nfs::video::Defaults_7f87fa);
NFS_BIND_CODE(0x007f9a79, nfs::video::Attach_7f9a79);
NFS_DIAGNOSTIC_CODE(0x007f9a79, nfs::video::Attach_7f9a79);
NFS_BIND_CODE(0x007fa2b8, nfs::video::Allocate_7fa2b8);
NFS_DIAGNOSTIC_CODE(0x007fa2b8, nfs::video::Allocate_7fa2b8);
NFS_BIND_CODE(0x007fa62e, nfs::video::Construct_7fa62e);
NFS_DIAGNOSTIC_CODE(0x007fa62e, nfs::video::Construct_7fa62e);
