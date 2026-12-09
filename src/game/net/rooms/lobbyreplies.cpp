#include "core/original_data/shared/text_tokens.h"
#include "game/net/rooms/lobby_session.h"
#include "game/net/transport/protocol_ascii.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/net/platform/network_clock.h"
#include "game/net/link/outgoing_message_stream.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/containers/filtered_list.h"
#include "game/string/byte_string.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int BeginSession_849200(void* session, const char* host, void* carried, int seconds, const char* credentials, const char* account, void* callback, void* context);
int Disconnect_848c80(void* session);
int OpenQuery_852440(void* object, const char* name, unsigned address, unsigned port);
int ReadHead_8522d0(void* record, unsigned* first, unsigned* second, const char** body);
int Reset_851aa0(void* record);
int SetSecure_851bd0(void* record, int mode);
int TakeBody_852390(void* record, unsigned* first, unsigned* second, void* room, int capacity);
unsigned Retain_83e460(void* self, int raise);
void Pump_851c50(void* record);
}  // namespace nfs::net
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str
namespace nfs::sweep49 {
int Retry_849530(void* self, int active);
}  // namespace nfs::sweep49



// The lobby session's turn: the address lookup, the connection deadlines, the
// nine pending requests, then every reply line the link has queued, each
// matched on its four-letter tag and handed to whoever asked for it. The
// session's pending requests are nine records of 0x14 bytes from +0x910:
// +0x00 the notice tag, +0x04 the request id, +0x08 the deadline, +0x0C the
// context, +0x10 the callback.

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

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// The six words 0x008522D0 fills and the handlers take by value: +0x00 the
// notice tag, +0x04 the line's tag, +0x08 its code, +0x14 its body text.
using Message8495f0 = LobbyReplyWords;

// 0x00846A70 takes the session in edi and nothing on the stack; its first
// read of edi is `mov eax,[edi+0x4dc]` at 0x00846A84.
NFS_PASS_EDI_CDECL_R(0, void, PublishStatus_846a70Call,
                     ([[maybe_unused]] void* session), 0x00846a70u)

// 0x008464A0 takes the line in ebx (`mov eax,[ebx+0x14]` at 0x008464BA) and
// the session as its one stack word.
NFS_PASS_EBX_CDECL_R(1, void, DeliverChat_8464a0Call,
                     ([[maybe_unused]] void* session,
                      [[maybe_unused]] void* message),
                     0x008464a0u)

using Notify8495f0Fn = void(void* session, void* notice, void* context);
using Link8495f0Fn = void(void* link);
using OpenQuery8495f0Fn = int(void* link, const char* name, unsigned address,
                              unsigned port);
using SetSecure8495f0Fn = int(void* link, int mode);
using QueryPoll8495f0Fn = int(void* query);
using QueryClose8495f0Fn = void(void* query);
using Retry8495f0Fn = int(void* session, int active);
using Reset8495f0Fn = int(void* link);
using Begin8495f0Fn = int(void* session, const char* host, void* carried,
                          int seconds, const char* credentials,
                          const char* account, void* callback, void* context);
using ReadHead8495f0Fn = int(void* link, unsigned* first, unsigned* second,
                             const char** body);
using TakeBody8495f0Fn = int(void* link, unsigned* first, unsigned* second,
                             void* room, int capacity);
using Disconnect8495f0Fn = int(void* session);
using ParseInt8495f0Fn = int(const char* text, int fallback);
using Retain8495f0Fn = unsigned(void* list, int raise);
using ElementAt8495f0Fn = void*(void* list, int index);
using Release8495f0Fn = void(void* record);
using CopyBounded8495f0Fn = int(char* destination, int size,
                                const char* source);

constexpr unsigned kConn8495f0 = 0x636f6e6eu;  // 'conn'

// The 'conn' notice of a state change: words 0, 1, 2 and 5 are written, the
// fourth and fifth are left as the frame holds them (as at 0x0084973F).
void SendConn_8495f0(Notify8495f0Fn* notify, void* session, unsigned state) {
    unsigned notice[6];
    notice[0] = kConn8495f0;
    notice[1] = state;
    notice[2] = 0;
    notice[5] = 0;
    notify(session, notice, At<void*>(session, 0x8e4));
}

