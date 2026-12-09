#include "game/net/sessions/request_completion_session.h"
#include "game/net/sessions/document_pending_entries.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
unsigned Bit9_8371a0(const void* holder);;
using Bit9_8371a0Fn = unsigned(const void* holder);;
int IsClear_838160(const void* owner);;
using IsClear_838160Fn = int(const void* owner);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void* At_8376d0(void* self, int index);
}  // namespace nfs::net



// CountRecordKinds, EA library unit 00.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0078C9E0 -- count, over every record of the race at +0xF8, how many answer
// each of four questions, and leave the four totals at +0x958..+0x964.
//
// thiscall, no stack arguments, bare `ret`. Five callers, 0x0078CAC0 through
// 0x0078CB00, each of which reads one of the four totals.
//
// The length of the list is asked again at the bottom of every turn, and the
// record is fetched again at the top, which is why neither is held in a
// variable here. The fetch is skipped -- and a null record asked instead --
// whenever the race is gone or the profile at 0x0091CF90 reports fewer than
// two players at +0x19C. Preserve the original query order and null policy.
//
// The fourth total counts a record that answers either of two questions, and
// the original short-circuits: 0x008371E0 is only asked when 0x008371C0 said
// no.
void NFS_THISCALL CountRecordKinds_78c9e0(void* self) {
    using RecordFn = void*(void* race, int index);
    // 0x008371A0 answers with the body's type; the other seats keep theirs.
using Ask8371a0Fn = unsigned (void* record);
using AskFn = int(void* record);

    At<unsigned>(self, 0x958) = 0;
    At<unsigned>(self, 0x95c) = 0;
    At<unsigned>(self, 0x960) = 0;
    At<unsigned>(self, 0x964) = 0;

    if (RequestCompletionSession::CountFlaggedPeers(
            At<RequestCompletionSession*>(self, 0xf8)) <= 0) {
        return;
    }

    int index = 0;
    do {
        void* record = nullptr;
        void* const race = At<void*>(self, 0xf8);
        if (race != nullptr &&
            At<int>(NFS_OBJ(bss_0091CF90, .field_00), 0x19c) >= 2) {
            record = ::nfs::Named<RecordFn>(&::nfs::net::At_8376d0)(race, index);
        }

        if (::nfs::net::DocumentPendingEntries::HasHeaderBitTwo(static_cast<::nfs::net::DocumentPendingEntries*>(record)) != 0) {
            At<unsigned>(self, 0x958) += 1;
        }
        if (::nfs::Named<::nfs::net::Bit9_8371a0Fn>(&::nfs::net::Bit9_8371a0)(record) != 0) {
            At<unsigned>(self, 0x960) += 1;
        }
        if (::nfs::Named<::nfs::net::IsClear_838160Fn>(&::nfs::net::IsClear_838160)(record) != 0) {
            At<unsigned>(self, 0x95c) += 1;
        }
        if (DocumentPendingEntries::HasRosterFlag18(
                static_cast<const DocumentPendingEntries*>(record)) != 0 ||
            ::nfs::CodeAt<AskFn>(0x008371e0u)(record) != 0) {
            At<unsigned>(self, 0x964) += 1;
        }

        index += 1;
    } while (index <
             RequestCompletionSession::CountFlaggedPeers(
                 At<RequestCompletionSession*>(self, 0xf8)));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0078c9e0, nfs::net::CountRecordKinds_78c9e0);
NFS_DIAGNOSTIC_CODE(0x0078c9e0, nfs::net::CountRecordKinds_78c9e0);
