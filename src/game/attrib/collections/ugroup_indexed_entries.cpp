#include "game/attrib/collections/ugroup.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {
__attribute__((noipa, force_align_arg_pointer))
UGroupRecord* NFS_THISCALL LocateFirstIndexed_5d1f50(UGroup* self, unsigned key, unsigned index) {
    return self->LocateFirstIndexed(key, index);
}
__attribute__((noipa, force_align_arg_pointer))
UGroupRecord* NFS_THISCALL LocateSecondIndexed_5d1f70(UGroup* self, unsigned key, unsigned index) {
    return self->LocateSecondIndexed(key, index);
}
__attribute__((noipa, force_align_arg_pointer))
unsigned NFS_THISCALL FirstUnusedAscending_5d2130(UGroup* self, unsigned key) {
    return self->FirstUnusedIndex(key, UGroupIndexDirection::Ascending);
}
__attribute__((noipa, force_align_arg_pointer))
unsigned NFS_THISCALL FirstUnusedDescending_5d2180(UGroup* self, unsigned key) {
    return self->FirstUnusedIndex(key, UGroupIndexDirection::Descending);
}
__attribute__((noipa, force_align_arg_pointer))
unsigned NFS_THISCALL SecondUnusedAscending_5d23c0(UGroup* self, unsigned key) {
    return self->SecondUnusedIndex(key, UGroupIndexDirection::Ascending);
}
__attribute__((noipa, force_align_arg_pointer))
unsigned NFS_THISCALL SecondUnusedDescending_5d2420(UGroup* self, unsigned key) {
    return self->SecondUnusedIndex(key, UGroupIndexDirection::Descending);
}
__attribute__((noipa, force_align_arg_pointer))
UGroupRecord* NFS_THISCALL ResolveFirstIndexed_5d21d0(UGroup* self, unsigned key, unsigned index) {
    return self->ResolveFirstIndexed(key, index);
}
__attribute__((noipa, force_align_arg_pointer))
UGroupRecord* NFS_THISCALL ResolveSecondIndexed_5d2480(UGroup* self, unsigned key, unsigned index) {
    return self->ResolveSecondIndexed(key, index);
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x005d1f50, nfs::attrib::LocateFirstIndexed_5d1f50);
NFS_DIAGNOSTIC_CODE(0x005d1f50, nfs::attrib::LocateFirstIndexed_5d1f50);
NFS_BIND_CODE(0x005d1f70, nfs::attrib::LocateSecondIndexed_5d1f70);
NFS_DIAGNOSTIC_CODE(0x005d1f70, nfs::attrib::LocateSecondIndexed_5d1f70);
NFS_BIND_CODE(0x005d2130, nfs::attrib::FirstUnusedAscending_5d2130);
NFS_DIAGNOSTIC_CODE(0x005d2130, nfs::attrib::FirstUnusedAscending_5d2130);
NFS_BIND_CODE(0x005d2180, nfs::attrib::FirstUnusedDescending_5d2180);
NFS_DIAGNOSTIC_CODE(0x005d2180, nfs::attrib::FirstUnusedDescending_5d2180);
NFS_BIND_CODE(0x005d23c0, nfs::attrib::SecondUnusedAscending_5d23c0);
NFS_DIAGNOSTIC_CODE(0x005d23c0, nfs::attrib::SecondUnusedAscending_5d23c0);
NFS_BIND_CODE(0x005d2420, nfs::attrib::SecondUnusedDescending_5d2420);
NFS_DIAGNOSTIC_CODE(0x005d2420, nfs::attrib::SecondUnusedDescending_5d2420);
NFS_BIND_CODE(0x005d21d0, nfs::attrib::ResolveFirstIndexed_5d21d0);
NFS_DIAGNOSTIC_CODE(0x005d21d0, nfs::attrib::ResolveFirstIndexed_5d21d0);
NFS_BIND_CODE(0x005d2480, nfs::attrib::ResolveSecondIndexed_5d2480);
NFS_DIAGNOSTIC_CODE(0x005d2480, nfs::attrib::ResolveSecondIndexed_5d2480);
