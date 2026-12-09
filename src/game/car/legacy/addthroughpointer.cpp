#include "core/hook.h"
#include "core/original.h"

// AddThroughPointer, zPhysics.obj.

namespace nfs::car {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
}  // namespace


}  // namespace nfs::car

namespace nfs::car {

// Прибавление к полю объекта, до которого два разыменования: в поле Field
// лежит указатель, по нему — ещё один, и уже у того правится поле At.
template <unsigned Field, unsigned Inner>
void NFS_THISCALL AddThroughPointer(void* self, float value) {
    void* const target = *static_cast<void**>(At<void*>(self, Field));
    At<float>(target, Inner) += value;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006712c0, nfs::car::AddThroughPointer<0x30u, 0x10u>);
NFS_DIAGNOSTIC_CODE(0x006712c0, nfs::car::AddThroughPointer<0x30u, 0x10u>);
NFS_BIND_CODE(0x006712e0, nfs::car::AddThroughPointer<0x30u, 0x14u>);
NFS_DIAGNOSTIC_CODE(0x006712e0, nfs::car::AddThroughPointer<0x30u, 0x14u>);
NFS_BIND_CODE(0x00671300, nfs::car::AddThroughPointer<0x30u, 0x18u>);
NFS_DIAGNOSTIC_CODE(0x00671300, nfs::car::AddThroughPointer<0x30u, 0x18u>);
NFS_BIND_CODE(0x006b6480, nfs::car::AddThroughPointer<0x18u, 0x10u>);
NFS_DIAGNOSTIC_CODE(0x006b6480, nfs::car::AddThroughPointer<0x18u, 0x10u>);
NFS_BIND_CODE(0x006b64a0, nfs::car::AddThroughPointer<0x18u, 0x14u>);
NFS_DIAGNOSTIC_CODE(0x006b64a0, nfs::car::AddThroughPointer<0x18u, 0x14u>);
NFS_BIND_CODE(0x006b64c0, nfs::car::AddThroughPointer<0x18u, 0x18u>);
NFS_DIAGNOSTIC_CODE(0x006b64c0, nfs::car::AddThroughPointer<0x18u, 0x18u>);
