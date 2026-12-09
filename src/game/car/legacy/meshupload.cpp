#include "platform/render.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Upload, zPhysicsBehaviors.obj.

// Vertex-buffer upload for a vehicle mesh set from zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


}  // namespace

// 0x006BE590, 260 bytes. thiscall, no stack words, bare `ret`; answers the
// number of buffers created.
//
// Walks the +0x10 records of 0x68 bytes at +0x14 (signed `jle`/`jl` on the
// count, re-read after each record). A record whose key +0x30 equals the
// previous record's key (-1 before the first) shares the previous buffer
// and vertex count: +0x54 and +0x58 take them (0 and 0 before any buffer
// was made). Otherwise the device at 0x00982BDC creates a vertex buffer
// (slot +0x68, COM stdcall: length +0x50, usage 8, FVF 0, pool 1, into
// +0x54, no share handle), the vertex count +0x58 is the length divided
// (unsigned) by the stride +0x8 of the format at +0x34, the buffer is
// locked whole (slot +0x2C, flags 0), the +0x50 bytes at +0x4C are copied
// in (`rep movsd` then `rep movsb`), the buffer unlocked (slot +0x30) and
// counted. Both COM answers are ignored. Last, +0x20 becomes 2.

int NFS_THISCALL Upload_6be590(void* self) {
    int created = 0;
    int previous = -1;
    void* buffer = nullptr;
    unsigned vertices = 0;
    for (int index = 0; index < At<int>(self, 0x10); ++index) {
        unsigned char* const record =
            At<unsigned char*>(self, 0x14) + index * 0x68;
        if (At<int>(record, 0x30) == previous) {
            At<void*>(record, 0x54) = buffer;
            At<unsigned>(record, 0x58) = vertices;
        } else {
            void* const device = NFS_OBJ(bss_00982BDC, .field_00);
            ::nfs::platform::render::CreateBuffer(device, At<unsigned>(record, 0x50), false, &At<void*>(record, 0x54));
            vertices = At<unsigned>(record, 0x50) /
                       At<unsigned>(At<void*>(record, 0x34), 0x8);
            At<unsigned>(record, 0x58) = vertices;
            void* const locking = At<void*>(record, 0x54);
            void* data;
            ::nfs::platform::render::MapBuffer(locking, 0, 0, &data, ::nfs::platform::render::MapAccess::Write);
            CopyBlock(data, At<void*>(record, 0x4c), At<unsigned>(record, 0x50));
            void* const unlocking = At<void*>(record, 0x54);
            ::nfs::platform::render::UnlockBuffer(unlocking);
            ++created;
            buffer = At<void*>(record, 0x54);
        }
        previous = At<int>(record, 0x30);
    }
    At<unsigned>(self, 0x20) = 2;
    return created;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006be590, nfs::car::Upload_6be590);
NFS_DIAGNOSTIC_CODE(0x006be590, nfs::car::Upload_6be590);