// The inline state change of 0x00849725 and its copies: the callback is read
// before the state is written, the notice goes only when there is one.
void ChangeState_8495f0(void* session, unsigned state) {
    Notify8495f0Fn* const notify = At<Notify8495f0Fn*>(session, 0x8e8);
    At<unsigned>(session, 0x10) = state;
    if (notify != nullptr) {
        SendConn_8495f0(notify, session, state);
    }
}

// The retry delay in seconds: 15 plus the low half of the generator word
// modulo 85, the generator stepped (0x00849860..0x00849888).
unsigned DrawDelay_8495f0(void* session) {
    const unsigned seed = At<unsigned>(session, 0x1ac);
    At<unsigned>(session, 0x1ac) = seed * 0x19660du + 0x3c6ef35fu;
    return (seed & 0xffffu) % 0x55u + 0xfu;
}

// 0x00849AA5..0x00849AF0 and 0x00849B59..0x00849BA4: the next attempt is
// due after that delay, and the state becomes 7 without a notice.
void Rearm_8495f0(void* session) {
    const unsigned delay = DrawDelay_8495f0(session);
    At<unsigned>(session, 0x14) =
        ::nfs::net::ReadEndpointClock(At<void*>(session, 0xc)) +
        delay * 1000u;
    if (At<int>(session, 0x10) != 7) {
        At<int>(session, 0x10) = 7;
    }
}

int ParseField_8495f0(const Message8495f0& m, unsigned name) {
    const char* value = ::nfs::net::ParameterLookup::Find(
        reinterpret_cast<const char*>(m.word[5]), Text(name));
    return ::nfs::Named<ParseInt8495f0Fn>(&::nfs::str::ParseInt)(value, 0);
}

void CopyField_8495f0(const Message8495f0& m, unsigned name, char* out,
                      int capacity) {
    const char* value = ::nfs::net::ParameterLookup::Find(
        reinterpret_cast<const char*>(m.word[5]), Text(name));
    ::nfs::net::ParameterValueReader::Read(value, out, capacity,
                                                  Text(NFS_AT(sharedZeroSentinel)));
}

// A reply answering one of the pending requests (0x0084A159 and its three
// copies): the notice tag goes into the line, a copy of the line is taken,
// and with the request's callback set and the line's ID equal to the
// request id the callback gets the copy, then callback and deadline clear.
// The answer says whether the callback was missing (those at 0x0084A241,
// 0x0084A36A and 0x0084A452 end the turn on it; 0x0084A19F and 0x0084A2DD
// do not).
bool AnswerRequest_8495f0(void* session, Message8495f0& m, unsigned notice,
                          unsigned request) {
    m.word[0] = notice;
    Message8495f0 copy = m;
    if (At<void*>(session, request + 0x10) == nullptr) {
        return false;
    }
    const int id = ParseField_8495f0(m, NFS_AT(rdata_008C6CE4, 0x10));
    if (id == At<int>(session, request + 4)) {
        At<Notify8495f0Fn*>(session, request + 0x10)(
            session, &copy, At<void*>(session, request + 0xc));
        At<void*>(session, request + 0x10) = nullptr;
        At<unsigned>(session, request + 0x8) = 0;
    }
    return true;
}

