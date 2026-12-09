#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::car {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x006AC280: publish the field at +0xD0 through the table at +0xE0.
void NFS_THISCALL PublishThroughTable_6ac280(void* self, unsigned index,
                                             unsigned value) {
    void* const held = At<void*>(self, 0xe0 + index * 4u);
    At<unsigned>(held, 0xd0) = value;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006ac280, nfs::car::PublishThroughTable_6ac280);
NFS_DIAGNOSTIC_CODE(0x006ac280, nfs::car::PublishThroughTable_6ac280);
