#include "game/net/transport/protocol_ascii.h"
#include "game/net/transport/broadcast_registry.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/fill.h"

// 0x0084CDE0. Render the service records of one announcer into a text buffer,
// one line per token, and answer how many lines were written.
//
// The records are the 0x1A4-byte ones 0x0084CAF0 builds: name at +0x8, kind at
// +0x28, the long string at +0x48, the trailing string at +0x108, one more
// string at +0x184 and a flag at +0x19C. The array runs from owner[0x28] to
// owner[0x2C].
//
// A record takes part only if all four of these hold: its kind is not empty,
// its name matches the wanted one under the case-insensitive compare at
// 0x0084C580, its +0x19C is zero unless the caller asked for everything, and
// its trailing string is not empty.
//
// The trailing string is a tab-separated list, and each token of it becomes a
// line of its own. A token is taken only when it is at least five characters
// long and carries ':' at offset 3; that prefix of three characters is then
// what the filter is searched for -- the original nulls the ':' before the
// search (0x007C6610, substring) and puts it back after. An empty filter
// admits every token.
//
// The line is `kind \t long \t token \n`, and inside the token two escapes are
// read: `~1` is replaced by the record's string at +0x184, `~2` is not
// replaced by anything. Either one drops the whole line -- `~1` only when the
// substitution is empty, `~2` always -- because the original reaches that test
// with its cursor still on the '~', so the test never fails. A '~' followed by
// anything else goes out literally.
//
// The answer is refused with -1 when the capacity is under five, which is the
// room the overflow marker needs: once a line no longer fits, "...\n" is put
// where it would have gone and the walk stops.
//
// cdecl, bare `ret`, six stack arguments.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

constexpr unsigned kStride = 0x1a4u;
constexpr unsigned kName = 0x8u;
constexpr unsigned kKind = 0x28u;
constexpr unsigned kLong = 0x48u;
constexpr unsigned kTail = 0x108u;
constexpr unsigned kFill = 0x184u;
constexpr unsigned kHidden = 0x19cu;

// The copy MSVC 7.1 expanded inline: a byte at a time, terminator included.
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

// Copy and then walk to the terminator, which is what the original does at
// each of its three joins: the copy leaves nothing behind, so the end is found
// again by a second pass.
inline char* AppendText(char* out, const char* text) {
    CopyText(out, text);
    return out + ::nfs::TextLength(out);
}

}  // namespace

int BroadcastRegistry::FormatRecords(BroadcastRegistry* owner, const char* name,
                                     const char* filter, char* out, int capacity, int all) {
    if (capacity < 5) {
        return -1;
    }

    char token[0x100];
    char line[0x1f0];

    out[0] = '\0';

    char* put = out;
    unsigned room = static_cast<unsigned>(capacity);
    int written = 0;

    unsigned char* record = At<unsigned char*>(owner, 0x28);
    unsigned char* const last = At<unsigned char*>(owner, 0x2c);
    bool full = false;

    for (; record != last && !full; record += kStride) {
        if (record[kKind] == 0) {
            continue;
        }
        if (::nfs::net::ProtocolAscii::CompareNoCase(
                name, reinterpret_cast<const char*>(record + kName)) != 0) {
            continue;
        }
        if (all == 0 && At<int>(record, kHidden) != 0) {
            continue;
        }
        if (record[kTail] == 0) {
            continue;
        }

        const char* head = reinterpret_cast<const char*>(record + kTail);
        do {
            char* fill = token;
            char c = *head;
            if (c != '\0') {
                for (;;) {
                    if (c == '\t') {
                        break;
                    }
                    *fill = c;
                    c = head[1];
                    ++fill;
                    ++head;
                    if (c == '\0') {
                        break;
                    }
                }
            }
            *fill = '\0';
            if (*head == '\t') {
                ++head;
            }

            if (::nfs::TextLength(token) < 5) {
                continue;
            }
            if (token[3] != ':') {
                continue;
            }
            token[3] = '\0';
            if (*filter != '\0' &&
                ::nfs::str::bytes::FindSubstring(filter, token) ==
                    nullptr) {
                continue;
            }
            token[3] = ':';

            char* write =
                AppendText(line, reinterpret_cast<const char*>(record + kKind));
            *write = '\t';
            ++write;
            write = AppendText(write,
                               reinterpret_cast<const char*>(record + kLong));
            *write = '\t';
            ++write;

            bool dropped = false;
            if (token[0] != '\0') {
                const char* cursor = token;
                for (;;) {
                    const char ch = *cursor;
                    if (ch == '~') {
                        const char next = cursor[1];
                        if (next == '1') {
                            const char* substitute =
                                reinterpret_cast<const char*>(record + kFill);
                            if (*substitute == '\0') {
                                dropped = *cursor != '\0';
                                break;
                            }
                            write = AppendText(write, substitute);
                            ++cursor;
                        } else if (next == '2') {
                            dropped = *cursor != '\0';
                            break;
                        } else {
                            *write = ch;
                            ++write;
                        }
                    } else {
                        *write = ch;
                        ++write;
                    }
                    const char step = cursor[1];
                    ++cursor;
                    if (step == '\0') {
                        break;
                    }
                }
            }
            if (dropped) {
                continue;
            }

            write[0] = '\n';
            write[1] = '\0';

            const unsigned length = ::nfs::TextLength(line);
            if (length + 5 > room) {
                put[0] = '.';
                put[1] = '.';
                put[2] = '.';
                put[3] = '\n';
                put[4] = '\0';
                full = true;
                break;
            }

            CopyText(put, line);
            put += ::nfs::TextLength(line);
            room -= ::nfs::TextLength(line);
            ++written;
        } while (*head != '\0');
    }

    return written;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0084cde0, nfs::net::BroadcastRegistry::FormatRecords);
NFS_DIAGNOSTIC_CODE(0x0084cde0, nfs::net::BroadcastRegistry::FormatRecords);
