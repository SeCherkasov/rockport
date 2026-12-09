#include "game/net/containers/filtered_list.h"
#include "core/field.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/sessions/channel_classification.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::net {
}  // namespace nfs::net
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



// Bodies of EA library unit 00 that have no file of their own yet.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The first 0x70 bytes of a reporting object, which 0x0078CEA0 takes by
// value (`rep movsd` of 0x1C words, `ret 0x74` with the trailing word).
struct Snapshot791540 {
    unsigned words[28];
};
static_assert(sizeof(Snapshot791540) == 0x70, "snapshot is 0x70 bytes");

}  // namespace

// 0x00791540, 70 bytes. Renames the object: when `name` differs from the
// name at +0x28 (bStrCmp 0x00460D20) it is copied in (bStrCpy 0x00460C70)
// and the first 0x70 bytes plus the word +0x70 are reported to the sink
// (0x0078C730, no words; 0x0078CEA0, thiscall, `ret 0x74`, the record by
// value copied after the rename). Thiscall, `ret 0x4`.
using Compare791540Fn = int(const char* left, const char* right);
using Copy791540Fn = char*(char* destination, const char* source);
using Sink791540Fn = void*();
using Report791540Fn = int NFS_THISCALL(void* self, Snapshot791540 record,
                                        unsigned trailing);

void NFS_THISCALL Rename_791540(void* self, const char* name) {
    char* const field = &At<char>(self, 0x28);
    if (::nfs::Named<Compare791540Fn>(&::nfs::str::Compare)(field, name) == 0) {
        return;
    }
    CodeAt<Copy791540Fn>(0x00460c70u)(field, name);
    const unsigned trailing = At<unsigned>(self, 0x70);
    void* const sink = ::nfs::Named<Sink791540Fn>(&::nfs::frontend::SingletonAt9b4c08)();
    ::nfs::CodeAt<Report791540Fn>(0x0078cea0u)(
        sink, *static_cast<const Snapshot791540*>(self), trailing);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007935B0, 99 bytes. Picks a table entry by the class of the first two
// arguments (0x0078B8C0, cdecl, two words) at this+index*4-0x10, then the
// element named by the third argument in it (0x0083E3B0, cdecl, two words;
// the third argument is pushed first at 0x007935BA and is the element
// call's second word). With the second argument equal to 1 a found element
// is kept only when its name at +0xC equals the one of the player record
// (*0x0091CF90 + 0x134, 0x0056E340) by bStrCmp. Thiscall, `ret 0xc`.
using Compare7935b0Fn = int(const char* left, const char* right);

void* NFS_THISCALL Find_7935b0(void* self, int first, int second,
                               int index) {
    const int kind =
        ::nfs::net::ClassifySessionChannel(first, second);
    void* const table = At<void*>(
        self, static_cast<unsigned>(kind) * 4u - 0x10u);
    void* const found =
        ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(table), index);
    if (second != 1) {
        return found;
    }
    if (found == nullptr) {
        return nullptr;
    }
    unsigned char* const record =
        Global<unsigned char*>(NFS_AT(bss_0091CF90)) + 0x134;
    const char* const name =
        ::nfs::frontend::SelectedIdentityStorage(record);
    if (::nfs::Named<Compare7935b0Fn>(&::nfs::str::Compare)(
            static_cast<const char*>(found) + 0xc, name) != 0) {
        return nullptr;
    }
    return found;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00791540, nfs::frontend::Rename_791540);
NFS_DIAGNOSTIC_CODE(0x00791540, nfs::frontend::Rename_791540);
NFS_BIND_CODE(0x007935b0, nfs::frontend::Find_7935b0);
NFS_DIAGNOSTIC_CODE(0x007935b0, nfs::frontend::Find_7935b0);
