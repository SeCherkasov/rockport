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

// fucompp / test ah,0x44 / jnp: store only while the two differ. The value is
// carried as its bits so that a store never rewrites the pattern.
template <unsigned Field, unsigned Flag>
void NFS_THISCALL StoreIfChanged(void* self, unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, sizeof value);
    if (!(At<float>(self, Field) == value)) {
        At<unsigned char>(self, Flag) = 1u;
        At<unsigned>(self, Field) = bits;
    }
}

// cmp [esp+8],Key / jne / ds:Global -> [+Field] |= Bit / ret 0x14
template <unsigned Key, auto Global, unsigned Field, unsigned Bit>
void NFS_STDCALL GlobalFieldOr(unsigned, unsigned key, unsigned, unsigned,
                               unsigned) {
    if (key != Key) {
        return;
    }
    At<unsigned>(*reinterpret_cast<void**>(Global.Address()), Field) |= Bit;
}

// like DerefOrSelf, and then back by Back unless the answer came out null
template <unsigned Off, unsigned Back>
void* NFS_THISCALL DerefOrSelfBack(void* self, void* other) {
    unsigned char* found =
        static_cast<unsigned char*>(At<void*>(other, Off));
    if (found == self) {
        found = static_cast<unsigned char*>(At<void*>(self, Off));
    }
    return found == nullptr ? nullptr : found + Back;
}

}  // namespace nfs::shape2

namespace {

NFS_BIND_CODE(0x0051ad20, nfs::shape2::GlobalFieldOr<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x12cu, 0x4u>);
NFS_DIAGNOSTIC_CODE(0x0051ad20, nfs::shape2::GlobalFieldOr<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x12cu, 0x4u>);
NFS_BIND_CODE(0x0051ae50, nfs::shape2::GlobalFieldOr<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x12cu, 0x20u>);
NFS_DIAGNOSTIC_CODE(0x0051ae50, nfs::shape2::GlobalFieldOr<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x12cu, 0x20u>);
NFS_BIND_CODE(0x0051aea0, nfs::shape2::GlobalFieldOr<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x12cu, 0x80u>);
NFS_DIAGNOSTIC_CODE(0x0051aea0, nfs::shape2::GlobalFieldOr<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x12cu, 0x80u>);
NFS_BIND_CODE(0x0051aef0, nfs::shape2::GlobalFieldOr<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x12cu, 0x10u>);
NFS_DIAGNOSTIC_CODE(0x0051aef0, nfs::shape2::GlobalFieldOr<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x12cu, 0x10u>);
NFS_BIND_CODE(0x005668b0, nfs::shape2::StoreIfChanged<0x10u, 0x8u>);
NFS_DIAGNOSTIC_CODE(0x005668b0, nfs::shape2::StoreIfChanged<0x10u, 0x8u>);
NFS_BIND_CODE(0x005668d0, nfs::shape2::StoreIfChanged<0xcu, 0x8u>);
NFS_DIAGNOSTIC_CODE(0x005668d0, nfs::shape2::StoreIfChanged<0xcu, 0x8u>);
NFS_BIND_CODE(0x005685c0, nfs::shape2::StoreIfChanged<0x8u, 0xcu>);
NFS_DIAGNOSTIC_CODE(0x005685c0, nfs::shape2::StoreIfChanged<0x8u, 0xcu>);
NFS_BIND_CODE(0x00568780, nfs::shape2::StoreIfChanged<0x8u, 0xcu>);
NFS_DIAGNOSTIC_CODE(0x00568780, nfs::shape2::StoreIfChanged<0x8u, 0xcu>);
NFS_BIND_CODE(0x007a7c30, nfs::shape2::DerefOrSelfBack<0x4u, 0xfffffffcu>);
NFS_DIAGNOSTIC_CODE(0x007a7c30, nfs::shape2::DerefOrSelfBack<0x4u, 0xfffffffcu>);

}  // namespace