// 0x00849E28..0x0084A0DF: a roster member was added ('RADD') or moved
// ('RADM'). The member whose pending flag (0x10000 at +0xF8) is set and whose
// id (+0xFC) is the line's ID is looked up; without one only the roster is
// raised. Found: the flag goes; a nonzero code is a refusal, turned into 0
// ('blck'), -5 ('full') or -2, and the member is dropped from the name table
// and the roster unless its own flags forbid it; a zero code is an accept,
// and the member takes the name of the line's FUSR up to the first '@', '/'
// or '.'. Either way the add callback (+0x920) hears of it.
void RosterAdd_8495f0(void* session, Message8495f0& m) {
    m.word[0] = 0x61646475u;  // 'addu'
    const int id = ParseField_8495f0(m, NFS_AT(rdata_008C6CE4, 0x10));
    void* list = At<void*>(session, 0x8cc);
    At<unsigned>(session, 0x918) = 0;
    int index = 0;
    unsigned char* member = static_cast<unsigned char*>(
        ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(list), 0));
    for (;;) {
        if (member == nullptr) {
            return;
        }
        if ((At<unsigned>(member, 0xf8) & 0x10000u) != 0 &&
            At<int>(member, 0xfc) == id) {
            break;
        }
        ++index;
        member = static_cast<unsigned char*>(
            ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(At<void*>(session, 0x8cc)), index));
    }
    At<unsigned>(member, 0xf8) &= 0xfffeffffu;
    const unsigned code = m.word[2];
    if (code != 0) {
        // 0x00849EC6..0x00849FBD: a refusal.
        int drop = 1;
        if (code == 0x626c636bu) {  // 'blck'
            m.word[2] = 0;
        } else {
            m.word[2] = code == 0x66756c6cu ? 0xfffffffbu : 0xfffffffeu;
        }
        if (m.word[1] == 0x52414444u) {  // 'RADD'
            const unsigned flags = At<unsigned>(member, 0xf8);
            // One test per bit, as at 0x00849F01..0x00849F18: merged,
            // the masks would read as addresses in the image.
            if ((flags & 0x4u) != 0 ||
                (flags & ::nfs::Opaque(0x80000u)) != 0 ||
                (flags & ::nfs::Opaque(0x800000u)) != 0 ||
                (flags & ::nfs::Opaque(0x40000u)) != 0) {
                drop = 0;
                At<unsigned>(member, 0xf8) = flags & 0xfffffdffu;
            }
        }
        if (m.word[1] == 0x5241444du) {  // 'RADM'
            const unsigned flags = At<unsigned>(member, 0xf8);
            if ((flags & 0x200u) != 0 ||
                (flags & ::nfs::Opaque(0x40000u)) != 0 ||
                (flags & ::nfs::Opaque(0x800000u)) != 0) {
                drop = 0;
                At<unsigned>(member, 0xf8) = flags & 0xfff7ffffu;
            }
        }
        Notify8495f0Fn* const added = At<Notify8495f0Fn*>(session, 0x920);
        if (added != nullptr) {
            void* const context = At<void*>(session, 0x91c);
            m.word[5] = reinterpret_cast<unsigned>(member);
            added(session, &m, context);
        }
        if (drop != 0) {
            void* const value = ::nfs::net::NetworkNameTable::RemoveName(::nfs::net::NetworkNameTable::Borrow(At<void*>(session, 0x8c8)), reinterpret_cast<const char*>(member));
            ::nfs::net::FilteredList::RemoveNode(::nfs::net::FilteredList::Borrow(At<void*>(session, 0x8cc)), reinterpret_cast<::nfs::net::FilteredList::Node*>(value));
            Notify8495f0Fn* const removed =
                At<Notify8495f0Fn*>(session, 0x8ec);
            if (removed != nullptr) {
                removed(session, member, At<void*>(session, 0x8f0));
            }
            At<Release8495f0Fn*>(session, 0x4)(member);
        }
        return;
    }
    // 0x00849FC2..0x0084A0C3: an accept.
    char name[0x20];
    CopyField_8495f0(m, NFS_AT(rdata_008C6F18), name, 0x20);  // 'FUSR'
    char* cut = ::nfs::str::bytes::Find(name, 0x40);
    if (cut != nullptr) {
        *cut = 0;
    }
    cut = ::nfs::str::bytes::Find(name, 0x2f);
    if (cut != nullptr) {
        *cut = 0;
    }
    cut = ::nfs::str::bytes::Find(name, 0x2e);
    if (cut != nullptr) {
        *cut = 0;
    }
    if (name[0] != 0 && ::nfs::TextLength(name) < 0x21u) {
        void* const value = ::nfs::net::NetworkNameTable::RemoveName(::nfs::net::NetworkNameTable::Borrow(At<void*>(session, 0x8c8)), reinterpret_cast<const char*>(member));
        ::nfs::str::bytes::CopyTerminated(
            reinterpret_cast<char*>(member), 0x21, name);
        NetworkNameTable::Insert(NetworkNameTable::Borrow(At<void*>(session, 0x8c8)),
            reinterpret_cast<const char*>(member), reinterpret_cast<unsigned>(value));
    }
    Notify8495f0Fn* const added = At<Notify8495f0Fn*>(session, 0x920);
    if (added != nullptr) {
        void* const context = At<void*>(session, 0x91c);
        m.word[2] = 0;
        m.word[5] = reinterpret_cast<unsigned>(member);
        added(session, &m, context);
    }
    const unsigned flags = At<unsigned>(member, 0xf8);
    At<int>(member, 0xfc) = 0;
    At<unsigned>(member, 0xf8) = flags & 0xfffeffffu;
}

