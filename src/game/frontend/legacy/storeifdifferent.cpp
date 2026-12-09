#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/win32/collidewatch.h"

namespace nfs::shape8 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Three arguments go on unchanged, and the two sides clean up differently: the
// original takes its own three off the stack and leaves the target's to the
// target.
template <unsigned Target>
unsigned NFS_STDCALL ForwardThreeCdecl(void* a, void* b, void* c) {
    return CodeAt<unsigned(void*, void*, void*)>(Target)(a, b, c);
}

// The field is written unless it already holds that number. The original asks
// with `fucompp` and `test ah,0x44`, which is the equality test and nothing
// else: unordered fails it too, so a NaN on either side stores. Writing it as
// `!(a == b)` keeps that. The store itself copies the four bytes as they
// arrived rather than through the stack of the coprocessor, so a signalling
// NaN stays one.
template <unsigned Field>
void NFS_THISCALL StoreIfDifferent(void* self, float value) {
    if (!(value == At<float>(self, Field))) {
        unsigned bits;
        __builtin_memcpy(&bits, &value, sizeof(bits));
        At<unsigned>(self, Field) = bits;
    }
}

}  // namespace nfs::shape8

namespace {

NFS_BIND_CODE(0x0054ea20, nfs::shape8::ForwardThreeCdecl<0x54e760u>);
NFS_DIAGNOSTIC_CODE(0x0054ea20, nfs::shape8::ForwardThreeCdecl<0x54e760u>);
NFS_BIND_CODE(0x00568ca0, nfs::shape8::StoreIfDifferent<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00568ca0, nfs::shape8::StoreIfDifferent<0xcu>);
NFS_BIND_CODE(0x00568cc0, nfs::shape8::StoreIfDifferent<0x14u>);
NFS_DIAGNOSTIC_CODE(0x00568cc0, nfs::shape8::StoreIfDifferent<0x14u>);
NFS_BIND_CODE(0x00568d30, nfs::shape8::StoreIfDifferent<0x20u>);
NFS_DIAGNOSTIC_CODE(0x00568d30, nfs::shape8::StoreIfDifferent<0x20u>);

}  // namespace
