#include "game/net/parameters/parameter_text_reader.h"
#include "core/hook.h"

namespace nfs::net {
namespace {

// The description and output records remain borrowed. Store order matters when
// record bytes overlap the next description byte. Read the next byte last.
struct FieldLayoutRead {
    const char* spec;
    ParameterTextReader::Field* records;
    int count = 0;
    int offset = 0;

    int ReadWidth() {
        int width = 0;
        signed char c = static_cast<signed char>(*spec);
        if (c >= '0') {
            while (c <= '9') {
                width = width * 10 + (c & 0xf);
                ++spec;
                c = static_cast<signed char>(*spec);
                if (c < '0') {
                    break;
                }
            }
        }
        return width;
    }

    bool StoreField(int width) {
        const char letter = *spec;
        bool counted = true;
        if (letter == 'l') {
            records[count].offset = offset;
            records[count].kind = 'l';
            offset += 4;
        } else if (letter == 'b') {
            records[count].offset = offset;
            records[count].kind = 'b';
            offset += 1;
        } else if (letter == 'w') {
            records[count].offset = offset;
            records[count].kind = 'w';
            offset += 2;
        } else if (letter == 's' && width > 0) {
            records[count].kind = 's';
            records[count].offset = offset;
            offset += width;
        } else if (letter == 'a') {
            records[count].kind = 'a';
            records[count].offset = offset;
            if (width == 0) {
                width = 1;
            }
            offset += width;
        } else {
            counted = false;
        }
        return counted;
    }

    bool Advance() {
        const char next = spec[1];
        ++spec;
        if (next == '*') {
            --spec;
        }
        return *spec != '\0';
    }
};

// The name is a borrowed half-open range; copying still reads its bytes live.
struct BorrowedEntryHead {
    const char* begin;
    const char* end;
};

// The destination and selected input remain borrowed throughout the copy.
struct FieldValueCopy {
    char* out;
    int taken = 1;

    __attribute__((optimize("no-tree-loop-distribute-patterns")))
    void CopyPlain(const char* plain, int limit) {
        if (limit > 1) {
            while (*plain != '\0') {
                ++out;
                out[-1] = *plain;
                ++plain;
                ++taken;
                if (taken >= limit) {
                    break;
                }
            }
        }
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns")))
    void CopyQuoted(const char* quoted, int limit) {
        unsigned char threshold = 0x21u;
        if (limit > 1) {
            for (;;) {
                const unsigned char c = static_cast<unsigned char>(*quoted);
                if (c < threshold) {
                    break;
                }
                threshold ^= (c == '"') ? 1u : 0u;
                ++out;
                out[-1] = static_cast<char>(c);
                ++quoted;
                ++taken;
                if (taken >= limit) {
                    break;
                }
            }
        }
    }

    int Finish() {
        *out = '\0';
        return taken - 1;
    }
};

struct FirstValueSearch {
    const char* text;
    const char* here;
    char c;

    explicit FirstValueSearch(const char* input) : text(input), here(input) {}

    bool LocateEquals() {
        c = *here;
        if (c == '\0') {
            return false;
        }

        for (;;) {
            if (c == '=') {
                if (here == text) {
                    break;
                }
                if (static_cast<unsigned char>(here[-1]) <= 0x20u) {
                    break;
                }
            }
            c = here[1];
            ++here;
            if (c == '\0') {
                return false;
            }
        }

        return true;
    }

    const char* SkipValueBlanks() {
        for (;;) {
            c = here[1];
            ++here;
            if (c == '\0') {
                return here;
            }
            if (static_cast<unsigned char>(c) > 0x20u) {
                return here;
            }
        }
    }
};

struct FirstNameCopy {
    const char* text;
    char* destination;
    BorrowedEntryHead head;
    int written = 0;

    FirstNameCopy(const char* input, char* output)
        : text(input), destination(output) {}

