#include "game/frontend/packages/package_reader.h"
#include "core/hook.h"

namespace nfs::frontend::package_reading {
// Both native entries leave ECX untouched; the two-instruction ABI boundary
// also retains wrapping 32-bit payload-end arithmetic and the full pointer.
__attribute__((naked, noipa))
unsigned char* NFS_THISCALL Chunk::PayloadEnd(Chunk*) {
    asm volatile("mov 4(%%ecx),%%eax\n\t"
                 "lea 8(%%ecx,%%eax),%%eax\n\t"
                 "ret" ::: "eax", "memory");
}
}  // namespace nfs::frontend::package_reading

NFS_BIND_CODE(0x005b2250, nfs::frontend::package_reading::Chunk::PayloadEnd);
NFS_DIAGNOSTIC_CODE(0x005b2250, nfs::frontend::package_reading::Chunk::PayloadEnd);
NFS_BIND_CODE(0x005b2260, nfs::frontend::package_reading::Chunk::PayloadEnd);
NFS_DIAGNOSTIC_CODE(0x005b2260, nfs::frontend::package_reading::Chunk::PayloadEnd);
NFS_BIND_CODE(0x005b22b0, nfs::frontend::package_reading::Chunk::FindByTag);
NFS_DIAGNOSTIC_CODE(0x005b22b0, nfs::frontend::package_reading::Chunk::FindByTag);
NFS_BIND_CODE(0x005b22f0, nfs::frontend::PackageReader::FindObjectType);
NFS_DIAGNOSTIC_CODE(0x005b22f0, nfs::frontend::PackageReader::FindObjectType);
NFS_BIND_CODE(0x005b2580, nfs::frontend::PackageReader::ApplyInstanceFlags);
NFS_DIAGNOSTIC_CODE(0x005b2580, nfs::frontend::PackageReader::ApplyInstanceFlags);
NFS_BIND_CODE(0x005b25a0, nfs::frontend::PackageReader::ApplyMessageFields);
NFS_DIAGNOSTIC_CODE(0x005b25a0, nfs::frontend::PackageReader::ApplyMessageFields);
