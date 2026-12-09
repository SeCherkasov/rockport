#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {

void* DefaultValuePtr(unsigned);
void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);

}  // namespace nfs::attrib

namespace nfs::shape18 {

// One attribute of the owner read as a word, with the system's stand-in when
// the owner does not carry it. The owner is in ecx and the original never
// writes it: it arrives from this function's own caller and goes on untouched.
template <unsigned Key>
unsigned NFS_THISCALL AttribWordOrDefault(void* owner) {
    void* value = ::nfs::attrib::GetValuePtr(owner, Key, 0);
    if (value == nullptr) {
        value = ::nfs::attrib::DefaultValuePtr(4);
    }
    return *static_cast<const unsigned*>(value);
}

}  // namespace nfs::shape18

namespace {

NFS_BIND_CODE(0x005dcea0, nfs::shape18::AttribWordOrDefault<0x6ce23062u>);
NFS_DIAGNOSTIC_CODE(0x005dcea0, nfs::shape18::AttribWordOrDefault<0x6ce23062u>);
NFS_BIND_CODE(0x005dd160, nfs::shape18::AttribWordOrDefault<0xd3657d92u>);
NFS_DIAGNOSTIC_CODE(0x005dd160, nfs::shape18::AttribWordOrDefault<0xd3657d92u>);
NFS_BIND_CODE(0x005dd180, nfs::shape18::AttribWordOrDefault<0x6dd4b98bu>);
NFS_DIAGNOSTIC_CODE(0x005dd180, nfs::shape18::AttribWordOrDefault<0x6dd4b98bu>);
NFS_BIND_CODE(0x005dd1a0, nfs::shape18::AttribWordOrDefault<0xd617fedcu>);
NFS_DIAGNOSTIC_CODE(0x005dd1a0, nfs::shape18::AttribWordOrDefault<0xd617fedcu>);

}  // namespace
