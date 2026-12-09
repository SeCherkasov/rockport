#include "game/string/string.h"
#include "game/net/link/reporting_runtime.h"
#include "game/net/sessions/reporting_session.h"
#include "game/net/rooms/lobbycore.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void* FieldForTag_840c60(void* self, unsigned tag);
}  // namespace nfs::net
namespace nfs::sweep13 {
void* GetSingleton_796d30();
}  // namespace nfs::sweep13
namespace nfs::sweep49 {
}  // namespace nfs::sweep49



// SendToEntry, SendToRecord, EA library unit 01.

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

// A thiscall body with no stack words and a bare `ret`.
using Plain7906b0Fn = void NFS_THISCALL(void* self);
// KERNEL32 InterlockedIncrement / InterlockedDecrement import slots.
using Interlocked7906b0Fn = long NFS_STDCALL(long* counter);
// 0x00460C70 bStrCpy: cdecl, two words.

}  // namespace
// 0x00794F80: cdecl, no words -- the lobby singleton at 0x009B57D8.

// 0x00840C60: cdecl, two words -- the channel's record of a tag, or null.
using Record796520Fn = void*(void* channel, unsigned tag);

// 0x00796D30: cdecl, no words -- the connection singleton (made on first
// use).
using Connection798790Fn = void*();

// One side of a two-party message: two words, a 0x40-byte address block
// and a 0x40-byte name.
using Party79a4a0 = ReportingPeerRecord;
static_assert(sizeof(Party79a4a0) == 0x88, "two parties fill 0x110");

// The shared tail of 0x0079A4A0 and 0x0079A5C0: our own side from the
// lobby channel's 'self' record (+0x20, +0x220, +0x1E0 block, +0x08 name;
// a null record without a channel), then 'type' 1 on the channel
// (0x0085CF40) and both parties sent with the kind (0x0085CC30), and the
// lock dropped.
[[gnu::always_inline]] inline void SendParties_79a4a0(
    void* self, Party79a4a0* parties, int kind) {
    ::nfs::Named<Connection798790Fn>(&::nfs::sweep13::GetSingleton_796d30)();
    char* record = nullptr;
    if (At<void*>(::nfs::net::LobbyCore::Global(), 0x38) !=
        nullptr) {
        record = static_cast<char*>(::nfs::Named<Record796520Fn>(&::nfs::net::FieldForTag_840c60)(
            At<void*>(::nfs::net::LobbyCore::Global(), 0x38),
            0x73656c66u));
    }
    parties[1].first = At<int>(record, 0x20);
    parties[1].second = At<int>(record, 0x220);
    ::nfs::CopyWords(parties[1].block, record + 0x1e0, 0x10u);
    ::nfs::str::Copy(parties[1].name,
                                             record + 0x08);
    ReportingSession::SetProperty(static_cast<ReportingSession*>(At<void*>(self, 0)),
                                 0x74797065u, 1, 0, nullptr);
    ReportingSession::OpenPaired(static_cast<ReportingSession*>(At<void*>(self, 0x0)),
                                 parties, 2, static_cast<unsigned>(kind));
    ::nfs::platform::InterlockedDecrement(
        reinterpret_cast<long*>(NFS_AT(bss_009B42D4)));
    ::nfs::thread::SystemMutex::Unlock(
        reinterpret_cast<void*>(NFS_AT(bss_009B42B8)));
}

// 0x0079A4A0, 278 bytes. Under the lock 0x009B42B8 / counter 0x009B42D4
// announces the object (0x00798BC0), fills the far party from the given
// record the way our own side is filled (+0x20, +0x220, +0x1E0 block, +0x08
// name) and sends both with the kind given second. The third word is not
// read. Thiscall, `ret 0xc`.
void NFS_THISCALL SendToRecord_79a4a0(void* self, char* record, int kind,
                                      int /*unused*/) {
    ::nfs::thread::SystemMutex::Lock(
        reinterpret_cast<void*>(NFS_AT(bss_009B42B8)));
    ::nfs::platform::InterlockedIncrement(
        reinterpret_cast<long*>(NFS_AT(bss_009B42D4)));
    ReportingRuntime::Announce(static_cast<ReportingRuntimePrefix*>(self));
    Party79a4a0 parties[2];
    parties[0].first = At<int>(record, 0x20);
    parties[0].second = At<int>(record, 0x220);
    ::nfs::CopyWords(parties[0].block, record + 0x1e0, 0x10u);
    ::nfs::str::Copy(parties[0].name,
                                             record + 0x08);
    SendParties_79a4a0(self, parties, kind);
}

// 0x0079A5C0, 272 bytes. The same as 0x0079A4A0 for a far party given as
// a lobby entry: +0x14 and +0x18 are its words, +0x1C its address text and
// +0x04 its name (bStrCpy each). The third and fourth words are not read.
// Thiscall, `ret 0x10`.
void NFS_THISCALL SendToEntry_79a5c0(void* self, char* entry, int kind,
                                     int /*unused*/, int /*unused*/) {
    ::nfs::thread::SystemMutex::Lock(
        reinterpret_cast<void*>(NFS_AT(bss_009B42B8)));
    ::nfs::platform::InterlockedIncrement(
        reinterpret_cast<long*>(NFS_AT(bss_009B42D4)));
    ReportingRuntime::Announce(static_cast<ReportingRuntimePrefix*>(self));
    Party79a4a0 parties[2];
    parties[0].first = At<int>(entry, 0x14);
    parties[0].second = At<int>(entry, 0x18);
    ::nfs::str::Copy(reinterpret_cast<char*>(parties[0].block),
                                             entry + 0x1c);
    ::nfs::str::Copy(parties[0].name, entry + 0x04);
    SendParties_79a4a0(self, parties, kind);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079a4a0, nfs::net::SendToRecord_79a4a0);
NFS_DIAGNOSTIC_CODE(0x0079a4a0, nfs::net::SendToRecord_79a4a0);
NFS_BIND_CODE(0x0079a5c0, nfs::net::SendToEntry_79a5c0);
NFS_DIAGNOSTIC_CODE(0x0079a5c0, nfs::net::SendToEntry_79a5c0);
