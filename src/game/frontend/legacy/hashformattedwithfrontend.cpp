#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::str {

unsigned HashFormatted(const char* format, ...);

}  // namespace nfs::str

namespace nfs::shape19 {

// The format string is the whole difference between the copies.
template <auto Text>
unsigned NFS_STDCALL HashFormattedWith(unsigned value) {
    return ::nfs::str::HashFormatted(reinterpret_cast<const char*>(Text.Address()), value);
}

}  // namespace nfs::shape19

namespace {

NFS_BIND_CODE(0x0057fde0, nfs::shape19::HashFormattedWith<NFS_COPY_LOCATION(rdata_008A108C)>);
NFS_DIAGNOSTIC_CODE(0x0057fde0, nfs::shape19::HashFormattedWith<NFS_COPY_LOCATION(rdata_008A108C)>);
NFS_BIND_CODE(0x0057fe00, nfs::shape19::HashFormattedWith<NFS_COPY_LOCATION(rdata_008A10A8)>);
NFS_DIAGNOSTIC_CODE(0x0057fe00, nfs::shape19::HashFormattedWith<NFS_COPY_LOCATION(rdata_008A10A8)>);
NFS_BIND_CODE(0x0057fe20, nfs::shape19::HashFormattedWith<NFS_COPY_LOCATION(rdata_008A10CC)>);
NFS_DIAGNOSTIC_CODE(0x0057fe20, nfs::shape19::HashFormattedWith<NFS_COPY_LOCATION(rdata_008A10CC)>);
NFS_BIND_CODE(0x0057fe40, nfs::shape19::HashFormattedWith<NFS_COPY_LOCATION(rdata_008A10F4)>);
NFS_DIAGNOSTIC_CODE(0x0057fe40, nfs::shape19::HashFormattedWith<NFS_COPY_LOCATION(rdata_008A10F4)>);
NFS_BIND_CODE(0x0057fe60, nfs::shape19::HashFormattedWith<NFS_COPY_LOCATION(rdata_008A111C)>);
NFS_DIAGNOSTIC_CODE(0x0057fe60, nfs::shape19::HashFormattedWith<NFS_COPY_LOCATION(rdata_008A111C)>);

}  // namespace
