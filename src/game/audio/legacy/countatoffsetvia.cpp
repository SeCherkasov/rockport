#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape19 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

template <unsigned Field, unsigned Extra, unsigned Target>
unsigned NFS_THISCALL CountAtOffsetVia(void* self) {
    return CodeAt<unsigned NFS_THISCALL(void*)>(Target)(
        At<unsigned char*>(self, Field) + Extra);
}

}  // namespace nfs::shape19

namespace {

NFS_BIND_CODE(0x006ff7a0, nfs::shape19::CountAtOffsetVia<0x2cu, 0x4u, 0x4bac70u>);
NFS_DIAGNOSTIC_CODE(0x006ff7a0, nfs::shape19::CountAtOffsetVia<0x2cu, 0x4u, 0x4bac70u>);
NFS_BIND_CODE(0x006ff7f0, nfs::shape19::CountAtOffsetVia<0x2cu, 0x4u, 0x4b2580u>);
NFS_DIAGNOSTIC_CODE(0x006ff7f0, nfs::shape19::CountAtOffsetVia<0x2cu, 0x4u, 0x4b2580u>);

}  // namespace
