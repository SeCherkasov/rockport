#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"

namespace nfs::shape2 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// [ecx+Table+index*4] -> fld [+Off] / fcomp ds:Global / one when greater
template <unsigned Table, unsigned Off, auto Global>
unsigned NFS_THISCALL TableGreaterThanGlobal(void* self, unsigned index) {
    void* object = At<void*>(self, Table + index * 4u);
    return At<float>(object, Off) > *reinterpret_cast<const float*>(Global.Address()) ? 1u
                                                                           : 0u;
}

// three words from [[ecx+Deep]] + Off; the last one stays in eax
template <unsigned Deep, unsigned Off>
unsigned NFS_THISCALL CopyThreeDeep(void* self, void* out) {
    void* object = *reinterpret_cast<void**>(At<void*>(self, Deep));
    At<unsigned>(out, 0) = At<unsigned>(object, Off);
    At<unsigned>(out, 4) = At<unsigned>(object, Off + 4u);
    unsigned last = At<unsigned>(object, Off + 8u);
    At<unsigned>(out, 8) = last;
    return last;
}

// one bit on or off in a byte behind two pointers; both arms leave it in eax
template <unsigned Deep, unsigned Off, unsigned Bit>
void* NFS_THISCALL DeepSetOrClearBit(void* self, unsigned on) {
    void* object = *reinterpret_cast<void**>(At<void*>(self, Deep));
    unsigned char& slot = At<unsigned char>(object, Off);
    slot = static_cast<unsigned char>((on & 0xffu) != 0 ? slot | Bit
                                                        : slot & ~Bit);
    return object;
}

// fld of a constant; the argument is taken off the stack and never read
template <auto Global>
float NFS_STDCALL ConstFloat(unsigned) {
    return *reinterpret_cast<const float*>(Global.Address());
}

// setne on a whole word: only al carries the answer
template <unsigned Off>
bool NFS_THISCALL FieldIsSet(void* self) {
    return At<unsigned>(self, Off) != 0;
}

}  // namespace nfs::shape2

namespace {

NFS_BIND_CODE(0x00669f20, nfs::shape2::FieldIsSet<0x50u>);
NFS_DIAGNOSTIC_CODE(0x00669f20, nfs::shape2::FieldIsSet<0x50u>);
NFS_BIND_CODE(0x00670ff0, nfs::shape2::DeepSetOrClearBit<0x28u, 0x1cu, 0x80u>);
NFS_DIAGNOSTIC_CODE(0x00670ff0, nfs::shape2::DeepSetOrClearBit<0x28u, 0x1cu, 0x80u>);
NFS_BIND_CODE(0x00671220, nfs::shape2::CopyThreeDeep<0x30u, 0x70u>);
NFS_DIAGNOSTIC_CODE(0x00671220, nfs::shape2::CopyThreeDeep<0x30u, 0x70u>);
NFS_BIND_CODE(0x00671240, nfs::shape2::CopyThreeDeep<0x30u, 0x80u>);
NFS_DIAGNOSTIC_CODE(0x00671240, nfs::shape2::CopyThreeDeep<0x30u, 0x80u>);
NFS_BIND_CODE(0x00671270, nfs::shape2::CopyThreeDeep<0x30u, 0x90u>);
NFS_DIAGNOSTIC_CODE(0x00671270, nfs::shape2::CopyThreeDeep<0x30u, 0x90u>);
NFS_BIND_CODE(0x006981f0, nfs::shape2::DeepSetOrClearBit<0x28u, 0x1du, 0x1u>);
NFS_DIAGNOSTIC_CODE(0x006981f0, nfs::shape2::DeepSetOrClearBit<0x28u, 0x1du, 0x1u>);
NFS_BIND_CODE(0x006a1ec0, nfs::shape2::ConstFloat<NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x006a1ec0, nfs::shape2::ConstFloat<NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x006a9650, nfs::shape2::TableGreaterThanGlobal<0x168u, 0x78u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x006a9650, nfs::shape2::TableGreaterThanGlobal<0x168u, 0x78u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x006ab080, nfs::shape2::ConstFloat<NFS_COPY_LOCATION(sharedUnitAndBaseInterface)>);
NFS_DIAGNOSTIC_CODE(0x006ab080, nfs::shape2::ConstFloat<NFS_COPY_LOCATION(sharedUnitAndBaseInterface)>);
NFS_BIND_CODE(0x006ab1d0, nfs::shape2::TableGreaterThanGlobal<0xb0u, 0x78u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x006ab1d0, nfs::shape2::TableGreaterThanGlobal<0xb0u, 0x78u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x006ac360, nfs::shape2::TableGreaterThanGlobal<0xe0u, 0x78u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x006ac360, nfs::shape2::TableGreaterThanGlobal<0xe0u, 0x78u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x006ad2d0, nfs::shape2::ConstFloat<NFS_COPY_LOCATION(sharedUnitAndBaseInterface)>);
NFS_DIAGNOSTIC_CODE(0x006ad2d0, nfs::shape2::ConstFloat<NFS_COPY_LOCATION(sharedUnitAndBaseInterface)>);
NFS_BIND_CODE(0x006ad420, nfs::shape2::TableGreaterThanGlobal<0xa8u, 0x78u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x006ad420, nfs::shape2::TableGreaterThanGlobal<0xa8u, 0x78u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x006ad4a0, nfs::shape2::ConstFloat<NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x006ad4a0, nfs::shape2::ConstFloat<NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x006ae260, nfs::shape2::ConstFloat<NFS_COPY_LOCATION(sharedGeneralHalf)>);
NFS_DIAGNOSTIC_CODE(0x006ae260, nfs::shape2::ConstFloat<NFS_COPY_LOCATION(sharedGeneralHalf)>);
NFS_BIND_CODE(0x006ae3b0, nfs::shape2::TableGreaterThanGlobal<0x134u, 0x78u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x006ae3b0, nfs::shape2::TableGreaterThanGlobal<0x134u, 0x78u, NFS_COPY_LOCATION(sharedFloatZero)>);

}  // namespace