// One reply line, 0x00849900..0x0084A633. Every tag is tested in turn on the
// line as it stands; a return is the jump to 0x0084A639.
void Dispatch_8495f0(void* session, Message8495f0& m) {
    // 0x00849908: 'RECV', a chat line.
    if (m.word[1] == 0x52454356u) {
        if (At<void*>(session, 0x8d4) == nullptr) {
            return;
        }
        DeliverChat_8464a0Call(session, &m);
    }
    // 0x0084992D: 'SEND' and 0x00849965: 'BRDC', one-shot callbacks.
    if (m.word[1] == 0x53454e44u) {
        Notify8495f0Fn* const sent = At<Notify8495f0Fn*>(session, 0x948);
        if (sent == nullptr) {
            return;
        }
        void* const context = At<void*>(session, 0x944);
        m.word[0] = 0x73656e64u;  // 'send'
        sent(session, &m, context);
        At<void*>(session, 0x948) = nullptr;
    }
    if (m.word[1] == 0x42524443u) {
        Notify8495f0Fn* const cast = At<Notify8495f0Fn*>(session, 0x970);
        if (cast == nullptr) {
            return;
        }
        void* const context = At<void*>(session, 0x96c);
        m.word[0] = 0x62726463u;  // 'brdc'
        cast(session, &m, context);
        At<void*>(session, 0x970) = nullptr;
    }
    // 0x0084999D..0x00849AF0: the link's own lines, tag -1: code -1 is the
    // link up (state 5), code 0xFEFEFEFE the link lost (state 6, and a retry
    // armed when it had been up). 'PING' is echoed.
    if (m.word[1] == 0xffffffffu) {
        if (m.word[2] != 0xffffffffu) {
            goto lost;
        }
        if (At<int>(session, 0x10) == 5) {
            return;
        }
        Notify8495f0Fn* const notify = At<Notify8495f0Fn*>(session, 0x8e8);
        At<int>(session, 0x10) = 5;
        if (notify == nullptr) {
            return;
        }
        SendConn_8495f0(notify, session, 5);
    }
    if (m.word[1] == 0x50494e47u) {  // 'PING'
        OutgoingMessageStream::Append(
            OutgoingMessageStream::Borrow(At<void*>(session, 0xc)), 0x50494e47u, m.word[2],
            reinterpret_cast<const void*>(m.word[5]), -1);
    }
    if (m.word[1] == 0xffffffffu) {
    lost:
        if (m.word[2] != 0xfefefefeu) {
            return;
        }
        const int old = At<int>(session, 0x10);
        if (old != 6) {
            ChangeState_8495f0(session, 6);
        }
        if (old == 5 && At<int>(session, 0x1a8) != 0) {
            Rearm_8495f0(session);
        }
    }
    // 0x00849AF3..0x00849BEA: 'AUTH'. A refusal of kind 'netw' or 'bsod'
    // disconnects and rearms; an accept keeps the title.
    if (m.word[1] == 0x41555448u) {
        const unsigned code = m.word[2];
        At<unsigned>(session, 0x14) = 0;
        if (code != 0) {
            void* const context = At<void*>(session, 0x8e4);
            m.word[0] = 0x61757468u;  // 'auth'
            At<Notify8495f0Fn*>(session, 0x8e8)(session, &m, context);
            const unsigned reply = m.word[2];
            if (reply == 0x6e657477u || reply == 0x62736f64u) {
                ::nfs::Named<Disconnect8495f0Fn>(&::nfs::net::Disconnect_848c80)(session);
                if (At<int>(session, 0x1a8) != 0) {
                    Rearm_8495f0(session);
                }
            }
        } else {
            CopyField_8495f0(m, NFS_AT(rdata_008C6EB0),
                             static_cast<char*>(session) + 0xd08, 0x64);
            void* const context = At<void*>(session, 0x8e4);
            m.word[0] = 0x61757468u;  // 'auth'
            At<Notify8495f0Fn*>(session, 0x8e8)(session, &m, context);
        }
    }
    // 0x00849BED..0x00849CAA: 'ADMN'. TYPE=DUPL loses the link (state 6).
    if (m.word[1] == 0x41444d4eu) {
        char type[0x20];
        CopyField_8495f0(m, NFS_AT(rdata_008B6F04), type, 0x1f);
        if (::nfs::net::ProtocolAscii::CompareNoCase(
                type, Text(NFS_AT(rdata_008C6F20))) == 0 &&
            At<int>(session, 0x10) != 6) {
            ChangeState_8495f0(session, 6);
        }
        Notify8495f0Fn* const admin = At<Notify8495f0Fn*>(session, 0x8d4);
        if (admin != nullptr) {
            void* const context = At<void*>(session, 0x8d0);
            m.word[0] = 0x61646d6eu;  // 'admn'
            admin(session, &m, context);
        }
    }
    // 0x00849CAD..0x00849CFE: 'RGET' with ID 2 carries the roster size; an
    // empty roster is complete at once.
    if (m.word[1] == 0x52474554u) {
        if (ParseField_8495f0(m, NFS_AT(rdata_008C6CE4, 0x10)) == 2) {
            const int size = ParseField_8495f0(m, NFS_AT(sizeFieldToken));
            At<int>(session, 0x8e0) = size;
            if (size == 0) {
                At<int>(session, 0xd04) = 1;
            }
        }
    }
    // 0x00849D08..0x00849E0F: 'ROST', 'RNOT', 'PGET' go to their handlers.
    if (m.word[1] == 0x524f5354u) {
        if (At<void*>(session, 0x8cc) == nullptr) {
            return;
        }
        if (LobbySession::Announce(LobbySession::Borrow(session), m) == 2) {
            if (--At<int>(session, 0x8e0) == 0) {
                At<int>(session, 0xd04) = 1;
            }
        }
    }
    if (m.word[1] == 0x524e4f54u) {
        if (At<void*>(session, 0x8cc) == nullptr) {
            return;
        }
        if (LobbySession::Reconcile(LobbySession::Borrow(session), m) == 0) {
            ::nfs::Named<Retain8495f0Fn>(&::nfs::net::Retain_83e460)(
                At<void*>(session, 0x8cc), 1);
        }
    }
    if (m.word[1] == 0x50474554u) {
        if (At<void*>(session, 0x8cc) == nullptr) {
            return;
        }
        LobbySession::HandleUserRecord(LobbySession::Borrow(session), m);
    }
    // 0x00849E12..0x0084A0DF: 'RADD' / 'RADM'.
    if ((m.word[1] == 0x52414444u || m.word[1] == 0x5241444du) &&
        At<void*>(session, 0x8cc) != nullptr) {
        RosterAdd_8495f0(session, m);
        ::nfs::Named<Retain8495f0Fn>(&::nfs::net::Retain_83e460)(At<void*>(session, 0x8cc),
                                                   1);
    }
    // 0x0084A0E1..0x0084A140: 'PADD' / 'PDEL' without a body end the add or
    // delete request's deadline.
    if (m.word[1] == 0x50414444u) {
        if (At<void*>(session, 0x920) == nullptr) {
            return;
        }
        const char* body = reinterpret_cast<const char*>(m.word[5]);
        if (body == nullptr || *body == 0) {
            At<unsigned>(session, 0x918) = 0;
        }
        return;
    }
    if (m.word[1] == 0x5044454cu) {
        if (At<void*>(session, 0x934) == nullptr) {
            return;
        }
        const char* body = reinterpret_cast<const char*>(m.word[5]);
        if (body == nullptr || *body == 0) {
            At<unsigned>(session, 0x92c) = 0;
        }
        return;
    }
    // 0x0084A145..0x0084A3AE: replies to pending requests.
    if (m.word[1] == 0x5244454cu || m.word[1] == 0x5244454du) {
        AnswerRequest_8495f0(session, m, 0x64656c75u, 0x924);  // 'delu'
    }
    if (m.word[1] == 0x52525350u) {
        if (!AnswerRequest_8495f0(session, m, 0x696e7674u, 0x988)) {
            return;  // 'invt'
        }
    }
    if (m.word[1] == 0x47525350u || m.word[1] == 0x4752564bu) {
        AnswerRequest_8495f0(session, m, 0x67696e76u, 0x99c);  // 'ginv'
    }
    if (m.word[1] == 0x47494e56u) {
        if (!AnswerRequest_8495f0(session, m, 0x67696e76u, 0x9b0)) {
            return;  // 'ginv'
        }
    }
    // 0x0084A3B4..0x0084A408: 'GNOT'.
    if (m.word[1] == 0x474e4f54u) {
        if (LobbySession::HandleTypeRecord(LobbySession::Borrow(session), m) == 0) {
            void* const list = At<void*>(session, 0x8cc);
            if (list != nullptr) {
                ::nfs::Named<Retain8495f0Fn>(&::nfs::net::Retain_83e460)(list, 1);
            }
        }
    }
    // 0x0084A40B..0x0084A496: 'EPST'.
    if (m.word[1] == 0x45505354u) {
        if (!AnswerRequest_8495f0(session, m, 0x65707374u, 0x974)) {
            return;  // 'epst'
        }
    }
    // 0x0084A49C..0x0084A556: 'EPGT' with ID 4 and code 0: the address and
    // whether ENAB is "T" (bit 0 of +0x8C4; bit 8 cleared first).
    if (m.word[1] == 0x45504754u) {
        if (ParseField_8495f0(m, NFS_AT(rdata_008C6CE4, 0x10)) == 4 && m.word[2] == 0) {
            At<unsigned>(session, 0x8c4) &= 0xfffffeffu;
            CopyField_8495f0(m, NFS_AT(rdata_008C68C0),
                             static_cast<char*>(session) + 0x6c4, 0xff);
            char enabled[0x64];
            CopyField_8495f0(m, NFS_AT(rdata_008C6F0C), enabled, 0x64);
            if (::nfs::net::ProtocolAscii::CompareNoCase(
                    enabled, Text(NFS_AT(rdata_008B7100, 0x8))) == 0) {
                At<unsigned>(session, 0x8c4) |= 1u;
            }
        }
    }
    // 0x0084A55D..0x0084A5EB: 'USCH' with ID 3: code 0 carries the count of
    // USER lines to come, 'susr' clears it, anything else fails the request.
    if (m.word[1] == 0x55534348u) {
        if (ParseField_8495f0(m, NFS_AT(rdata_008C6CE4, 0x10)) == 3) {
            const unsigned code = m.word[2];
            if (code == 0) {
                At<int>(session, 0x9cc) = ParseField_8495f0(m, NFS_AT(sizeFieldToken));
            } else if (code == 0x73757372u) {
                At<int>(session, 0x9cc) = 0;
            } else {
                Notify8495f0Fn* const user =
                    At<Notify8495f0Fn*>(session, 0x95c);
                m.word[0] = 0x75736572u;  // 'user'
                if (user != nullptr) {
                    user(session, &m, At<void*>(session, 0x958));
                }
                At<void*>(session, 0x95c) = nullptr;
            }
        }
    }
    // 0x0084A5F1..0x0084A633: 'USER'.
    if (m.word[1] == 0x55534552u) {
        if (LobbySession::ParseUserResource(LobbySession::Borrow(session), m) == 0) {
            --At<int>(session, 0x9cc);
        }
    }
}

}  // namespace

