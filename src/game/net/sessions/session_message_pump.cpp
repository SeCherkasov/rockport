#include "core/original_data/shared/text_tokens.h"
#include "game/string/byte_string.h"
#include "game/net/parameters/time_parameter.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/platform/network_clock.h"
#include "game/net/link/outgoing_message_stream.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/binary_parameter.h"
#include "game/net/sessions/session_request_queue.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::net {
int Query_8519e0(void* record, unsigned tag);
int ReadHead_8522d0(void* record, unsigned* first, unsigned* second, const char** body);
int TakeBody_852390(void* record, unsigned* first, unsigned* second, void* room, int capacity);
unsigned PackVersion_83af60(const char* text, unsigned fallback);
void Room_8541e0(void* link, const char* text);
}  // namespace nfs::net
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str
namespace nfs::sweep17 {
int PutDottedQuad_83adc0(char* text, int capacity, const char* name, unsigned value);
}  // namespace nfs::sweep17
namespace nfs::sweep49 {
void NotifyAll_845020(void* session);
void ReadService_845a40(void* out, const char* text);
}  // namespace nfs::sweep49
namespace nfs::net {
// Existing redirect provider: status ECX, session EDX, text EDI, length/code stack.
int RedirectStep_841580(int length, unsigned code);

namespace {
constexpr unsigned kMillisPerSecond = 1000u;
constexpr unsigned kDeadlineStep = 0x7530u;  // thirty seconds

// The four-character words the machine runs on.
constexpr unsigned kStateInitial = 0x696e6974u;    // 'init'
constexpr unsigned kStateTerminated = 0x7465726du; // 'term'
constexpr unsigned kStateOffline = 0x6f66666cu;    // 'offl'
constexpr unsigned kStateConnecting = 0x636f6e6eu; // 'conn'
constexpr unsigned kStateIdle = 0x69646c65u;       // 'idle'
constexpr unsigned kStateRedirect = 0x72646972u;   // 'rdir'
constexpr unsigned kCodePing = 0x7e706e67u;        // '~png'
constexpr unsigned kCodeKey = 0x736b6579u;         // 'skey'
constexpr unsigned kCodeSelect = 0x73656c65u;      // 'sele'
constexpr unsigned kCodeAuth = 0x61757468u;        // 'auth'
constexpr unsigned kCodeAccount = 0x61636374u;     // 'acct'
constexpr unsigned kCodeSnapshot = 0x736e6170u;    // 'snap'
constexpr unsigned kCodePersona = 0x70657273u;     // 'pers'
constexpr unsigned kCodeMove = 0x6d6f7665u;        // 'move'
constexpr unsigned kCodeRoom = 0x726f6f6du;        // 'room'
constexpr unsigned kCodeAddress = 0x61646472u;     // 'addr'
constexpr unsigned kCodeNews = 0x6e657773u;        // 'news'
constexpr unsigned kTagLocalPort = 0x6c707274u;    // 'lprt'
constexpr unsigned kReasonServer = 0x73657276u;    // 'serv'
constexpr unsigned kStatusDropped = 0xfefefefeu;
constexpr unsigned kLeadPlus = 0x2b000000u;   // '+' in the high byte
constexpr unsigned kLeadDollar = 0x24000000u; // '$' in the high byte
constexpr unsigned kLeadMask = 0xff000000u;

// The strings and the two code addresses the body names.
constexpr auto kKeyRef = NFS_DATA_LOCATION(rdata_008C69C0, 0xc);       // "REF"
constexpr auto kKeyTime = NFS_DATA_LOCATION(rdata_008B6D00);      // "TIME"
constexpr auto kKeyAddress = NFS_DATA_LOCATION(rdata_008C68C0);   // "ADDR"
constexpr auto kKeyPort = NFS_DATA_LOCATION(rdata_008B6D08);      // "PORT"
constexpr auto kKeySecret = NFS_DATA_LOCATION(rdata_008C69B8);    // "SKEY"
constexpr auto kPublicKey = NFS_DATA_LOCATION(rdata_008C69C0);    // "Public Key"
constexpr auto kKeyDigest = NFS_DATA_LOCATION(rdata_008C69A4, 0x8);    // "DP"
constexpr auto kKeyName = NFS_DATA_LOCATION(nameFieldToken);      // "NAME"
constexpr auto kKeyChannel = NFS_DATA_LOCATION(rdata_008B6E20);   // "CHAN"
constexpr auto kKeyPersona = NFS_DATA_LOCATION(rdata_008B6D40);   // "PERS"
constexpr auto kKeyMore = NFS_DATA_LOCATION(rdata_008C69A4);      // "MORE"
constexpr auto kKeySlots = NFS_DATA_LOCATION(rdata_008C699C);     // "SLOTS"
constexpr auto kKeyStats = NFS_DATA_LOCATION(rdata_008C6994);     // "STATS"
constexpr auto kNameSeven = NFS_DATA_LOCATION(rdata_008C69B0);    // "NAME=7"
constexpr auto kEmpty = NFS_DATA_LOCATION(sharedZeroSentinel);        // ""

constexpr unsigned kReconnectTimer = 0x00840410u;

constexpr int kScratchBytes = 0x100;
constexpr int kSecretBytes = 0x10;
constexpr int kDigestBytes = 0x40;
constexpr int kNameBytes = 0x14;
constexpr int kPersonaNameBytes = 0x10;
constexpr int kBigTextBytes = 0x200;
constexpr int kPublicKeyBytes = 10;
constexpr unsigned kWatcherKind = 5;
constexpr unsigned kPersonaWords = 0x91;

using ScheduleReconnect = void(void*, unsigned, void*, void*);
using RoutePlus = void(void*, const char*, unsigned, unsigned);
using Watcher = void(void*, unsigned*, void*);

struct EndpointMessage {
    const char* volatile text = nullptr;
    volatile unsigned code = 0;
    volatile unsigned status = 0;
    int length;
};
struct MessageNotice { volatile unsigned words[6]; };
struct PumpScratch {
    EndpointMessage message;
    volatile unsigned handle[6];
    MessageNotice notice;
    char text[kScratchBytes];
    volatile unsigned cookie;
};
static_assert(offsetof(PumpScratch, cookie) == offsetof(PumpScratch, text) + kScratchBytes);

// These two observed windows extend past the borrowed queue prefix. They
// establish only the clock/statistics words, not the rest of the allocation.
struct __attribute__((packed, may_alias)) PumpClock {
    volatile unsigned seconds;
    volatile unsigned lastTick;
    volatile unsigned millis;
};
struct __attribute__((packed, may_alias)) SelectionStats {
    volatile unsigned enabled;
    volatile unsigned value;
};
PumpClock& Clock(SessionRequestQueue* session) {
    return *reinterpret_cast<PumpClock*>(reinterpret_cast<unsigned char*>(session) + 0x1d3c);
}
SelectionStats& Stats(SessionRequestQueue* session) {
    return *reinterpret_cast<SelectionStats*>(reinterpret_cast<unsigned char*>(session) + 0x2098);
}
void* Endpoint(SessionRequestQueue* session) {
    return reinterpret_cast<void*>(session->endpoint);
}
const char* Text(unsigned address) {
    const char* text = reinterpret_cast<const char*>(address);
    asm("" : "+r"(text));
    return text;
}
const char* Field(const char* text, unsigned key) {
    return ::nfs::net::ParameterLookup::Find(text, Text(key));
}
unsigned* Words(volatile unsigned* words) { return const_cast<unsigned*>(words); }
int ReadMessage(SessionRequestQueue* session, EndpointMessage& message) {
    void* const endpoint = Endpoint(session);
    return ReadHead_8522d0(endpoint, Words(&message.code), Words(&message.status),
                         const_cast<const char**>(&message.text));
}

// The two public stack words are forwarded unchanged. Saving EDI and pushing
// those words also keeps the outgoing call aligned from the canonical packet.
__attribute__((naked, noipa)) int RedirectMessage(unsigned, SessionRequestQueue*,
                                                 const char*, int, unsigned) {
    asm volatile("push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-8\n\t"
        "mov 8(%%esp),%%ecx\n\tmov 12(%%esp),%%edx\n\tmov 16(%%esp),%%edi\n\t"
        "push 24(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 24(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[target]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\tret"
        :: [target] "i" (&RedirectStep_841580) : "memory", "cc");
}

struct PumpStep { unsigned now; unsigned state; };
PumpStep AdvanceClock(SessionRequestQueue* session) {
    if (session->connectionState == kStateInitial) {
        (void)SessionRequestQueue::RestartConnection(session);
    }
    const unsigned now = ReadEndpointClock(Endpoint(session));
    SessionRequestQueue::CheckConnectionDeadlines(session, now);
    PumpClock& clock = Clock(session);
    if (clock.lastTick == 0) clock.lastTick = now;
    const unsigned lastTick = clock.lastTick;
    const unsigned carried = clock.millis;
    const unsigned span = carried + (now - lastTick);
    const unsigned seconds = clock.seconds;
    clock.millis = span;
    clock.lastTick = now;
    const unsigned state = session->connectionState;
    clock.seconds = seconds + span / kMillisPerSecond;
    clock.millis = span % kMillisPerSecond;
    return {now, state};
}

void HandlePing(SessionRequestQueue* session, EndpointMessage& message,
                char* scratch) {
    const unsigned ticket = session->unk_0020;
    if (ticket != 0xffffffffu) {
        (void)::nfs::str::bytes::CopyTerminated(scratch, kScratchBytes, message.text);
        const unsigned freshTicket = session->unk_0020;
        (void)::nfs::net::ParameterTextEditor::PutInteger(scratch, kScratchBytes, Text(NFS_LOCATION_ADDRESS(kKeyTime)),
                              std::bit_cast<int>(freshTicket));
        message.text = scratch;
        message.length = -1;
    }
    const char* const reference = Field(message.text, NFS_LOCATION_ADDRESS(kKeyRef));
    const unsigned seconds = TimeParameter::ParseEpoch(reference, 0);
    const char* const text = message.text;
    const unsigned code = message.code;
    Clock(session).seconds = seconds;
    void* const endpoint = Endpoint(session);
    Clock(session).lastTick = 0;
    Clock(session).millis = 0;
    message.status = 0;
    (void)OutgoingMessageStream::Append(OutgoingMessageStream::Borrow(endpoint), code, 0, text, message.length);
}

void DispatchMessage(SessionRequestQueue* session, PumpScratch& scratch, unsigned code) {
    (void)SessionRequestQueue::Claim(session, Words(scratch.handle), code);
    const unsigned serial = scratch.handle[0];
    const char* const text = scratch.message.text;
    const unsigned status = scratch.message.status;
    (void)SessionRequestQueue::Dispatch(session, serial, 0, code, status,
                                      reinterpret_cast<unsigned>(text));
    auto* const callback = reinterpret_cast<Watcher*>(scratch.handle[4]);
    if (callback != nullptr) {
        auto& notice = scratch.notice.words;
        notice[2] = scratch.message.code;
        notice[3] = scratch.message.status;
        notice[4] = reinterpret_cast<unsigned>(scratch.message.text);
        void* const context = reinterpret_cast<void*>(scratch.handle[5]);
        notice[0] = serial;
        notice[1] = 0;
        notice[5] = 0;
        callback(session, Words(notice), context);
    }
}

void BeginKeyExchange(SessionRequestQueue* session, EndpointMessage& message, char* scratch) {
    const int port = Query_8519e0(Endpoint(session), kTagLocalPort);
    const unsigned localAddress = session->localAddress;
    reinterpret_cast<volatile char*>(scratch)[0] = '\0';
    (void)::nfs::sweep17::PutDottedQuad_83adc0(
        scratch, kScratchBytes, Text(NFS_LOCATION_ADDRESS(kKeyAddress)), localAddress);
    (void)::nfs::net::ParameterTextEditor::PutInteger(scratch, kScratchBytes, Text(NFS_LOCATION_ADDRESS(kKeyPort)), port);
    (void)OutgoingMessageStream::Append(OutgoingMessageStream::Borrow(Endpoint(session)), kCodeAddress, 0, scratch, -1);

    scratch[0] = '\0';
    (void)BinaryParameter::WriteHex(scratch, kScratchBytes, Text(NFS_LOCATION_ADDRESS(kKeySecret)),
        reinterpret_cast<const unsigned char*>(Text(NFS_LOCATION_ADDRESS(kPublicKey))), kPublicKeyBytes);
    (void)OutgoingMessageStream::Append(OutgoingMessageStream::Borrow(Endpoint(session)), kCodeKey, 0, scratch, -1);
    session->moreResponses = 1;
    session->connectionState = kCodeKey;
    message.code = kStateConnecting;
    message.status = 0;
    unsigned* const request = SessionRequestQueue::Enqueue(session, kCodeNews,
        reinterpret_cast<unsigned>(&SessionRequestQueue::DeliverConnectionResponse), 0);
    if (request != nullptr) {
        const unsigned serial = *reinterpret_cast<const volatile unsigned*>(request);
        (void)SessionRequestQueue::StampAndSend(session, kCodeNews,
            reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kNameSeven)), serial);
    }
}

