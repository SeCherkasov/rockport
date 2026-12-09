#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape9 {

// The two arguments added, and taken off the stack here.
inline unsigned NFS_STDCALL AddTwo(unsigned a, unsigned b) {
    return a + b;
}

// The two arguments exclusive-ored.
inline unsigned NFS_STDCALL XorTwo(unsigned a, unsigned b) {
    return a ^ b;
}

// The two arguments multiplied, and taken off the stack here.
inline unsigned NFS_STDCALL MulTwo(unsigned a, unsigned b) {
    return a * b;
}

}  // namespace nfs::shape9

namespace {

NFS_BIND_CODE(0x005784c0, nfs::shape9::MulTwo);
NFS_DIAGNOSTIC_CODE(0x005784c0, nfs::shape9::MulTwo);
NFS_BIND_CODE(0x00656a80, nfs::shape9::AddTwo);
NFS_DIAGNOSTIC_CODE(0x00656a80, nfs::shape9::AddTwo);
NFS_BIND_CODE(0x006570a0, nfs::shape9::AddTwo);
NFS_DIAGNOSTIC_CODE(0x006570a0, nfs::shape9::AddTwo);
NFS_BIND_CODE(0x006ccb50, nfs::shape9::MulTwo);
NFS_DIAGNOSTIC_CODE(0x006ccb50, nfs::shape9::MulTwo);
NFS_BIND_CODE(0x006cd1e0, nfs::shape9::XorTwo);
NFS_DIAGNOSTIC_CODE(0x006cd1e0, nfs::shape9::XorTwo);
NFS_BIND_CODE(0x006cd800, nfs::shape9::XorTwo);
NFS_DIAGNOSTIC_CODE(0x006cd800, nfs::shape9::XorTwo);
NFS_BIND_CODE(0x006ce1c0, nfs::shape9::AddTwo);
NFS_DIAGNOSTIC_CODE(0x006ce1c0, nfs::shape9::AddTwo);
NFS_BIND_CODE(0x007a7fa0, nfs::shape9::MulTwo);
NFS_DIAGNOSTIC_CODE(0x007a7fa0, nfs::shape9::MulTwo);
NFS_BIND_CODE(0x007a85e0, nfs::shape9::XorTwo);
NFS_DIAGNOSTIC_CODE(0x007a85e0, nfs::shape9::XorTwo);

}  // namespace
