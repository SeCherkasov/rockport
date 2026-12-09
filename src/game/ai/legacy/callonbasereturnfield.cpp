#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/win32/collidewatch.h"
#include "core/original_data/location.h"
#include "game/ai/original_data/objects.h"

namespace nfs::shape8 {

// The argument is scaled by a constant that lives in the image rather than in
// the instruction, and comes back the way a float comes back: in st(0).
template <auto Factor>
float ScaleByGlobal(float value) {
    return value * *reinterpret_cast<const float*>(Factor.Address());
}

// The work is done on a base that lies behind the object, and the answer is a
// part of the object that lies in front of it. Both distances are constants of
// the copy, and neither is a pointer read out of memory.
template <unsigned Back, unsigned Forward, unsigned Target>
void* NFS_THISCALL CallOnBaseReturnField(void* self) {
    CodeAt<void NFS_THISCALL(void*)>(Target)(
        reinterpret_cast<void*>(reinterpret_cast<unsigned>(self) - Back));
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(self) + Forward);
}

}  // namespace nfs::shape8

namespace {

NFS_BIND_CODE(0x00402b40, nfs::shape8::ScaleByGlobal<NFS_COPY_LOCATION(rdata_0089098C)>);
NFS_DIAGNOSTIC_CODE(0x00402b40, nfs::shape8::ScaleByGlobal<NFS_COPY_LOCATION(rdata_0089098C)>);
NFS_BIND_CODE(0x00442a70, nfs::shape8::CallOnBaseReturnField<0x4cu, 0xf4u, 0x442420u>);
NFS_DIAGNOSTIC_CODE(0x00442a70, nfs::shape8::CallOnBaseReturnField<0x4cu, 0xf4u, 0x442420u>);
NFS_BIND_CODE(0x00442a90, nfs::shape8::CallOnBaseReturnField<0x4cu, 0x3dcu, 0x442420u>);
NFS_DIAGNOSTIC_CODE(0x00442a90, nfs::shape8::CallOnBaseReturnField<0x4cu, 0x3dcu, 0x442420u>);
NFS_BIND_CODE(0x00442ab0, nfs::shape8::CallOnBaseReturnField<0x4cu, 0xe4u, 0x442420u>);
NFS_DIAGNOSTIC_CODE(0x00442ab0, nfs::shape8::CallOnBaseReturnField<0x4cu, 0xe4u, 0x442420u>);
NFS_BIND_CODE(0x00442ad0, nfs::shape8::CallOnBaseReturnField<0x4cu, 0xd8u, 0x442420u>);
NFS_DIAGNOSTIC_CODE(0x00442ad0, nfs::shape8::CallOnBaseReturnField<0x4cu, 0xd8u, 0x442420u>);

}  // namespace