void ReadKeyMaterial(SessionRequestQueue* session, EndpointMessage& message) {
    (void)BinaryParameter::Read(Field(message.text, NFS_LOCATION_ADDRESS(kKeySecret)),
                        session->sharedSecret, kSecretBytes);
    (void)::nfs::net::ParameterValueReader::Read(Field(message.text, NFS_LOCATION_ADDRESS(kKeyDigest)),
                              session->digestText, kDigestBytes, Text(NFS_LOCATION_ADDRESS(kEmpty)));
}

void ReadAuthentication(SessionRequestQueue* session, EndpointMessage& message) {
    const char* const text = message.text;
    session->connectionState = kCodeAuth;
    (void)::nfs::net::ParameterValueReader::Read(Field(text, NFS_LOCATION_ADDRESS(kKeyName)),
        session->authenticatedName, kNameBytes, Text(NFS_LOCATION_ADDRESS(kEmpty)));
    const unsigned address = PackVersion_83af60(Field(message.text, NFS_LOCATION_ADDRESS(kKeyAddress)), 0);
    session->hostAddress = address;
}

void ReadPersona(SessionRequestQueue* session, EndpointMessage& message, unsigned now) {
    (void)::nfs::str::bytes::CopyTerminated(session->personaText, kBigTextBytes, message.text);
    if (message.status == 0) {
        for (unsigned index = 0; index < kPersonaWords; ++index) session->unk_15a0[index] = 0;
        char* const name = reinterpret_cast<char*>(session) + 0x15a8;
        (void)::nfs::net::ParameterValueReader::Read(Field(message.text, NFS_LOCATION_ADDRESS(kKeyPersona)),
                                  name, kPersonaNameBytes, Text(NFS_LOCATION_ADDRESS(kEmpty)));
        ::nfs::sweep49::ReadService_845a40(Words(session->unk_15a0), message.text);
        session->unk_001c = now;
    }
}

