#include "core/original_data/shared/mixed_record_tokens.h"
#include "game/video/subtitles/subtitle_shared_text.h"
#include "game/net/rooms/lobby_session.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"

#include <bit>
#include "core/hook.h"
#include "core/original.h"
#include "game/net/containers/filtered_list.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/net/link/outgoing_message_stream.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/rooms/lobby_roster.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/string/byte_string.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
int CheckName_847b70(void*, const char*);
unsigned Retain_83e460(void*, int);
int FileRequest_846d50(int, void*, int, void*, void*);
void* FieldAt8cc_847b60(const void*);
void* Lookup_837690(void*, void*);
int PublishSessionRequest_8489a0(void*, void*, unsigned, void*, void*, int, int);
int AnswerPeerRequest_848850(void*, void*, unsigned, void*, void*, int);
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
unsigned Read(const void* base, unsigned offset = 0) {
    return *reinterpret_cast<const volatile Word*>(reinterpret_cast<unsigned>(base) + offset);
}
void Store(void* base, unsigned offset, unsigned value) {
    *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(base) + offset) = value;
}
unsigned Byte(const void* base, unsigned offset = 0) {
    return *reinterpret_cast<const volatile unsigned char*>(reinterpret_cast<unsigned>(base) + offset);
}
char* Bytes(void* base, unsigned offset = 0) {
    return reinterpret_cast<char*>(reinterpret_cast<unsigned>(base) + offset);
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
int Signed(unsigned value) { return std::bit_cast<int>(value); }
struct TextFrame { char text[0x100]; volatile unsigned cookie; };
struct RemovalFrame { volatile unsigned answer; TextFrame message; };
struct ParserFrame {
    unsigned char unknown00[4];
    unsigned char event[0x18];
    char identity[0x10];
    LobbyRosterRecord record;
    unsigned char unknown148[8];
    volatile unsigned cookie;
};
// Only the context words used by pending roster requests are described here.
struct __attribute__((may_alias)) PendingRosterContext {
    unsigned char unknown00[8];
    LobbySession* volatile service;
    unsigned char unknown0c[0x80];
    volatile int requestNumber;
    unsigned char unknown90[0x20];
    volatile int timeout;
};
struct __attribute__((may_alias)) RosterDirectoryEntry {
    unsigned char unknown00[0x100];
    LobbyRosterRecord* volatile* volatile recordSlot;
};
static_assert(offsetof(PendingRosterContext, service) == 8);
static_assert(offsetof(PendingRosterContext, requestNumber) == 0x8c);
static_assert(offsetof(PendingRosterContext, timeout) == 0xb0);
static_assert(offsetof(RosterDirectoryEntry, recordSlot) == 0x100);
static_assert(sizeof(TextFrame) == 0x104);
static_assert(offsetof(TextFrame, cookie) == 0x100);
static_assert(sizeof(RemovalFrame) == 0x108);
static_assert(offsetof(ParserFrame, event) == 4);
static_assert(offsetof(ParserFrame, identity) == 0x1c);
static_assert(offsetof(ParserFrame, record) == 0x2c);
static_assert(offsetof(ParserFrame, cookie) == 0x150);
static_assert(sizeof(ParserFrame) == 0x154);

// The accepted guard has no formal result. Carry its physical EAX unchanged.
unsigned CheckFrame(unsigned, unsigned) __attribute__((naked, noipa));
unsigned CheckFrame(unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "mov 8(%%ebp),%%ecx\n\tmov 12(%%ebp),%%eax\n\tcall %P[guard]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [guard] "i"(&::nfs::runtime::StackCookie::CheckNative) : "memory", "cc");
}
// The shared provider consumes EAX=timeout, ESI=session, EDI=slot and two
// caller-cleaned stack words. Save host registers below its aligned call area.
int PostSlot(int, LobbySession*, unsigned, unsigned, unsigned)
    __attribute__((naked, noipa));
int PostSlot(int, LobbySession*, unsigned, unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%esi\n\t.cfi_offset 6,-12\n\tpush %%edi\n\t.cfi_offset 7,-16\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\tpush 24(%%ebp)\n\tpush 20(%%ebp)\n\t"
        "mov 8(%%ebp),%%eax\n\tmov 12(%%ebp),%%esi\n\tmov 16(%%ebp),%%edi\n\t"
        "call %P[post]\n\tlea -8(%%ebp),%%esp\n\tpop %%edi\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [post] "i"(&FileRequest_846d50) : "memory", "cc");
}
void Begin(char* text) { *reinterpret_cast<volatile unsigned char*>(text) = 0; }
void String(char* text, unsigned key, const char* value, int capacity = 0x100) {
    PutEscapedParameter(text, capacity, Text(key), value);
}
void Id(char* text, int value, int capacity = 0x100) {
    ParameterTextEditor::PutInteger(text, capacity, Text(NFS_AT_INT(rdata_008C6CE4, 0x10)), value);
}
void Send(LobbySession* self, char* text, unsigned tag) {
    auto* const link = OutgoingMessageStream::Borrow(reinterpret_cast<void*>(Read(self, 0xc)));
    OutgoingMessageStream::Append(link, tag, 0, text, -1);
}
void ListFields(char* text, const char* own, const char* list, int id) {
    String(text, NFS_AT_INT(rdata_008C6EE4), own);
    String(text, NFS_AT_INT(rdata_008C6EF4), list);
    String(text, NFS_AT_INT(rdata_008C6ED4), ::nfs::video::RoomFieldY());
    String(text, NFS_AT_INT(rdata_008C6EEC), ::nfs::video::RoomFieldY());
    Id(text, id);
}
unsigned ListsIncoming(const volatile unsigned*, TextFrame*)
    __attribute__((noipa, force_align_arg_pointer));
unsigned ListsIncoming(const volatile unsigned* arguments, TextFrame* frame) {
    const unsigned cookie = Read(&::nfs::runtime::SecurityCookieWord());
    const unsigned context = arguments[2];
    frame->cookie = cookie;
    const unsigned callback = arguments[1];
    auto* const self = reinterpret_cast<LobbySession*>(arguments[0]);
    Store(self, 0x8dc, callback);
    const unsigned initialNames = Read(self, 0x8c8);
    Store(self, 0x8d8, context);
    if (initialNames == 0)
        Store(self, 0x8c8, reinterpret_cast<unsigned>(NetworkNameTable::Create(0x3e8, 0x7d0)));
    if (Read(self, 0x8cc) == 0)
        Store(self, 0x8cc, reinterpret_cast<unsigned>(FilteredList::Create(0x64, 0x64, 0)));
    char* const text = frame->text;
    const char* const own = Bytes(self, 0x6b4);
    Begin(text);
    String(text, NFS_AT_INT(rdata_008C6EE4), own);
    Id(text, 4);
    Send(self, text, 0x45504754);
    Store(self, 0xd04, 0);
    Begin(text);
    ListFields(text, own, Text(NFS_AT_INT(sharedSingleLetterB)), 1);
    Send(self, text, 0x52474554);
    Begin(text);
    ListFields(text, own, Text(NFS_AT_INT(rdata_008B6FE0, 8)), 2);
    Send(self, text, 0x52474554);
    Retain_83e460(reinterpret_cast<void*>(Read(self, 0x8cc)), 1);
    const unsigned answer = Read(self, 0x8cc);
    return CheckFrame(frame->cookie, answer);
}
int AdditionIncoming(const volatile unsigned*, TextFrame*)
    __attribute__((noipa, force_align_arg_pointer));
int AdditionIncoming(const volatile unsigned* arguments, TextFrame* frame) {
    const unsigned cookie = Read(&::nfs::runtime::SecurityCookieWord());
    auto* const record = reinterpret_cast<const LobbyRosterRecord*>(arguments[1]);
    frame->cookie = cookie;
    if (record == nullptr || Read(record, 0xf8) == 0)
        return Signed(CheckFrame(frame->cookie, static_cast<unsigned>(-3)));
    auto* const self = reinterpret_cast<LobbySession*>(arguments[0]);
    if (CheckName_847b70(self, record->name) != 0)
        return Signed(CheckFrame(frame->cookie, static_cast<unsigned>(-3)));
    int sequence = 0;
    if ((Read(record, 0xf8) & 0x100000) == 0) {
        const unsigned context = arguments[3];
        const unsigned callback = arguments[2];
        const int timeout = Signed(arguments[4]);
        sequence = PostSlot(timeout, self, 0, callback, context);
    }
    LobbyRosterRecord* const placed = LobbySession::MergeRosterRecord(self, record);
    if (placed != nullptr) {
        char* const text = frame->text;
        Begin(text);
        String(text, NFS_AT_INT(rdata_008C6EE4), Bytes(self, 0x6b4));
        String(text, NFS_AT_INT(rdata_008B68C4), record->name);
        if ((Read(record, 0xf8) & 0x80204) != 0) {
            Id(text, sequence);
            Store(placed, 0xf8, Read(placed, 0xf8) | 0x10000);
            Store(placed, 0xfc, static_cast<unsigned>(sequence));
        }
        if ((Byte(record, 0xf8) & 4) != 0) {
            String(text, NFS_AT_INT(rdata_008C6EF4), Text(NFS_AT_INT(sharedSingleLetterB)));
            String(text, NFS_AT_INT(rdata_008C6ED4), ::nfs::video::RoomFieldY());
            Send(self, text, 0x52414444);
        }
        if ((Read(record, 0xf8) & 0x200) != 0) {
            String(text, NFS_AT_INT(rdata_008C6EF4), Text(NFS_AT_INT(rdata_008B6FE0, 8)));
            Send(self, text, 0x52414444);
        }
        if ((Read(record, 0xf8) & 0x80000) != 0) {
            String(text, NFS_AT_INT(rdata_008C6ED4), ::nfs::video::RoomFieldY());
            Send(self, text, 0x5241444d);
        }
        if ((Read(record, 0xf8) & 0x800000) != 0) Send(self, text, 0x50414444);
    }
    return Signed(CheckFrame(frame->cookie, 0));
}
int RemovalIncoming(const volatile unsigned*, RemovalFrame*)
    __attribute__((noipa, force_align_arg_pointer));
int RemovalIncoming(const volatile unsigned* arguments, RemovalFrame* frame) {
    const unsigned cookie = Read(&::nfs::runtime::SecurityCookieWord());
    auto* const record = reinterpret_cast<const LobbyRosterRecord*>(arguments[1]);
    frame->message.cookie = cookie;
    frame->answer = static_cast<unsigned>(-2);
    if (record == nullptr) {
        const unsigned check = frame->message.cookie;
        const unsigned answer = frame->answer;
        return Signed(CheckFrame(check, answer));
    }
    auto* const self = reinterpret_cast<LobbySession*>(arguments[0]);
    if (Read(self, 0x8cc) == 0) {
        const unsigned check = frame->message.cookie;
        const unsigned answer = frame->answer;
        return Signed(CheckFrame(check, answer));
    }
    if (CheckName_847b70(self, record->name) != 0)
        return Signed(CheckFrame(frame->message.cookie, static_cast<unsigned>(-3)));
    const unsigned context = arguments[3];
    const unsigned callback = arguments[2];
    const int timeout = Signed(arguments[4]);
    const int sequence = PostSlot(timeout, self, 1, callback, context);
    const unsigned retired = LobbySession::RetireRosterFlags(self, record->name, Read(record, 0xf8));
    if (retired != 0) {
        char* const text = frame->message.text;
        if ((retired & 4) != 0) {
            Begin(text);
            Id(text, sequence);
            String(text, NFS_AT_INT(rdata_008C6EE4), Bytes(self, 0x6b4));
            String(text, NFS_AT_INT(rdata_008C6EF4), Text(NFS_AT_INT(sharedSingleLetterB)));
            String(text, NFS_AT_INT(rdata_008C6ED4), ::nfs::video::RoomFieldY());
            String(text, NFS_AT_INT(rdata_008B68C4), record->name);
            Send(self, text, 0x5244454d);
            Id(text, -1);
            Send(self, text, 0x5244454c);
        }
        if ((retired & 0x200) != 0) {
            Begin(text);
            Id(text, sequence);
            String(text, NFS_AT_INT(rdata_008C6EE4), Bytes(self, 0x6b4));
            String(text, NFS_AT_INT(rdata_008C6EF4), Text(NFS_AT_INT(rdata_008B6FE0, 8)));
            String(text, NFS_AT_INT(rdata_008B68C4), record->name);
            Send(self, text, 0x5244454c);
        }
        if ((retired & 0x800000) != 0) {
            Begin(text);
            String(text, NFS_AT_INT(rdata_008C6EE4), Bytes(self, 0x6b4));
            String(text, NFS_AT_INT(rdata_008B68C4), record->name);
            Send(self, text, 0x5044454c);
        }
        frame->answer = 0;
    }
    const unsigned cookieReply = frame->message.cookie;
    const unsigned answer = frame->answer;
    return Signed(CheckFrame(cookieReply, answer));
}
int AddressIncoming(const volatile unsigned*, TextFrame*)
    __attribute__((noipa, force_align_arg_pointer));
int AddressIncoming(const volatile unsigned* arguments, TextFrame* frame) {
    const unsigned cookie = Read(&::nfs::runtime::SecurityCookieWord());
    const char* const address = Text(arguments[2]);
    const unsigned mode = arguments[1];
    const unsigned enable = mode & 1;
    frame->cookie = cookie;
    if (enable != 0 && (address == nullptr || Byte(address) == 0))
        return Signed(CheckFrame(frame->cookie, static_cast<unsigned>(-3)));
    auto* const self = reinterpret_cast<LobbySession*>(arguments[0]);
    if (address != nullptr) str::bytes::CopyPadded(Bytes(self, 0x6c4), address, 0xff);
    const unsigned context = arguments[4];
    const unsigned callback = arguments[3];
    const int timeout = Signed(arguments[5]);
    Store(self, 0x8c4, mode);
    const int sequence = PostSlot(timeout, self, 5, callback, context);
    char* const text = frame->text;
    Begin(text);
    Id(text, sequence, 0xff);
    String(text, NFS_AT_INT(rdata_008C6E94), Bytes(self, 0x6b4), 0xff);
    if (enable != 0) {
        String(text, NFS_AT_INT(rdata_008C68C0), address, 0xff);
        String(text, NFS_AT_INT(rdata_008C6F0C), Text(NFS_AT_INT(rdata_008B7100, 8)), 0xff);
    } else {
        String(text, NFS_AT_INT(rdata_008C6F0C), Text(NFS_AT_INT(rdata_008B7100, 0xc)), 0xff);
        String(text, NFS_AT_INT(rdata_008C68C0), Bytes(self, 0x6c4), 0xff);
    }
    Send(self, text, 0x45505354);
    return Signed(CheckFrame(frame->cookie, 0));
}
int RemoveNamedIncoming(const volatile unsigned*, ParserFrame*)
    __attribute__((noipa, force_align_arg_pointer));
int RemoveNamedIncoming(const volatile unsigned* arguments, ParserFrame* frame) {
    frame->cookie = Read(&::nfs::runtime::SecurityCookieWord());
    auto* const self = reinterpret_cast<RequestCompletionSession*>(arguments[0]);
    if (Read(self, 0xc) == 5) return Signed(CheckFrame(frame->cookie, static_cast<unsigned>(-110)));
    if (Read(self, 0x38) != 2) return Signed(CheckFrame(frame->cookie, static_cast<unsigned>(-4)));
    for (unsigned index = 0; index != 0x47; ++index) Store(&frame->record, index * 4, 0);
    const char* const name = Text(arguments[1]);
    str::bytes::CopyPadded(frame->record.name, name, 0x21);
    const unsigned initialMask = arguments[2];
    Store(&frame->record, 0xf8, initialMask);
    auto** const slot = CodeAt<void**(void*, const char*)>(0x00837690u)(self, name);
    if (slot == nullptr) return Signed(CheckFrame(frame->cookie, 0));
    const unsigned known = Read(slot);
    const unsigned storedMask = Read(&frame->record, 0xf8);
    if ((Read(reinterpret_cast<void*>(known), 0xf8) & storedMask) == 0)
        return Signed(CheckFrame(frame->cookie, 0));
    if (Read(self, 0x10) == ~0u) return Signed(CheckFrame(frame->cookie, ~0u));
    const unsigned completion = arguments[3];
    if (completion != 0) {
        const unsigned context = arguments[4];
        Store(self, 0x2c, completion);
        Store(self, 0x28, context);
    }
    // The slot is reread after optional publication; this copy is observable
    // even though the short identity is not used to construct the request.
    str::bytes::CopyPadded(frame->identity, Text(Read(slot)), 0x10);
    const unsigned mask = arguments[2];
    if (mask == 0x100000) Store(&frame->record, 0xf8, Read(&frame->record, 0xf8) | 0x800000);
    const int timeout = Signed(Read(self, 0xb0));
    auto* const service = reinterpret_cast<LobbySession*>(Read(self, 8));
    const int answer = LobbySession::PublishRosterRemoval(service, &frame->record,
        reinterpret_cast<void*>(&RequestCompletionSession::Complete), self, timeout);
    Store(self, 0x10, answer == 0 ? ~0u : static_cast<unsigned>(answer));
    if (answer == 0) {
        if (mask == 0x100000) {
            Store(frame->event, 8, 0);
            Store(frame->event, 0x14, 0);
            void* const transport = reinterpret_cast<void*>(Read(self, 8));
            Store(frame->event, 0, 0x64656c75);
            RequestCompletionSession::Complete(transport, reinterpret_cast<RequestResponse*>(frame->event), self);
        }
        RequestCompletionSession::PublishUpdate(self);
    }
    return Signed(CheckFrame(frame->cookie, static_cast<unsigned>(answer)));
}
} // namespace

