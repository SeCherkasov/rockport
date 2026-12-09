#include "game/camera/controllers/camera_registry_storage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::hash {
unsigned long long Hash64String(const char* text);
}  // namespace nfs::hash



namespace nfs::frontend {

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

// 0x00471B60, 143 bytes. For every director in the vector 0x00911300
// whose word +0x8 equals `id` and whose attribute object +0x20 is set:
// hashes "CDActionDrive" (0x00894C20) with Attrib::StringHash64
// (0x004522F0) and Attrib::StringHash32 (0x004519D0, answer unused), and
// when the 64-bit key returned by the object's slot +0xC (thiscall)
// matches, stores `value` at +0x2C0. Cdecl, bare `ret`.
using Set471b60Hash64Fn = unsigned long long(const char* text);
using Set471b60Hash32Fn = unsigned(const char* text);
using Set471b60KeyFn = const unsigned* NFS_THISCALL(void* object);

void SetDirectorValue_471b60(int id, unsigned value) {
    for (void** entry = Global<void**>(::nfs::camera::CameraDirectorRegistryDataAddress());
         entry != Global<void**>(::nfs::camera::CameraDirectorRegistryDataAddress()) + Global<int>(::nfs::camera::CameraDirectorRegistryCountAddress());
         ++entry) {
        void* const director = *entry;
        if (At<int>(director, 0x8) != id) {
            continue;
        }
        void* const object = At<void*>(director, 0x20);
        if (object == nullptr) {
            continue;
        }
        const char* const name = reinterpret_cast<const char*>(NFS_AT(rdata_00894C1C, 0x4));
        const unsigned long long wide =
            ::nfs::Named<Set471b60Hash64Fn>(&::nfs::hash::Hash64String)(name);
        ::nfs::Named<Set471b60Hash32Fn>(&::nfs::HashString)(name);
        const unsigned* const key =
            Slot<Set471b60KeyFn>(object, 0xc)(object);
        if (key[0] == static_cast<unsigned>(wide) &&
            key[1] == static_cast<unsigned>(wide >> 32)) {
            At<unsigned>(director, 0x2c0) = value;
        }
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00471b60, nfs::frontend::SetDirectorValue_471b60);
NFS_DIAGNOSTIC_CODE(0x00471b60, nfs::frontend::SetDirectorValue_471b60);
