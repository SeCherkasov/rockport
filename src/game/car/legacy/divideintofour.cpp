#include "core/hook.h"
#include "core/original.h"

// DivideIntoFour, zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
}  // namespace


}  // namespace nfs::car

namespace nfs::car {
// Четыре подчинённых объекта подряд, у каждого одно поле делится на другое:
// +0xD0 получает частное аргумента и +0xC4. Делитель не проверяется — деление
// на ноль здесь даёт бесконечность и идёт дальше, ровно как в оригинале.
template <unsigned Base>
void NFS_THISCALL DivideIntoFour(void* self, float value) {
    for (unsigned i = 0; i < 4; ++i) {
        void* const target = At<void*>(self, Base + i * 4);
        At<float>(target, 0xd0) = value / At<float>(target, 0xc4);
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00690a10, nfs::car::DivideIntoFour<0xa8u>);
NFS_DIAGNOSTIC_CODE(0x00690a10, nfs::car::DivideIntoFour<0xa8u>);
NFS_BIND_CODE(0x0068fb90, nfs::car::DivideIntoFour<0xb0u>);
NFS_DIAGNOSTIC_CODE(0x0068fb90, nfs::car::DivideIntoFour<0xb0u>);