int RequestCompletionSession::PublishPendingRequests(
    RequestCompletionSession* self, const char* const volatile* nameCell) {
    auto& context = *reinterpret_cast<PendingRosterContext*>(self);
    if (FieldAt8cc_847b60(context.service) == nullptr) return -2;
    const char* const firstName = *nameCell;
    auto* const directory = context.service;
    auto* const entry = static_cast<RosterDirectoryEntry*>(
        NetworkNameLookup::FindRecord(directory, firstName));
    if (entry == nullptr) return -2;
    auto* slot = entry->recordSlot;
    if (slot == nullptr) return -2;

    auto& initial = *static_cast<volatile LobbyRosterRecord*>(*slot);
    const unsigned flags = initial.flags & 0x04428c08u;
    if ((flags & 0x04000000u) != 0) initial.flags = initial.flags & 0xfbbd73f7u;

    const auto publish = [&](unsigned kind) {
        const int number = context.requestNumber;
        const int timeout = context.timeout;
        auto* const record = *slot;
        auto* const service = context.service;
        return static_cast<unsigned>(PublishSessionRequest_8489a0(
            service, record, kind, nullptr, nullptr, timeout, number));
    };
    const auto answer = [&](LobbyRosterRecord* record, unsigned kind) {
        const int timeout = context.timeout;
        auto* const service = context.service;
        return static_cast<unsigned>(AnswerPeerRequest_848850(
            service, record, kind, nullptr, nullptr, timeout));
    };

    // Keep the initial decision bits across both publications. The sum is
    // a machine word, even when signed replies cross the int range.
    unsigned total = 0;
    if ((flags & 0x00400000u) != 0) total = publish(1);
    if ((flags & 0x00020000u) != 0) total += publish(2);

    auto* const afterPublish = *slot;
    if ((static_cast<volatile LobbyRosterRecord*>(afterPublish)->flags & 0x00080000u) != 0) {
        const unsigned reply = answer(afterPublish, 2);
        const char* const nextName = *nameCell;
        total += reply;
        slot = static_cast<LobbyRosterRecord* volatile*>(
            Lookup_837690(self, const_cast<char*>(nextName)));
    }

    if (slot != nullptr) {
        auto* const finalRecord = *slot;
        if (finalRecord != nullptr &&
            (static_cast<volatile LobbyRosterRecord*>(finalRecord)->flags & 0x00040000u) != 0) {
            total += answer(finalRecord, 1);
        }
    }
    return Signed(total);
}

