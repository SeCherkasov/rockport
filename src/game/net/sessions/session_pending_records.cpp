#include "game/net/sessions/channel_record_table.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/string/formatting/formatter.h"
#include "game/net/sessions/session_request_queue.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::sweep49 {
int Insert_844710(void* table, const void* key, void* function, void* context);
}
namespace nfs::net {
unsigned Retain_83e460(void* list, int raise);
void SweepPeerLatency_844410(void* table);

namespace {
using RecordElement = unsigned char*(void* list, int index);

// Only the displayed text and lookup key addresses are established here;
// the record's other fields and total allocation remain opaque.
struct PendingRecord {
    unsigned char* bytes;
    char* CountText() const { return reinterpret_cast<char*>(bytes + 0x18); }
    const void* Key() const { return bytes + 0x1e0; }
};

struct PendingCountScratch {
    char text[32];
    volatile unsigned cookie;
};
static_assert(offsetof(PendingCountScratch, cookie) == 32);

unsigned char* SelectPendingRecord(SessionRequestQueue* session, void* list) {
    const unsigned cursor = session->pendingRecordCursor;
    auto* record = CodeAt<RecordElement>(0x0083e3b0u)(list, std::bit_cast<int>(cursor));
    if (record == nullptr) {
        session->pendingRecordCursor = 0;
        record = CodeAt<RecordElement>(0x0083e3b0u)(list, 0);
    }
    return record;
}

bool HasCountText(const char* shown, const char* count) {
    for (;;) {
        const unsigned char first = *reinterpret_cast<const volatile unsigned char*>(shown);
        const unsigned char second = *reinterpret_cast<const volatile unsigned char*>(count);
        if (first != second) return false;
        if (first == 0) return true;
        ++shown;
        ++count;
    }
}

void CopyCountText(char* shown, const char* count) {
    // Forward byte transport, including the terminator, preserves overlap.
    for (;;) {
        const unsigned char byte = *reinterpret_cast<const volatile unsigned char*>(count);
        *reinterpret_cast<volatile unsigned char*>(shown) = byte;
        if (byte == 0) return;
        ++shown;
        ++count;
    }
}

void PublishPendingCount(SessionRequestQueue* session, void* list,
                         PendingRecord record, char* text) {
    void* const table = session->table;
    const int count = ::nfs::sweep49::Insert_844710(table, record.Key(), nullptr, nullptr);
    if (count <= 0) return;

    ::nfs::str::format::PrintfFormatter::PrintBuffer(text,
        reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)), count);
    char* const shown = record.CountText();
    if (!HasCountText(shown, text)) {
        CopyCountText(shown, text);
        (void)Retain_83e460(list, 1);
    }
}
}  // namespace

void SessionRequestQueue::PumpPendingRecords(SessionRequestQueue* session) {
    PendingCountScratch scratch;
    scratch.cookie = runtime::StackCookie::Capture();
    void* const initialTable = session->table;
    if (initialTable != nullptr) {
        SweepPeerLatency_844410(initialTable);
        if (::nfs::net::ChannelRecordTable::KeyTable(session, 1) != nullptr) {
            void* const list = ::nfs::net::ChannelRecordTable::MemberList(session, 1);
            unsigned char* const record = SelectPendingRecord(session, list);
            if (record != nullptr) {
                PublishPendingCount(session, list, PendingRecord{record}, scratch.text);
                // Callbacks may replace the cursor; advance its fresh DWORD,
                // including modulo-32 wrap, rather than the selected index.
                session->pendingRecordCursor = session->pendingRecordCursor + 1u;
            }
        }
    }
    runtime::StackCookie::Check(scratch.cookie);
}

void SessionRequestQueue::PumpPendingRecordsNative() {
    asm volatile("push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&SessionRequestQueue::PumpPendingRecords) : "memory", "cc");
}
}  // namespace nfs::net
NFS_BIND_CODE(0x00840310, nfs::net::SessionRequestQueue::PumpPendingRecordsNative);
NFS_DIAGNOSTIC_CODE(0x00840310, nfs::net::SessionRequestQueue::PumpPendingRecordsNative);