void ReadSelection(SessionRequestQueue* session, EndpointMessage& message) {
    const int more = ::nfs::str::ParseInt(Field(message.text, NFS_LOCATION_ADDRESS(kKeyMore)), 0);
    const char* const slotsText = message.text;
    session->moreResponses = static_cast<unsigned>(more);
    const int slots = ::nfs::str::ParseInt(Field(slotsText, NFS_LOCATION_ADDRESS(kKeySlots)), 0);
    const char* const statsText = message.text;
    session->availableSlots = static_cast<unsigned>(slots);
    const int enabled = ::nfs::str::ParseInt(Field(statsText, NFS_LOCATION_ADDRESS(kKeyStats)), 0);
    SelectionStats& stats = Stats(session);
    if (enabled == 0) {
        stats.value = 0;
        stats.enabled = 0;
    } else {
        if (stats.enabled == 0) stats.value = 0;
        stats.enabled = 1;
    }
}

bool ApplyConnectionResponse(SessionRequestQueue* session, EndpointMessage& message,
                             char* scratch, unsigned now) {
    if (session->connectionState == kStateRedirect) {
        const unsigned code = message.code;
        const char* const text = message.text;
        const unsigned status = message.status;
        const int answer = RedirectMessage(status, session, text, message.length, code);
        message.code = static_cast<unsigned>(answer);
        if (answer < 0) return false;
    }
    if (message.code == 0xffffffffu && message.status == 0xffffffffu) {
        BeginKeyExchange(session, message, scratch);
    }

    unsigned code = message.code;
    const unsigned state = session->connectionState;
    if (state == kCodeKey && (code == kCodeKey || code == kCodeSelect) && message.status == 0) {
        if (code == kCodeKey) ReadKeyMaterial(session, message);
        session->connectionState = kStateIdle;
        message.code = kStateConnecting;
        message.status = 0;
        session->unk_001c = now;
        return true;
    }
    if (code == 0xffffffffu) {
        if (message.status != kStatusDropped || state == kStateConnecting) return true;
        (void)SessionRequestQueue::ResetReason(session, kReasonServer);
        code = message.code;
    }
    if (code == kCodeAuth && message.status == 0) {
        ReadAuthentication(session, message);
        code = message.code;
    }
    if (code == kCodeAccount) {
        if (message.status == 0) session->connectionState = code;
        return true;
    }
    if (code == kCodeSnapshot) {
        const unsigned pending = session->snapshotPending - 1u;
        session->snapshotPending = pending;
        if (pending != 0 || message.status != 0) return true;
        const int channel = ::nfs::str::ParseInt(Field(message.text, NFS_LOCATION_ADDRESS(kKeyChannel)), 0);
        session->channelId = static_cast<unsigned>(channel);
        code = message.code;
    }
    if (code == kCodeAuth) {
        (void)::nfs::str::bytes::CopyTerminated(session->authenticationText, kBigTextBytes, message.text);
        code = message.code;
    }
    if (code == kCodePersona) {
        ReadPersona(session, message, now);
        code = message.code;
    }
    if (code == kCodeSelect && message.status == 0) ReadSelection(session, message);
    return true;
}