// 0x008495F0, 4416 bytes. The lobby session's turn (called from 0x00839360,
// which keeps the answer): the time of the turn (0x00852430) is the answer.
// cdecl, one stack word, bare `ret`; the frame cookie is checked at the end.
unsigned Turn_8495f0(void* session) {
    const unsigned cookie = runtime::StackCookie::Capture();
    const int wasComplete = At<int>(session, 0xd04);
    const unsigned now =
        ::nfs::net::ReadEndpointClock(At<void*>(session, 0xc));
    ::nfs::Named<Link8495f0Fn>(&::nfs::net::Pump_851c50)(At<void*>(session, 0xc));
    Message8495f0 m;
    m.word[0] = 0;
    m.word[1] = 0;
    m.word[2] = 0;
    m.word[3] = 0;
    m.word[4] = 0;
    m.word[5] = 0;

    // 0x00849647..0x008496F7: the address lookup at +0x8 (a table of calls:
    // +0x8 polls, +0xC closes). Done: the link opens to the host (the name
    // after a leading '*' asks for a secure link) and sends AUTH; failed:
    // state 2. Either way the lookup is closed.
    if (At<void*>(session, 0x8e8) != nullptr &&
        At<void*>(session, 0x8) != nullptr) {
        void* query = At<void*>(session, 0x8);
        const int polled = At<QueryPoll8495f0Fn*>(query, 0x8)(query);
        if (polled != 0) {
            if (polled > 0) {
                char* const host = static_cast<char*>(session) + 0x24;
                const char* name = *host == '*' ? host + 1 : host;
                ::nfs::Named<OpenQuery8495f0Fn>(&::nfs::net::OpenQuery_852440)(
                    At<void*>(session, 0xc), name,
                    At<unsigned>(At<void*>(session, 0x8), 0x4),
                    At<unsigned>(session, 0x18));
                if (name != host) {
                    ::nfs::Named<SetSecure8495f0Fn>(&::nfs::net::SetSecure_851bd0)(
                        At<void*>(session, 0xc), 1);
                }
                OutgoingMessageStream::Append(
                    OutgoingMessageStream::Borrow(At<void*>(session, 0xc)), 0x41555448u, 0,
                    static_cast<char*>(session) + 0x5b4, -1);
            } else {
                LobbySession::SetConnectionState(LobbySession::Borrow(session), 2);
                if (At<int>(session, 0x1a8) == 0) {
                    At<void*>(session, 0x8e8) = nullptr;
                }
            }
            query = At<void*>(session, 0x8);
            At<QueryClose8495f0Fn*>(query, 0xc)(query);
            At<void*>(session, 0x8) = nullptr;
        }
    }

    // 0x008496FA..0x00849760: the connection deadline at +0x14 has passed:
    // state 7 retries, any other becomes 3.
    {
        const unsigned due = At<unsigned>(session, 0x14);
        if (due != 0 && now > due) {
            const int state = At<int>(session, 0x10);
            if (state == 7) {
                ::nfs::Named<Retry8495f0Fn>(&::nfs::sweep49::Retry_849530)(session, 1);
            } else {
                if (state != 3) {
                    ChangeState_8495f0(session, 3);
                }
                if (At<int>(session, 0x1a8) == 0) {
                    At<void*>(session, 0x8e8) = nullptr;
                }
            }
        }
    }

    // 0x00849766..0x00849801: connected (5): the status line when due, and
    // the first pending request past its deadline resets the link (state 3).
    if (At<int>(session, 0x10) == 5) {
        const unsigned due = At<unsigned>(session, 0x4e0);
        if (due != 0 && now >= due) {
            PublishStatus_846a70Call(session);
        }
        if (At<int>(session, 0x10) == 5) {
            for (int i = 0; i < 9; ++i) {
                unsigned char* const request =
                    static_cast<unsigned char*>(session) + 0x910 + i * 0x14;
                if (At<void*>(request, 0x10) == nullptr) {
                    continue;
                }
                const unsigned deadline = At<unsigned>(request, 0x8);
                if (deadline == 0 || !(now > deadline)) {
                    continue;
                }
                At<unsigned>(request, 0x8) = 0;
                ::nfs::Named<Reset8495f0Fn>(&::nfs::net::Reset_851aa0)(
                    At<void*>(session, 0xc));
                if (At<int>(session, 0x10) != 3) {
                    ChangeState_8495f0(session, 3);
                }
                break;
            }
        }
    }

    // 0x00849804..0x008498C5: lost (6) or reset (3): every pending request
    // is failed with code -4; state 3 with a retry allowed begins again.
    {
        const int state = At<int>(session, 0x10);
        if (state == 6 || state == 3) {
            for (int i = 0; i < 9; ++i) {
                unsigned char* const request =
                    static_cast<unsigned char*>(session) + 0x910 + i * 0x14;
                Notify8495f0Fn* const notify =
                    At<Notify8495f0Fn*>(request, 0x10);
                if (notify == nullptr) {
                    continue;
                }
                m.word[0] = At<unsigned>(request, 0x0);
                void* const context = At<void*>(request, 0xc);
                m.word[2] = 0xfffffffcu;
                notify(session, &m, context);
                ::nfs::StoreWord(request, 0x10,
                                 static_cast<void*>(nullptr));
            }
            if (At<int>(session, 0x10) == 3 &&
                At<int>(session, 0x1a8) != 0) {
                const unsigned delay = DrawDelay_8495f0(session);
                ::nfs::Named<Begin8495f0Fn>(&::nfs::net::BeginSession_849200)(
                    session, static_cast<char*>(session) + 0x24,
                    At<void*>(session, 0x18),
                    At<int>(session, 0xa4) / 2 + static_cast<int>(delay),
                    static_cast<char*>(session) + 0xa8,
                    static_cast<char*>(session) + 0x128,
                    At<void*>(session, 0x8e8), At<void*>(session, 0x8e4));
            }
        }
    }

    // 0x008498C8..0x0084A6A1: every queued line, then the notice to a USER
    // request whose count has run out (0x0084A639..0x0084A671).
    const char* body = nullptr;
    if (::nfs::Named<ReadHead8495f0Fn>(&::nfs::net::ReadHead_8522d0)(
            At<void*>(session, 0xc), &m.word[1], &m.word[2], &body) >= 0) {
        do {
            m.word[5] = reinterpret_cast<unsigned>(body);
            Dispatch_8495f0(session, m);
            if (At<int>(session, 0x9cc) == 0) {
                Notify8495f0Fn* const user =
                    At<Notify8495f0Fn*>(session, 0x95c);
                if (user != nullptr) {
                    void* const context = At<void*>(session, 0x958);
                    m.word[0] = 0x75736572u;  // 'user'
                    m.word[1] = 0;
                    m.word[2] = 0;
                    m.word[5] = 0;
                    user(session, &m, context);
                    ::nfs::StoreWord(session, 0x95c,
                                     static_cast<void*>(nullptr));
                }
            }
            ::nfs::Named<TakeBody8495f0Fn>(&::nfs::net::TakeBody_852390)(
                At<void*>(session, 0xc), nullptr, nullptr, nullptr, 0);
        } while (::nfs::Named<ReadHead8495f0Fn>(&::nfs::net::ReadHead_8522d0)(
                     At<void*>(session, 0xc), &m.word[1], &m.word[2],
                     &body) >= 0);
    }

    // 0x0084A6A7..0x0084A712: the roster just became complete: raise it; a
    // roster watcher (+0x8DC) hears of visible changes.
    if (At<int>(session, 0xd04) != 0 && wasComplete == 0) {
        void* const list = At<void*>(session, 0x8cc);
        if (list != nullptr) {
            ::nfs::Named<Retain8495f0Fn>(&::nfs::net::Retain_83e460)(list, 1);
        }
    }
    if (At<void*>(session, 0x8dc) != nullptr) {
        if (::nfs::net::FilteredList::Refresh(
                static_cast<::nfs::net::FilteredList*>(At<void*>(session, 0x8cc))) > 0) {
            void* const context = At<void*>(session, 0x8d8);
            m.word[0] = 0x726f7374u;  // 'rost'
            m.word[1] = 0;
            m.word[2] = 0;
            m.word[5] = reinterpret_cast<unsigned>(At<void*>(session, 0x8cc));
            At<Notify8495f0Fn*>(session, 0x8dc)(session, &m, context);
        }
    }
    runtime::StackCookie::Check(cookie);
    return now;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008495f0, nfs::net::Turn_8495f0);
NFS_DIAGNOSTIC_CODE(0x008495f0, nfs::net::Turn_8495f0);
