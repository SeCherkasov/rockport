#include "game/containers/word_range.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/stl/algorithms/fillrecords.h"

#include <cstdint>

namespace nfs::shape19 {

// 0x004301F0 ignores 425A80's answer, even for zero count.
void* NFS_STDCALL FillRecordsThenEnd425a80(void* dest, unsigned count,
                                          const void* value) {
    ::nfs::stl::FillRecords_425a80(dest, count, value);
    return reinterpret_cast<void*>(reinterpret_cast<std::uintptr_t>(dest) +
                                   count * 0x20u);
}

// A range is filled and its end handed back. The original passes the fill two
// arguments more than the restored one takes -- a tag pointer and a byte slot
// that nobody reads -- and computes the end from the element size, which is why
// the three spellings differ only in that size and in the callee's type.
//
// Word fills use the shared count operation; allocator/tag words are unread.
unsigned* NFS_STDCALL FillWordsThenEnd(unsigned* dest, unsigned count,
                                       const unsigned* value) {
    containers::FillWords(dest, count, value);
    return dest + count;
}

// 0x004302C0 discards the fill's end pointer and recomputes its own end,
// including when count is zero.
template <unsigned Elem, void* (*Target)(void*, unsigned, const void*)>
void* NFS_STDCALL FillRecordsThenEndPointer(void* dest, unsigned count,
                                            const void* value) {
    Target(dest, count, value);
    return reinterpret_cast<void*>(reinterpret_cast<std::uintptr_t>(dest) +
                                   count * Elem);
}

// Reached by address, the fill still takes all five arguments the original gave
// it: the two that nobody reads have not been taken away from the game's own
// bytes, only from ours.
template <unsigned Elem, unsigned Target>
void* NFS_STDCALL FillRecordsThenEndVia(void* dest, unsigned count,
                                        const void* value) {
    CodeAt<void(void*, unsigned, const void*, const void*, unsigned)>(
        Target)(dest, count, value, nullptr, 0u);
    return static_cast<unsigned char*>(dest) + count * Elem;
}

}  // namespace nfs::shape19

namespace {

NFS_BIND_CODE(0x00430220, nfs::shape19::FillWordsThenEnd);
NFS_DIAGNOSTIC_CODE(0x00430220, nfs::shape19::FillWordsThenEnd);
NFS_BIND_CODE(0x00430250, nfs::shape19::FillWordsThenEnd);
NFS_DIAGNOSTIC_CODE(0x00430250, nfs::shape19::FillWordsThenEnd);
NFS_BIND_CODE(0x00430280, nfs::shape19::FillWordsThenEnd);
NFS_DIAGNOSTIC_CODE(0x00430280, nfs::shape19::FillWordsThenEnd);
NFS_BIND_CODE(0x004302f0, nfs::shape19::FillWordsThenEnd);
NFS_DIAGNOSTIC_CODE(0x004302f0, nfs::shape19::FillWordsThenEnd);
NFS_BIND_CODE(0x00430320, nfs::shape19::FillWordsThenEnd);
NFS_DIAGNOSTIC_CODE(0x00430320, nfs::shape19::FillWordsThenEnd);
NFS_BIND_CODE(0x00430350, nfs::shape19::FillWordsThenEnd);
NFS_DIAGNOSTIC_CODE(0x00430350, nfs::shape19::FillWordsThenEnd);
NFS_BIND_CODE(0x00430380, nfs::shape19::FillWordsThenEnd);
NFS_DIAGNOSTIC_CODE(0x00430380, nfs::shape19::FillWordsThenEnd);

NFS_BIND_CODE(0x004301f0, nfs::shape19::FillRecordsThenEnd425a80);
NFS_DIAGNOSTIC_CODE(0x004301f0, nfs::shape19::FillRecordsThenEnd425a80);
NFS_BIND_CODE(0x004302c0, nfs::shape19::FillRecordsThenEndPointer<0x20u, &::nfs::stl::FillRecords_425b50>);
NFS_DIAGNOSTIC_CODE(0x004302c0, nfs::shape19::FillRecordsThenEndPointer<0x20u, &::nfs::stl::FillRecords_425b50>);
NFS_BIND_CODE(0x006f6760, nfs::shape19::FillRecordsThenEndVia<0x10u, 0x6f06e0u>);
NFS_DIAGNOSTIC_CODE(0x006f6760, nfs::shape19::FillRecordsThenEndVia<0x10u, 0x6f06e0u>);

NFS_BIND_CODE(0x0042d2a0, nfs::shape19::FillRecordsThenEndVia<0xcu, 0x0041dd00u>);
NFS_DIAGNOSTIC_CODE(0x0042d2a0, nfs::shape19::FillRecordsThenEndVia<0xcu, 0x0041dd00u>);
NFS_BIND_CODE(0x0042d300, nfs::shape19::FillRecordsThenEndVia<0xcu, 0x0041dda0u>);
NFS_DIAGNOSTIC_CODE(0x0042d300, nfs::shape19::FillRecordsThenEndVia<0xcu, 0x0041dda0u>);
NFS_BIND_CODE(0x006e28c0, nfs::shape19::FillRecordsThenEndVia<0xcu, 0x006dd990u>);
NFS_DIAGNOSTIC_CODE(0x006e28c0, nfs::shape19::FillRecordsThenEndVia<0xcu, 0x006dd990u>);

}  // namespace