    bool PrepareDestination(int capacity) {
        if (capacity > 0) {
            *destination = '\0';
        }
        if (text == nullptr) {
            return false;
        }
        if (*text == '\0') {
            return false;
        }

        return true;
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns")))
    bool LocateEquals() {
        head.end = text;
        while (*head.end != '=') {
            if (head.end[1] == '\0') {
                return false;
            }
            ++head.end;
        }

        return true;
    }

    bool AcceptEntry() {
        if (static_cast<unsigned char>(head.end[1]) < 0x20u &&
            static_cast<unsigned char>(head.end[-1]) <= 0x20u) {
            return false;
        }

        return true;
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns")))
    void LocateHead() {
        head.begin = head.end;
        if (head.end != text) {
            while (static_cast<unsigned char>(head.begin[-1]) > 0x20u) {
                --head.begin;
                if (head.begin == text) {
                    break;
                }
            }
        }
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns")))
    int Copy(int capacity) {
        const char* start = head.begin;
        const char* const mark = head.end;
        if (start != mark) {
            char* out = destination;
            while (1 + static_cast<int>(out - destination) < capacity) {
                *out = *start;
                ++written;
                ++out;
                ++start;
                if (start == mark) {
                    break;
                }
            }
        }
        destination[written] = '\0';
        return written;
    }
};

struct HeadNameSplit {
    const char* text;
    const char* here;
    BorrowedEntryHead head;

    explicit HeadNameSplit(const char* input) : text(input), here(input) {}

    __attribute__((optimize("no-tree-loop-distribute-patterns")))
    bool SkipQuotedRun() {
        if (*here == '"') {
            char c = here[1];
            ++here;
            if (c == '\0') {
                return false;
            }
            while (c != '"') {
                c = here[1];
                ++here;
                if (c == '\0') {
                    return false;
                }
            }
        }

        return true;
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns")))
    bool LocateEquals() {
        if (*here == '\0') {
            return false;
        }
        while (*here != '=') {
            const char c = here[1];
            ++here;
            if (c == '\0') {
                return false;
            }
        }

        return true;
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns")))
    void LocateHead() {
        const char* const equals = here;
        const char* back = equals;
        if (back != text) {
            while (static_cast<unsigned char>(*back) > 0x20u) {
                --back;
                if (back == text) {
                    break;
                }
            }
        }
        if (static_cast<unsigned char>(*back) <= 0x20u) {
            ++back;
        }

        head = {back, equals};
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns")))
    const char* Copy(char* destination, int limit) {
        const char* back = head.begin;
        const char* const equals = head.end;
        char* out = destination;
        int left = limit;
        while (back < equals && left > 0) {
            *out = *back;
            ++out;
            ++back;
            --left;
        }
        *out = '\0';
        return equals + 1;
    }
};

}  // namespace

// 0x0083C120. The same first value, with a fallback when there is none. The
// three arguments in the middle are never read; the original takes them and
// leaves them on the stack for its caller, so they are spelled out here to
// keep the frame the same width.
const char* ParameterTextReader::FindFirstValueOrDefault(const char* text, int, int, int,
                                       const char* fallback) {
    const char* const found = ParameterTextReader::FindFirstValue(text);
    return found != nullptr ? found : fallback;
}

// 0x0083C400. A star repeats the same field until room is exhausted.
int ParameterTextReader::ReadFieldLayout(const char* spec, Field* records, int room) {
    FieldLayoutRead read{spec, records};
    if (*read.spec == '\0') {
        return read.count;
    }
    for (;;) {
        if (read.count >= room) {
            break;
        }
        const int width = read.ReadWidth();
        if (read.StoreField(width)) {
            ++read.count;
        }
        if (!read.Advance()) {
            break;
        }
    }
    return read.count;
}

// 0x0083A8F0. Quotes remain in the output; they toggle whether blanks end it.
int ParameterTextReader::CopyField(const char* quoted, char* destination,
                                  int limit, const char* plain) {
    if (quoted == nullptr && plain == nullptr) {
        return -1;
    }
    FieldValueCopy copy{destination};
    if (quoted == nullptr) {
        copy.CopyPlain(plain, limit);
    } else {
        copy.CopyQuoted(quoted, limit);
    }
    return copy.Finish();
}

const char* ParameterTextReader::FindFirstValue(const char* text) {
    FirstValueSearch search{text};
    if (!search.LocateEquals()) return nullptr;
    return search.SkipValueBlanks();
}

int ParameterTextReader::CopyFirstName(const char* text, char* destination,
                                       int capacity) {
    FirstNameCopy copy{text, destination};
    if (!copy.PrepareDestination(capacity)) return copy.written;
    if (!copy.LocateEquals()) return copy.written;
    if (!copy.AcceptEntry()) return copy.written;
    copy.LocateHead();
    return copy.Copy(capacity);
}

const char* ParameterTextReader::SplitHeadName(const char* text, char* destination,
                                               int limit) {
    if (text == nullptr) return nullptr;
    if (*text == '\0') return nullptr;
    HeadNameSplit split{text};
    if (!split.SkipQuotedRun()) return nullptr;
    if (!split.LocateEquals()) return nullptr;
    split.LocateHead();
    return split.Copy(destination, limit);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083a8b0, nfs::net::ParameterTextReader::FindFirstValue);
NFS_DIAGNOSTIC_CODE(0x0083a8b0, nfs::net::ParameterTextReader::FindFirstValue);
NFS_BIND_CODE(0x0083c2d0, nfs::net::ParameterTextReader::CopyFirstName);
NFS_DIAGNOSTIC_CODE(0x0083c2d0, nfs::net::ParameterTextReader::CopyFirstName);
NFS_BIND_CODE(0x0083c370, nfs::net::ParameterTextReader::SplitHeadName);
NFS_DIAGNOSTIC_CODE(0x0083c370, nfs::net::ParameterTextReader::SplitHeadName);
NFS_BIND_CODE(0x0083a8f0, nfs::net::ParameterTextReader::CopyField);
NFS_DIAGNOSTIC_CODE(0x0083a8f0, nfs::net::ParameterTextReader::CopyField);

NFS_BIND_CODE(0x0083c120, nfs::net::ParameterTextReader::FindFirstValueOrDefault);
NFS_DIAGNOSTIC_CODE(0x0083c120, nfs::net::ParameterTextReader::FindFirstValueOrDefault);
NFS_BIND_CODE(0x0083c400, nfs::net::ParameterTextReader::ReadFieldLayout);
NFS_DIAGNOSTIC_CODE(0x0083c400, nfs::net::ParameterTextReader::ReadFieldLayout);
