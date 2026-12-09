#include "core/original_data/shared/text_tokens.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/string/parameter_byte_maps.h"
#include "game/string/formatting/formatter.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"


namespace nfs::net {
namespace {

// A lookup borrows both strings. The head has its own folded comparison;
// subsequent entries are located from their equals sign using that name length.
// An empty candidate name aborts the scan, while a longer-name suffix is skipped.
// Separator comparisons stay unsigned through the unsigned-byte cursors.
struct NamedValueLookup {
    enum class HeadMatch { Exhausted, Matched, Scan };

    const unsigned char* upper;
    const unsigned char* start;
    const unsigned char* here;
    unsigned length;

    NamedValueLookup(const char* text, const char* name)
        : upper(::nfs::str::parameter_bytes::UppercaseValues()), start(reinterpret_cast<const unsigned char*>(name)),
          here(reinterpret_cast<const unsigned char*>(text)) {}

    HeadMatch CompareHead() {
        const unsigned char* key = start;
        unsigned char differs = 0;
        for (;;) {
            const unsigned char c = *here;
            if (c == 0) {
                return HeadMatch::Exhausted;
            }
            differs = static_cast<unsigned char>(differs |
                                                 (upper[key[0]] ^ upper[c]));
            const unsigned char next = key[1];
            ++here;
            ++key;
            if (next == 0) {
                break;
            }
        }
        length = static_cast<unsigned>(key - start);

        if (differs == 0 && *here == '=') {
            return HeadMatch::Matched;
        }

        return HeadMatch::Scan;
    }

    const char* ValueAfterEquals() const {
        return reinterpret_cast<const char*>(here + 1);
    }

    const char* ScanEntries() {
        if (*here == 0) {
            return nullptr;
        }
        unsigned char c = here[1];
        ++here;
        if (c == 0) {
            return nullptr;
        }
        for (;;) {
            if (c == '=') {
                if (here[-1] <= ' ') {
                    return nullptr;
                }
                const unsigned char* const candidate = here - length;
                if (candidate[-1] <= ' ') {
                    // The name's terminator stops this: it folds to zero and the
                    // '=' standing in the same place does not, so the walk can
                    // never run off either string.
                    unsigned taken = 0;
                    while (upper[candidate[taken]] == upper[start[taken]]) {
                        ++taken;
                    }
                    if (candidate + taken == here) {
                        return reinterpret_cast<const char*>(here + 1);
                    }
                }
            }
            c = here[1];
            ++here;
            if (c == 0) {
                return nullptr;
            }
        }
    }
};

// Keep the original unbounded append into the private 0x100-byte key.
struct JoinedParameterKey {
    char bytes[0x100];
    char* out = bytes;

    __attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
    void Append(const char* part) {
        while (*part != '\0') {
            *out = *part;
            ++out;
            ++part;
        }
    }

    const char* Terminate() {
        *out = '\0';
        return bytes;
    }
};

}  // namespace

const char* ParameterLookup::Find(const char* text, const char* name) {
    if (text == nullptr) return nullptr;
    if (name == nullptr) return nullptr;
    NamedValueLookup lookup{text, name};
    if (lookup.start[0] == 0) return nullptr;
    const auto head = lookup.CompareHead();
    if (head == NamedValueLookup::HeadMatch::Exhausted) return nullptr;
    if (head == NamedValueLookup::HeadMatch::Matched) return lookup.ValueAfterEquals();
    return lookup.ScanEntries();
}

const char* ParameterLookup::FindJoined(const char* text, const char* head,
                                       const char* tail) {
    if (head == nullptr) return Find(text, tail);
    if (tail == nullptr) return Find(text, head);
    JoinedParameterKey key;
    key.Append(head);
    key.Append(tail);
    return Find(text, key.Terminate());
}

const char* ParameterLookup::FindNumbered(const char* text, const char* head,
                                         int index) {

    char key[0x100];
    ::nfs::str::format::PrintfFormatter::PrintBuffer(
        key, reinterpret_cast<const char*>(NFS_AT(numberedNameFormat)), head, index);
    return ParameterLookup::Find(text, key);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083a670, nfs::net::ParameterLookup::Find);
NFS_DIAGNOSTIC_CODE(0x0083a670, nfs::net::ParameterLookup::Find);
NFS_BIND_CODE(0x0083a770, nfs::net::ParameterLookup::FindJoined);
NFS_DIAGNOSTIC_CODE(0x0083a770, nfs::net::ParameterLookup::FindJoined);
NFS_BIND_CODE(0x0083a850, nfs::net::ParameterLookup::FindNumbered);
NFS_DIAGNOSTIC_CODE(0x0083a850, nfs::net::ParameterLookup::FindNumbered);
