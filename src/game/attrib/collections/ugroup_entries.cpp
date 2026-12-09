#include "game/attrib/collections/ugroup.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {
void* NFS_THISCALL FirstEnd_5ce930(void* self) {
    return static_cast<UGroup*>(self)->FirstEnd();
}
void* NFS_THISCALL SecondEnd_5ce970(void* self) {
    return static_cast<UGroup*>(self)->SecondEnd();
}
unsigned NFS_THISCALL CountFirst_5cec10(void* self, unsigned key) {
    const volatile unsigned* incoming;
    asm volatile("leal %1,%0" : "=r"(incoming) : "m"(key) : "memory");
    return static_cast<UGroup*>(self)->CountFirst(*incoming);
}
unsigned NFS_THISCALL CountSecond_5cef70(void* self, unsigned key) {
    const volatile unsigned* incoming;
    asm volatile("leal %1,%0" : "=r"(incoming) : "m"(key) : "memory");
    return static_cast<UGroup*>(self)->CountSecond(*incoming);
}
void* NFS_THISCALL FindFirst_5cec70(void* self, unsigned key, unsigned index, unsigned bound) {
    return static_cast<UGroup*>(self)->FindFirst(key, index, bound);
}
void* NFS_THISCALL FindSecond_5cefe0(void* self, unsigned key, unsigned index, unsigned bound) {
    return static_cast<UGroup*>(self)->FindSecond(key, index, bound);
}
void* NFS_THISCALL ResolveFirst_5cedd0(void* self, unsigned key, unsigned index, unsigned bound) {
    return static_cast<UGroup*>(self)->ResolveFirst(key, index, bound);
}
void* NFS_THISCALL ResolveSecond_5cf190(void* self, unsigned key, unsigned index, unsigned bound) {
    return static_cast<UGroup*>(self)->ResolveSecond(key, index, bound);
}
void* NFS_THISCALL CopyHeader_5cea90(void* self, void* source) {
    return static_cast<UGroup*>(self)->CopyHeader(static_cast<UGroup*>(source));
}
void* NFS_THISCALL Create_5cee40(void* self, unsigned key, unsigned) {
    const volatile unsigned* incoming;
    asm volatile("leal %1,%0" : "=r"(incoming) : "m"(key) : "memory");
    return UGroup::Create(self, incoming);
}
void* NFS_THISCALL Clone_5cee90(void* self, void* source) {
    const volatile unsigned* incoming;
    asm volatile("leal %1,%0" : "=r"(incoming) : "m"(source) : "memory");
    return UGroup::Clone(self, *incoming);
}
void NFS_THISCALL SortFirst_5ceeb0(void* self) { static_cast<UGroup*>(self)->SortFirst(); }
void NFS_THISCALL SortSecond_5cf3b0(void* self) { static_cast<UGroup*>(self)->SortSecond(); }
bool NFS_STDCALL SortBoth_5cf9d0(void* self) { return static_cast<UGroup*>(self)->SortBoth(); }
void NFS_THISCALL EraseFirst_5ceef0(void* self, unsigned char* first, unsigned char* last) {
    static_cast<UGroup*>(self)->EraseFirst(reinterpret_cast<UGroupRecord*>(first), reinterpret_cast<UGroupRecord*>(last));
}
void NFS_THISCALL EraseSecond_5cf3f0(void* self, unsigned char* first, unsigned char* last) {
    const volatile unsigned* incoming;
    asm volatile("leal %1,%0" : "=r"(incoming) : "m"(first) : "memory");
    static_cast<UGroup*>(self)->EraseSecond(*incoming, reinterpret_cast<UGroupRecord*>(last));
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x005ce930, nfs::attrib::FirstEnd_5ce930);
NFS_DIAGNOSTIC_CODE(0x005ce930, nfs::attrib::FirstEnd_5ce930);
NFS_BIND_CODE(0x005ce950, nfs::attrib::FirstEnd_5ce930);
NFS_DIAGNOSTIC_CODE(0x005ce950, nfs::attrib::FirstEnd_5ce930);
NFS_BIND_CODE(0x005ce970, nfs::attrib::SecondEnd_5ce970);
NFS_DIAGNOSTIC_CODE(0x005ce970, nfs::attrib::SecondEnd_5ce970);
NFS_BIND_CODE(0x005cea90, nfs::attrib::CopyHeader_5cea90);
NFS_DIAGNOSTIC_CODE(0x005cea90, nfs::attrib::CopyHeader_5cea90);
NFS_BIND_CODE(0x005cec10, nfs::attrib::CountFirst_5cec10);
NFS_DIAGNOSTIC_CODE(0x005cec10, nfs::attrib::CountFirst_5cec10);
NFS_BIND_CODE(0x005cef70, nfs::attrib::CountSecond_5cef70);
NFS_DIAGNOSTIC_CODE(0x005cef70, nfs::attrib::CountSecond_5cef70);
NFS_BIND_CODE(0x005cec70, nfs::attrib::FindFirst_5cec70);
NFS_DIAGNOSTIC_CODE(0x005cec70, nfs::attrib::FindFirst_5cec70);
NFS_BIND_CODE(0x005cefe0, nfs::attrib::FindSecond_5cefe0);
NFS_DIAGNOSTIC_CODE(0x005cefe0, nfs::attrib::FindSecond_5cefe0);
NFS_BIND_CODE(0x005cedd0, nfs::attrib::ResolveFirst_5cedd0);
NFS_DIAGNOSTIC_CODE(0x005cedd0, nfs::attrib::ResolveFirst_5cedd0);
NFS_BIND_CODE(0x005cf190, nfs::attrib::ResolveSecond_5cf190);
NFS_DIAGNOSTIC_CODE(0x005cf190, nfs::attrib::ResolveSecond_5cf190);
NFS_BIND_CODE(0x005cee40, nfs::attrib::Create_5cee40);
NFS_DIAGNOSTIC_CODE(0x005cee40, nfs::attrib::Create_5cee40);
NFS_BIND_CODE(0x005cee90, nfs::attrib::Clone_5cee90);
NFS_DIAGNOSTIC_CODE(0x005cee90, nfs::attrib::Clone_5cee90);
NFS_BIND_CODE(0x005ceeb0, nfs::attrib::SortFirst_5ceeb0);
NFS_DIAGNOSTIC_CODE(0x005ceeb0, nfs::attrib::SortFirst_5ceeb0);
NFS_BIND_CODE(0x005cf3b0, nfs::attrib::SortSecond_5cf3b0);
NFS_DIAGNOSTIC_CODE(0x005cf3b0, nfs::attrib::SortSecond_5cf3b0);
NFS_BIND_CODE(0x005cf9d0, nfs::attrib::SortBoth_5cf9d0);
NFS_DIAGNOSTIC_CODE(0x005cf9d0, nfs::attrib::SortBoth_5cf9d0);
NFS_BIND_CODE(0x005ceef0, nfs::attrib::EraseFirst_5ceef0);
NFS_DIAGNOSTIC_CODE(0x005ceef0, nfs::attrib::EraseFirst_5ceef0);
NFS_BIND_CODE(0x005cf3f0, nfs::attrib::EraseSecond_5cf3f0);
NFS_DIAGNOSTIC_CODE(0x005cf3f0, nfs::attrib::EraseSecond_5cf3f0);
