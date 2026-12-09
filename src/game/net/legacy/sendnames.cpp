#include "game/net/containers/filtered_list.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/chat/chat_message_session.h"

namespace nfs::net {
void* FieldAt8cc_847b60(const void* object);;
using FieldAt8cc_847b60Fn = void*(const void* object);;
}  // namespace nfs::net

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

inline void CopyText(void* to, const void* from) {
    void* d = to;
    const void* s = from;
    unsigned char c;
    __asm__ volatile(
        "1: movb (%1),%2\n\t"
        "movb %2,(%0)\n\t"
        "incl %1\n\t"
        "incl %0\n\t"
        "testb %2,%2\n\t"
        "jne 1b"
        : "+r"(d), "+r"(s), "=&q"(c)
        :
        : "memory", "cc");
}

inline unsigned TextLength(const char* text) {
    const char* walk = text;
    while (*walk != 0) {
        ++walk;
    }
    return static_cast<unsigned>(walk - text);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x008397A0 -- send out every name on the list, in as few lines as will hold
// them.
//
// cdecl, bare `ret`, six stack arguments -- the caller cleans 0x18 -- of which
// the second is never read. The answer is -4 when there is no session or it is
// not in state 2, -8 when there was nothing to send, and otherwise whatever the
// last line's own send made of it.
//
// The names go into one buffer of 500 characters, separated by commas, and the
// buffer goes out whenever the next name would not fit. The room left is
// counted before the name is written, not after, which is why a name that
// overflows the line starts the next one rather than being cut.
//
// A name with no '/' in it is a name on this host, and the host's own name --
// taken from the session, cut at the first '/' after its first character -- is
// written behind it. That is why the room a name needs is its own length plus
// the host name's, and why the host name is measured again for every one.
//
// The comma after the last name is turned into the terminator by the write at
// out[-1] just before the line goes out.
int Collect_8397a0(void* session, [[maybe_unused]] int second, int third,
                   int fourth, int fifth, int sixth) {
    using CountFn = int(void*, int);
    using ListFn = void*(void*);
    using StepFn = void*(void*, int);
    using FindCharFn = char*(char*, int);

    // One byte in front of the line, because the original turns the last comma
    // into a terminator by writing at out[-1] and does not first ask whether
    // anything has been written.
    char space[1 + 0x1f8];
    char* const line = space + 1;
    char host[0x64];

    int answer = -8;
    char* out = line;
    int room = 0x1f4;
    line[0] = 0;

    if (session == nullptr || At<int>(session, 0x38) != 2) {
        return -4;
    }

    CopyText(host, ChatMessageSession::HostName(At<void*>(session, 8)));
    char* const slash = ::nfs::str::bytes::Find(host + 1, '/');
    if (slash != nullptr) {
        *slash = 0;
    }

    int index = 0;
    const int count = ::nfs::CodeAt<CountFn>(0x00837bf0u)(session, -1);
    if (count <= 0) {
        return answer;
    }

    do {
        if (::nfs::Named<::nfs::net::FieldAt8cc_847b60Fn>(&::nfs::net::FieldAt8cc_847b60)(At<void*>(session, 8)) ==
            nullptr) {
            continue;
        }
        void* const found = ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(::nfs::Named<::nfs::net::FieldAt8cc_847b60Fn>(&::nfs::net::FieldAt8cc_847b60)(At<void*>(session, 8))), index);
        if (found == nullptr) {
            continue;
        }
        void* const entry = At<void*>(found, 0x100);
        if (entry == nullptr) {
            continue;
        }
        if (At<short>(entry, 6) != 1) {
            continue;
        }

        char* const name = At<char*>(entry, 0);
        const unsigned needed =
            TextLength(name) +
            (::nfs::str::bytes::Find(name, '/') != nullptr
                 ? 0u
                 : TextLength(host));

        room -= static_cast<int>(needed);
        if (room <= 1) {
            out[-1] = 0;
            answer = ChatMessageSession::Send(
                static_cast<ChatMessageSession*>(session), line,
                reinterpret_cast<const char*>(third),
                reinterpret_cast<void*>(fifth), reinterpret_cast<void*>(sixth));
            room = 0x1f4;
            out = line;
            room -= static_cast<int>(needed);
        }

        CopyText(out, At<char*>(entry, 0));
        char* const written = At<char*>(entry, 0);
        out += TextLength(written);
        if (::nfs::str::bytes::Find(written, '/') == nullptr) {
            CopyText(out, host);
            out += TextLength(host);
        }
        *out = ',';
        ++out;
        --room;

        if (fourth != 0) {
            At<short>(entry, 6) = 0;
        }
    } while (++index < count);

    if (out > line) {
        out[-1] = 0;
        answer = ChatMessageSession::Send(
            static_cast<ChatMessageSession*>(session), line,
            reinterpret_cast<const char*>(third),
            reinterpret_cast<void*>(fifth), reinterpret_cast<void*>(sixth));
    }
    return answer;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008397a0, nfs::net::Collect_8397a0);
NFS_DIAGNOSTIC_CODE(0x008397a0, nfs::net::Collect_8397a0);
