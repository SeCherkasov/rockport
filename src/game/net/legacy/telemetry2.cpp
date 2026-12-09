#include "game/string/string.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



// One more setter of the reporting object beside net/telemetry.cpp
// (SetIfChanged_791500, SetFlagAndReport): a text field this time.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The first 0x70 bytes of the reporting object, which 0x0078CEA0 takes by
// value (`rep movsd` of 0x1C words in the original).
struct Snapshot791640 {
    unsigned words[0x1c];
};
static_assert(sizeof(Snapshot791640) == 0x70, "the snapshot is 0x70 bytes");

}  // namespace

// 0x00460D20 bStrCmp and 0x00460C70 bStrCpy, cdecl, two words.
using Compare791640Fn = int(const char* left, const char* right);
// 0x0078C730, cdecl, no words: the stats singleton.
using Sink791640Fn = void*();
// 0x0078CEA0 PublishRecordLine, thiscall, `ret 0x74`: the snapshot by value
// and the word at +0x70.
using Report791640Fn = int NFS_THISCALL(void* sink, Snapshot791640 snapshot,
                                        unsigned tag);

// 0x00791640, 70 bytes. When the text at +0x4C differs from `text`
// (0x00460D20) it is copied in (0x00460C70) and the object reported: the
// word at +0x70 and a copy of the first 0x70 bytes go to the singleton
// (0x0078C730) through 0x0078CEA0. Thiscall, `ret 0x4`; the caller reads
// nothing back.
void NFS_THISCALL SetTextAndReport_791640(void* self, const char* text) {
    char* const field = static_cast<char*>(self) + 0x4c;
    if (::nfs::Named<Compare791640Fn>(&::nfs::str::Compare)(field, text) == 0) {
        return;
    }
    ::nfs::str::Copy(field, text);
    const unsigned tag = At<unsigned>(self, 0x70);
    const Snapshot791640 snapshot =
        *reinterpret_cast<const Snapshot791640*>(self);
    void* const sink = ::nfs::Named<Sink791640Fn>(&::nfs::frontend::SingletonAt9b4c08)();
    ::nfs::CodeAt<Report791640Fn>(0x0078cea0u)(sink, snapshot, tag);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00791640, nfs::net::SetTextAndReport_791640);
NFS_DIAGNOSTIC_CODE(0x00791640, nfs::net::SetTextAndReport_791640);
