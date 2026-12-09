#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



namespace nfs::shape21 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape21

namespace nfs::attrib {

// Batch sixty-four.

struct Array;
unsigned NFS_THISCALL ArrayGetCount(const Array* array);
void* DefaultValuePtr(unsigned);

}  // namespace nfs::attrib

namespace nfs::shape21 {

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ArrayGetCountFn = decltype(::nfs::attrib::ArrayGetCount);

// The n-th eight-byte item of an array, or the default one where the index is
// past the count.
void* NFS_THISCALL ItemOrDefault(void* self, unsigned index) {
    unsigned char* const array = At<unsigned char*>(self, 8);
    const unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        reinterpret_cast<const ::nfs::attrib::Array*>(array + 0x50));
    if (index < count) {
        return array + index * 8u + 0x58u;
    }
    return ::nfs::attrib::DefaultValuePtr(8u);
}

}  // namespace nfs::shape21

NFS_BIND_CODE(0x004fd710, nfs::shape21::ItemOrDefault);
NFS_DIAGNOSTIC_CODE(0x004fd710, nfs::shape21::ItemOrDefault);
NFS_BIND_CODE(0x00732ca0, nfs::shape21::ItemOrDefault);
NFS_DIAGNOSTIC_CODE(0x00732ca0, nfs::shape21::ItemOrDefault);
namespace nfs::shape22 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape22

namespace nfs::shape23 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape23

namespace nfs::attrib {

int NFS_THISCALL Sum_452440(const void* self);

// Both retail consumers of 0x66FBB0 discard the result (0x678391, 0x678995).
void NFS_THISCALL CollectionHandle::RenameJunkmanCollection(
    CollectionHandle* self, unsigned key, unsigned extraCapacity) {
    const unsigned capacity = static_cast<unsigned>(Sum_452440(self)) + extraCapacity;
    CreateOwnedCollection(self, 0x4a97ec8fu, key, capacity);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0066fbb0, nfs::attrib::CollectionHandle::RenameJunkmanCollection);
NFS_DIAGNOSTIC_CODE(0x0066fbb0, nfs::attrib::CollectionHandle::RenameJunkmanCollection);
namespace nfs::shape25 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape25

namespace nfs::shape26 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape26

namespace nfs::shape27 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape27
