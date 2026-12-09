#include "game/file/archives/chunk_entry_table.h"
#include "game/containers/partition_sort.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/message/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void NFS_THISCALL Reserve_5d7260(void* vector, unsigned count);
}  // namespace nfs::stl



namespace nfs::message {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x005D79B0 (CARP::InitResolvers in the reference map). Cdecl (), plain
// `ret`. Once only (the byte at 0x0091DD89): reserves sixteen places in the
// vector at 0x0091DDC0, pushes seven (four-character tag, resolver) pairs,
// sorts them, and sets both 0x0091DD89 and 0x0091DD88.
using ReserveFn = void NFS_THISCALL(void* vector, unsigned count);
using PushPairFn = void NFS_THISCALL(void* vector, const void* value);

void InitResolvers_5d79b0() {
    if (NFS_OBJ(bss_0091DD89) != 0) {
        return;
    }
    void* const table = reinterpret_cast<void*>(NFS_AT(bss_0091DDC0));
    ::nfs::Named<ReserveFn>(&::nfs::stl::Reserve_5d7260)(table, 0x10u);
    unsigned pair[2];
    auto push = [&pair, table](unsigned tag, unsigned resolver) {
        pair[0] = tag;
        pair[1] = resolver;
        ::nfs::CodeAt<PushPairFn>(0x005d77c0u)(table, pair);
    };
    push(0x63692020u, CodeAddress(0x005d31c0u));
    push(0x65452020u, CodeAddress(0x005d2f40u));
    push(0x65532020u, CodeAddress(0x005d2ff0u));
    push(0x65542020u, CodeAddress(0x005d3080u));
    push(0x65412020u, CodeAddress(0x005d3130u));
    push(0x73662020u, reinterpret_cast<unsigned>(&::nfs::file::ChunkEntryTable::DispatchRecords));
    push(0x656c2020u, reinterpret_cast<unsigned>(&::nfs::file::ChunkEntryTable::LoadEntries));
    unsigned char* const first = Global<unsigned char*>(NFS_AT(bss_0091DDC0, __builtin_offsetof(::nfs::copy::Bss_0091DDC0, field_04)));
    unsigned char* const last = Global<unsigned char*>(NFS_AT(bss_0091DDC0, __builtin_offsetof(::nfs::copy::Bss_0091DDC0, field_08)));
    const int ideal = static_cast<int>(last - first) >> 3;
    ::nfs::containers::PartitionSort::SortResolvers(first, last, ideal);
    NFS_OBJ(bss_0091DD89) = 1u;
    NFS_OBJ(bss_0091DD88) = 1u;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x005d79b0, nfs::message::InitResolvers_5d79b0);
NFS_DIAGNOSTIC_CODE(0x005d79b0, nfs::message::InitResolvers_5d79b0);
