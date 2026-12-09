#include "game/containers/packed_group_image.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::containers {
namespace {
__attribute__((noipa, force_align_arg_pointer))
unsigned NFS_THISCALL MeasurePackedGroupEntry(attrib::UGroup* source) {
    return PackedGroupImage::Measure(source);
}
extern "C" __attribute__((noipa, force_align_arg_pointer))
unsigned PackedGroupLayoutIncoming(attrib::UGroup* source,
                                   volatile PackedGroupLayoutArguments* arguments) {
    return PackedGroupImage::PackIncoming(source, arguments);
}
__attribute__((naked, noipa))
unsigned NFS_THISCALL PackGroupEntry(attrib::UGroup*, void*, unsigned*, unsigned*, PackedGroupPlanePolicy*) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "addl $8, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -8\n\t"
                 "ret $16"
                 : : "i"(&PackedGroupLayoutIncoming)
                 : "eax", "ecx", "edx", "memory");
}
}  // namespace
}  // namespace nfs::containers

NFS_BIND_CODE(0x005d2020, nfs::containers::MeasurePackedGroupEntry);
NFS_DIAGNOSTIC_CODE(0x005d2020, nfs::containers::MeasurePackedGroupEntry);
NFS_BIND_CODE(0x005d2050, nfs::containers::PackGroupEntry);
NFS_DIAGNOSTIC_CODE(0x005d2050, nfs::containers::PackGroupEntry);
NFS_BIND_CODE(0x005cf6b0, nfs::containers::PackedGroupImage::MeasureTree);
NFS_DIAGNOSTIC_CODE(0x005cf6b0, nfs::containers::PackedGroupImage::MeasureTree);
NFS_BIND_CODE(0x005cf760, nfs::containers::PackedGroupImage::FlattenTree);
NFS_DIAGNOSTIC_CODE(0x005cf760, nfs::containers::PackedGroupImage::FlattenTree);
NFS_BIND_CODE(0x005cf8b0, nfs::containers::PackedGroupImage::PackTreePlane);
NFS_DIAGNOSTIC_CODE(0x005cf8b0, nfs::containers::PackedGroupImage::PackTreePlane);