void RouteMessage(SessionRequestQueue* session, EndpointMessage& message) {
    unsigned code = message.code;
    if ((code & kLeadMask) == kLeadPlus) {
        const unsigned status = message.status;
        const char* const text = message.text;
        CodeAt<RoutePlus>(0x008541a0u)(session, text, code, status);
        code = message.code;
    }
    if ((code == kCodeMove || code == kCodeRoom) && message.status == 0) {
        Room_8541e0(session, message.text);
        code = message.code;
    }
    if ((code & kLeadMask) == kLeadDollar) {
        const char* const text = message.text;
        const unsigned status = message.status;
        (void)SessionRequestQueue::Dispatch(session, 0, 4, code, status,
                                          reinterpret_cast<unsigned>(text));
    }
}

void NotifyIdle(SessionRequestQueue* session, MessageNotice& notice, unsigned now) {
    ::nfs::sweep49::NotifyAll_845020(session);
    const unsigned deadline = session->unk_001c;
    if (deadline != 0 && now >= deadline) {
        void* const owner = session->table;
        if (owner != nullptr) {
            const unsigned address = session->address;
            CodeAt<ScheduleReconnect>(0x008447d0u)(owner, address,
                CodeAddress<void*>(kReconnectTimer), session);
        }
        session->unk_001c = now + kDeadlineStep;
    }
    notice.words[0] = 0;
    notice.words[2] = 0;
    notice.words[3] = 0;
    notice.words[4] = 0;
    notice.words[5] = 0;
    notice.words[1] = kWatcherKind;
    for (SessionRequestQueue::HandlerSlot& slot : session->handlers) {
        if (slot.kind == static_cast<int>(kWatcherKind)) {
            void* const context = reinterpret_cast<void*>(slot.context);
            auto* const callback = reinterpret_cast<Watcher*>(slot.callback);
            callback(session, Words(notice.words), context);
        }
    }
}
}  // namespace

