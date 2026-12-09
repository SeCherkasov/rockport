#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/file/legacy/file.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void NFS_THISCALL Rain_Init(void* self, int stream, float);
}  // namespace nfs::world



// ResetBothViews, zWorld.obj.

namespace nfs::sweep19 {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00749D70. Resets the two global objects at 0x009196B8 and 0x00919728: the
// word at +0x36A0 to zero, then 0x0073C6B0 with the flag 1 and the scale 1.0f.
void ResetBothViews_749d70() {
    At<unsigned>(NFS_OBJ(bss_00919650, .field_68), 0x36a0) = 0u;
    ::nfs::Named<void NFS_THISCALL(void*, int, float)>(&::nfs::world::Rain_Init)(
        NFS_OBJ(bss_00919650, .field_68), 1, 1.0f);
    At<unsigned>(NFS_OBJ(bss_009196C0, .field_68), 0x36a0) = 0u;
    ::nfs::Named<void NFS_THISCALL(void*, int, float)>(&::nfs::world::Rain_Init)(
        NFS_OBJ(bss_009196C0, .field_68), 1, 1.0f);
}

}  // namespace nfs::sweep19

NFS_BIND_CODE(0x00749d70, nfs::sweep19::ResetBothViews_749d70);
NFS_DIAGNOSTIC_CODE(0x00749d70, nfs::sweep19::ResetBothViews_749d70);