int RequestCompletionSession::PublishPendingRequestsEntry(RequestCompletionSession*, const char*) {
    // Lend S8 without sampling it before the roster gate or the kind-2 answer.
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\t"
        "lea 12(%%ebp),%%eax\n\tpush %%eax\n\tpush 8(%%ebp)\n\t"
        "call %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        :: [body] "i" (&PublishPendingRequests) : "eax", "memory", "cc");
}

FilteredList* LobbySession::RequestRosterLists(LobbySession* self, void* callback, void* context) {
    volatile unsigned arguments[]{reinterpret_cast<unsigned>(self), reinterpret_cast<unsigned>(callback),
        reinterpret_cast<unsigned>(context)};
    TextFrame frame;
    return reinterpret_cast<FilteredList*>(ListsIncoming(arguments, &frame));
}
int LobbySession::PublishRosterAddition(LobbySession* self, const void* record,
    void* callback, void* context, int timeout) {
    volatile unsigned arguments[]{reinterpret_cast<unsigned>(self), reinterpret_cast<unsigned>(record),
        reinterpret_cast<unsigned>(callback), reinterpret_cast<unsigned>(context), static_cast<unsigned>(timeout)};
    TextFrame frame;
    return AdditionIncoming(arguments, &frame);
}
int LobbySession::PublishRosterRemoval(LobbySession* self, const void* record,
    void* callback, void* context, int timeout) {
    volatile unsigned arguments[]{reinterpret_cast<unsigned>(self), reinterpret_cast<unsigned>(record),
        reinterpret_cast<unsigned>(callback), reinterpret_cast<unsigned>(context), static_cast<unsigned>(timeout)};
    RemovalFrame frame;
    return RemovalIncoming(arguments, &frame);
}
int LobbySession::PublishOwnAddress(LobbySession* self, unsigned mode, const char* address,
    void* callback, void* context, int timeout) {
    volatile unsigned arguments[]{reinterpret_cast<unsigned>(self), mode, reinterpret_cast<unsigned>(address),
        reinterpret_cast<unsigned>(callback), reinterpret_cast<unsigned>(context), static_cast<unsigned>(timeout)};
    TextFrame frame;
    return AddressIncoming(arguments, &frame);
}
int RequestCompletionSession::RemoveNamedRecord(RequestCompletionSession* self, const char* name,
    unsigned mask, void* completion, void* context) {
    volatile unsigned arguments[]{reinterpret_cast<unsigned>(self), reinterpret_cast<unsigned>(name), mask,
        reinterpret_cast<unsigned>(completion), reinterpret_cast<unsigned>(context)};
    ParserFrame frame;
    return RemoveNamedIncoming(arguments, &frame);
}
FilteredList* LobbySession::RequestRosterListsEntry(LobbySession*, void*, void*) {
    // Keep native scratch and cookie at E-104..E-4; saved EBP is below them.
    asm volatile("sub $0x104,%%esp\n\t.cfi_adjust_cfa_offset 260\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-268\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa 5,268\n\t"
        "lea 4(%%ebp),%%edx\n\tlea 0x10c(%%ebp),%%eax\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\tpush %%edx\n\tpush %%eax\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,264\n\t"
        "add $0x104,%%esp\n\t.cfi_adjust_cfa_offset -260\n\tret"
        : : [body] "i"(&ListsIncoming) : "memory", "cc");
}
int LobbySession::PublishRosterAdditionEntry(LobbySession*, const void*, void*, void*, int) {
    // Keep native scratch and cookie at E-104..E-4; saved EBP is below them.
    asm volatile("sub $0x104,%%esp\n\t.cfi_adjust_cfa_offset 260\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-268\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa 5,268\n\t"
        "lea 4(%%ebp),%%edx\n\tlea 0x10c(%%ebp),%%eax\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\tpush %%edx\n\tpush %%eax\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,264\n\t"
        "add $0x104,%%esp\n\t.cfi_adjust_cfa_offset -260\n\tret"
        : : [body] "i"(&AdditionIncoming) : "memory", "cc");
}
int LobbySession::PublishRosterRemovalEntry(LobbySession*, const void*, void*, void*, int) {
    // Keep native scratch and cookie at E-108..E-4; saved EBP is below them.
    asm volatile("sub $0x108,%%esp\n\t.cfi_adjust_cfa_offset 264\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-272\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa 5,272\n\t"
        "lea 4(%%ebp),%%edx\n\tlea 0x110(%%ebp),%%eax\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\tpush %%edx\n\tpush %%eax\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,268\n\t"
        "add $0x108,%%esp\n\t.cfi_adjust_cfa_offset -264\n\tret"
        : : [body] "i"(&RemovalIncoming) : "memory", "cc");
}
int LobbySession::PublishOwnAddressEntry(LobbySession*, unsigned, const char*, void*, void*, int) {
    // Keep native scratch and cookie at E-104..E-4; saved EBP is below them.
    asm volatile("sub $0x104,%%esp\n\t.cfi_adjust_cfa_offset 260\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-268\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa 5,268\n\t"
        "lea 4(%%ebp),%%edx\n\tlea 0x10c(%%ebp),%%eax\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\tpush %%edx\n\tpush %%eax\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,264\n\t"
        "add $0x104,%%esp\n\t.cfi_adjust_cfa_offset -260\n\tret"
        : : [body] "i"(&AddressIncoming) : "memory", "cc");
}
int RequestCompletionSession::RemoveNamedRecordEntry(RequestCompletionSession*, const char*, unsigned, void*, void*) {
    // A=(E-4)&~7; event=A-150, identity=A-138, record=A-128, cookie=A-4.
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-8,%%esp\n\tsub $0x154,%%esp\n\t"
        "mov %%esp,%%edx\n\tlea 8(%%ebp),%%eax\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "push %%edx\n\tpush %%eax\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [body] "i"(&RemoveNamedIncoming) : "memory", "cc");
}
} // namespace nfs::net

