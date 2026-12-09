#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// Предикаты над одним float-полем: сравнение с константой из .rdata и 1 или 0
// во всём eax. Двенадцать штук на разные классы и смещения.
//
// Различаются они маской после fnstsw. `test ah,0x41` берёт C3 и C0 — переход
// состоится при равенстве, при «меньше» и при несравнимости, то есть единица
// остаётся только для строгого «больше». `test ah,0x01` берёт один C0 —
// переход только при «меньше» и при несравнимости, значит единица включает и
// равенство. NaN в обоих случаях даёт ноль, как и написано.

template <unsigned Offset, auto Constant>
unsigned NFS_THISCALL GreaterThanConstant(void* self) {
    return At<float>(self, Offset) > *reinterpret_cast<const float*>(Constant.Address())
               ? 1u
               : 0u;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006a0560, nfs::car::GreaterThanConstant<0x130u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x006a0560, nfs::car::GreaterThanConstant<0x130u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x006a04e0, nfs::car::GreaterThanConstant<0x88u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x006a04e0, nfs::car::GreaterThanConstant<0x88u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x006a2c20, nfs::car::GreaterThanConstant<0x68u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x006a2c20, nfs::car::GreaterThanConstant<0x68u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x006a1230, nfs::car::GreaterThanConstant<0x70u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x006a1230, nfs::car::GreaterThanConstant<0x70u, NFS_COPY_LOCATION(sharedFloatZero)>);
