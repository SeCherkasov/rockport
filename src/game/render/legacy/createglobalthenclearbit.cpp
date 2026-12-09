#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/render/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned size, unsigned count, const char* name, unsigned flags);
}  // namespace nfs::memory



namespace nfs::shape21 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape21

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

// A global made once and one bit cleared in its word at +0x14.
template <unsigned Size, unsigned Align, auto Tag, auto Slot>
void CreateGlobalThenClearBit() {
    void* const object =
        ::nfs::Named<void*(unsigned, unsigned, const char*, unsigned)>(&::nfs::memory::OpenNamedPool_4662e0)(
            Size, Align, reinterpret_cast<const char*>(Tag.Address()), 0u);
    *reinterpret_cast<void**>(Slot.Address()) = object;
    At<unsigned>(object, 0x14) &= 0xfffffffdu;
}

}  // namespace nfs::shape23

NFS_BIND_CODE(0x006bea60,
    nfs::shape23::CreateGlobalThenClearBit<
        0x604u, 0x20u, NFS_COPY_LOCATION(rdata_008AE854), NFS_COPY_LOCATION(bss_00982AC0)>);
NFS_DIAGNOSTIC_CODE(0x006bea60,
    nfs::shape23::CreateGlobalThenClearBit<
        0x604u, 0x20u, NFS_COPY_LOCATION(rdata_008AE854), NFS_COPY_LOCATION(bss_00982AC0)>);
namespace nfs::shape24 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape24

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