NFS_BIND_CODE(0x00847940, nfs::net::LobbySession::RequestRosterListsEntry);
NFS_DIAGNOSTIC_CODE(0x00847940, nfs::net::LobbySession::RequestRosterListsEntry);
NFS_BIND_CODE(0x00847bd0, nfs::net::LobbySession::PublishRosterAdditionEntry);
NFS_DIAGNOSTIC_CODE(0x00847bd0, nfs::net::LobbySession::PublishRosterAdditionEntry);
NFS_BIND_CODE(0x00847f80, nfs::net::LobbySession::PublishRosterRemovalEntry);
NFS_DIAGNOSTIC_CODE(0x00847f80, nfs::net::LobbySession::PublishRosterRemovalEntry);
NFS_BIND_CODE(0x00848360, nfs::net::LobbySession::PublishOwnAddressEntry);
NFS_DIAGNOSTIC_CODE(0x00848360, nfs::net::LobbySession::PublishOwnAddressEntry);
NFS_BIND_CODE(0x00837d10, nfs::net::RequestCompletionSession::RemoveNamedRecordEntry);
NFS_DIAGNOSTIC_CODE(0x00837d10, nfs::net::RequestCompletionSession::RemoveNamedRecordEntry);
NFS_BIND_CODE(0x00837ee0, nfs::net::RequestCompletionSession::PublishPendingRequestsEntry);
NFS_DIAGNOSTIC_CODE(0x00837ee0, nfs::net::RequestCompletionSession::PublishPendingRequestsEntry);
