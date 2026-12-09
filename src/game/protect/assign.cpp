#include "core/hook.h"
#include "core/original.h"

// 0x005AC8F0 and six copies: the word at +0x04 of a protected value assigned
// from one of two sources. Kind 2 stores the third argument as it stands;
// kind 1 puts the second through the mixing pair the copy carries, whose two
// arguments are the same word; any other kind leaves the value alone. The
// object comes back either way.
//
// The mixer is reached by its address, and all seven of them are ours already
// -- protect/ops.cpp restored them as `Apply` and `ApplyHooked`. The call
// wants what stands at the address, which is exactly our replacement;
// `OriginalAt` would mean the opposite and is not used here.

namespace nfs::protect {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

template <unsigned Mix>
void* NFS_THISCALL AssignValue(void* self, unsigned kind, unsigned source,
                               unsigned plain) {
    if (kind == 2u) {
        At<unsigned>(self, 0x4) = plain;
        return self;
    }
    if (kind == 1u) {
        using MixFn = unsigned(unsigned, unsigned);
        At<unsigned>(self, 0x4) = CodeAddress<MixFn*>(Mix)(source, source);
    }
    return self;
}

}  // namespace nfs::protect

NFS_BIND_CODE(0x005ac8f0, nfs::protect::AssignValue<0x005ac760u>);
NFS_DIAGNOSTIC_CODE(0x005ac8f0, nfs::protect::AssignValue<0x005ac760u>);
NFS_BIND_CODE(0x005f9f70, nfs::protect::AssignValue<0x005f8e30u>);
NFS_DIAGNOSTIC_CODE(0x005f9f70, nfs::protect::AssignValue<0x005f8e30u>);
NFS_BIND_CODE(0x006668c0, nfs::protect::AssignValue<0x006662b0u>);
NFS_DIAGNOSTIC_CODE(0x006668c0, nfs::protect::AssignValue<0x006662b0u>);
NFS_BIND_CODE(0x00666900, nfs::protect::AssignValue<0x00666320u>);
NFS_DIAGNOSTIC_CODE(0x00666900, nfs::protect::AssignValue<0x00666320u>);
NFS_BIND_CODE(0x006e6790, nfs::protect::AssignValue<0x006e6230u>);
NFS_DIAGNOSTIC_CODE(0x006e6790, nfs::protect::AssignValue<0x006e6230u>);
NFS_BIND_CODE(0x006e6830, nfs::protect::AssignValue<0x006e6310u>);
NFS_DIAGNOSTIC_CODE(0x006e6830, nfs::protect::AssignValue<0x006e6310u>);
NFS_BIND_CODE(0x007c35c0, nfs::protect::AssignValue<0x007c3430u>);
NFS_DIAGNOSTIC_CODE(0x007c35c0, nfs::protect::AssignValue<0x007c3430u>);
