#include "game/string/string.h"
#include "game/net/sessions/reporting_session_roster.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



// PostCopy, EA library unit 00.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00460DD0 bStrICmp and 0x00460D20 bStrCmp: cdecl, two words.
using Compare78bb00Fn = int(const char* left, const char* right);

// 0x00460C70 bStrCpy: cdecl, two words.

// The name the current profile answers (0x0056E340 on
// [0x0091CF90] + 0x134).
const char* ProfileName_78c1d0() {
    return ::nfs::frontend::SelectedIdentityStorage(
        Global<char*>(NFS_AT(bss_0091CF90)) + 0x134);
}

}  // namespace

// 0x0078C500, 124 bytes. Builds the 0x88-byte record of 0x0078C1D0 in its
// frame from a source: words +0x14 and +0x18 at +0x00/+0x04, the text at
// +0x1C copied to +0x08 and the text at +0x04 to +0x48 (bStrCpy); a name
// differing from the current profile's posts it to the queue at +0x00
// (0x0085CCB0). No lock is taken. Thiscall, `ret 0x4`.
void NFS_THISCALL PostCopy_78c500(void* self, void* source) {
    alignas(4) char record[0x88];
    At<unsigned>(record, 0x0) = At<unsigned>(source, 0x14);
    At<unsigned>(record, 0x4) = At<unsigned>(source, 0x18);
    ::nfs::str::Copy(
        record + 0x8, static_cast<const char*>(source) + 0x1c);
    ::nfs::str::Copy(
        record + 0x48, static_cast<const char*>(source) + 0x4);
    const char* const name = ProfileName_78c1d0();
    if (::nfs::Named<Compare78bb00Fn>(&::nfs::str::Compare)(record + 0x48, name) !=
        0) {
        ReportingSessionRoster::Append(At<ReportingSession*>(self, 0x0),
                                       reinterpret_cast<const ReportingPeerRecord*>(record));
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0078c500, nfs::net::PostCopy_78c500);
NFS_DIAGNOSTIC_CODE(0x0078c500, nfs::net::PostCopy_78c500);