void SessionRequestQueue::PumpMessages(SessionRequestQueue* session) {
    PumpScratch scratch;
    scratch.cookie = runtime::StackCookie::Capture();
    if (session->endpoint != 0) {
        const PumpStep step = AdvanceClock(session);
        const unsigned now = step.now;
        if (step.state != kStateTerminated && step.state != kStateOffline) {
            PumpPendingRecords(session);
            EndpointMessage& message = scratch.message;
            message.length = ReadMessage(session, message);
            while (message.length >= 0) {
                const unsigned keepAlive = session->unk_0030;
                const unsigned code = message.code;
                session->connectionDeadline = keepAlive + now;
                if (code == kCodePing) {
                    HandlePing(session, message, scratch.text);
                } else {
                    DispatchMessage(session, scratch, code);
                    if (!ApplyConnectionResponse(session, message, scratch.text, now)) {
                        runtime::StackCookie::Check(scratch.cookie);
                        return;
                    }
                    RouteMessage(session, message);
                }
                (void)TakeBody_852390(Endpoint(session), nullptr, nullptr, nullptr, 0);
                message.length = ReadMessage(session, message);
            }
            NotifyIdle(session, scratch.notice, now);
        }
    }
    runtime::StackCookie::Check(scratch.cookie);
}
}  // namespace nfs::net
NFS_BIND_CODE(0x008419b0, nfs::net::SessionRequestQueue::PumpMessages);
NFS_DIAGNOSTIC_CODE(0x008419b0, nfs::net::SessionRequestQueue::PumpMessages);
