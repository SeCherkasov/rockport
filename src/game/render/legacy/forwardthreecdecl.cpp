#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/win32/collidewatch.h"

namespace nfs::shape8 {

// Three arguments go on unchanged, and the two sides clean up differently: the
// original takes its own three off the stack and leaves the target's to the
// target.
template <unsigned Target>
unsigned NFS_STDCALL ForwardThreeCdecl(void* a, void* b, void* c) {
    return CodeAt<unsigned(void*, void*, void*)>(Target)(a, b, c);
}

}  // namespace nfs::shape8

namespace {

NFS_BIND_CODE(0x006be700, nfs::shape8::ForwardThreeCdecl<0x6d1260u>);
NFS_DIAGNOSTIC_CODE(0x006be700, nfs::shape8::ForwardThreeCdecl<0x6d1260u>);

}  // namespace
