#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

struct ParameterRemoval {
    char* text;
    const char* found;
    char* cut;
    const char* tail;

    explicit ParameterRemoval(char* destination) : text(destination) {}

    bool LocateValue(const char* name) {
        found = ::nfs::net::ParameterLookup::Find(text, name);
        return found != nullptr;
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns")))
    void LocateCut() {
        cut = const_cast<char*>(found);
        if (cut != text) {
            while (static_cast<unsigned char>(cut[-1]) > 0x20u) {
                --cut;
                if (cut == text) {
                    break;
                }
            }
        }
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns")))
    void LocateTail() {
        const char* here = found;
        tail = here;
        if (static_cast<unsigned char>(*here) >= 0x20u) {
            for (;;) {
                const unsigned char c = static_cast<unsigned char>(*here);
                if (c == '=') {
                    break;
                }
                if (c == 0x20u) {
                    tail = here;
                }
                ++here;
                if (static_cast<unsigned char>(*here) < 0x20u) {
                    break;
                }
            }
            if (*here != '=') {
                tail = here;
            }
        }

        while (*tail != '\0' && static_cast<unsigned char>(*tail) <= 0x20u) {
            ++tail;
        }
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns")))
    void SlideTail() {
        while (*tail != '\0') {
            *cut = *tail;
            ++cut;
            ++tail;
        }
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns")))
    int Publish() {
        if (cut != text) {
            while (static_cast<unsigned char>(cut[-1]) <= 0x20u) {
                --cut;
                if (cut == text) {
                    break;
                }
            }
        }
        *cut = '\0';
        return 0;
    }
};

struct ParameterRename {
    char* text;
    const char* replacement;
    const char* found;
    char* equals;
    char* start;
    int shift;

    ParameterRename(char* destination, const char* spelling)
        : text(destination), replacement(spelling) {}

    bool LocateValue(const char* name) {
        found = ::nfs::net::ParameterLookup::Find(text, name);
        return found != nullptr;
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
    void LocateName() {
        equals = const_cast<char*>(found);
        if (equals[-1] == ' ') {
            --equals;
        }
        --equals;

        start = equals;
        if (equals != text) {
            while (static_cast<unsigned char>(start[-1]) > 0x20u) {
                --start;
                if (start == text) {
                    break;
                }
            }
        }
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
    void MeasureReplacement() {
        int length = 0;
        while (replacement[length] != '\0') {
            ++length;
        }
        shift = length - static_cast<int>(equals - start);
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
    bool SlideTail(int capacity) {
        if (shift < 0) {
            char* here = equals;
            while (*here != '\0') {
                here[shift] = *here;
                ++here;
            }
            here[shift] = '\0';
        } else if (shift > 0) {
            char* end = equals;
            while (*end != '\0') {
                ++end;
            }
            if (static_cast<int>(end - text) >= capacity - shift) {
                return false;
            }
            ++end;
            for (char* from = end; from >= equals; --from) {
                from[shift] = *from;
            }
        }

        return true;
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
    int PublishReplacement() {
        while (*replacement != '\0') {
            *start = *replacement;
            ++start;
            ++replacement;
        }
        return 0;
    }
};

}  // namespace

// 0x0083A560. Set the separator the whole layer writes between entries and
// answer the one that was there. The width beside it is one for a newline and
// zero for anything else -- a separator that is not a newline is remembered but
// never written, which is what every `width != 0` test in this file is asking
// about.
unsigned char ParameterTextEditor::SetSeparator(char separator) {
    const unsigned char previous = Global<unsigned char>(NFS_AT(data_0090D2D0, 0x40));
    NFS_OBJ(data_0090D2D0, .field_00[64]) = separator;
    Global<int>(NFS_AT(data_0090D314)) = (separator == '\n') ? 1 : 0;
    return previous;
}


int ParameterTextEditor::TrimLastControl(char* end, char* start) {
    auto* cursor = reinterpret_cast<volatile unsigned char*>(end);
    const auto* const begin = reinterpret_cast<const volatile unsigned char*>(start);
    while (cursor != begin) {
        --cursor;
        if (*cursor < 0x20u) {
            if (*cursor == '\n') {
                cursor[1] = 0;
                return -1;
            }
            break;
        }
    }
    *cursor = 0;
    return -1;
}

int ParameterTextEditor::FinishIncoming(char* cursor, volatile unsigned* cells) {
    if (Global<volatile int>(NFS_AT(data_0090D314)) != 0 && cells[1] != 0) {
        const volatile char& separator = NFS_OBJ(data_0090D2D0, .field_00[64]);
        *cursor = separator;
        ++cursor;
    }
    // The separator can overlap the native start argument; read it afterward,
    // but before writing the terminator.
    const unsigned start = cells[0];
    *cursor = 0;
    return __builtin_bit_cast(int, reinterpret_cast<unsigned>(cursor) - start);
}

int ParameterTextEditor::Finish(char* cursor, char* start, int separate) {
    volatile unsigned cells[]{reinterpret_cast<unsigned>(start), static_cast<unsigned>(separate)};
    return FinishIncoming(cursor, cells);
}

int ParameterTextEditor::TrimLastControlEntry() {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 8(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&TrimLastControl) : "eax", "ecx", "edx", "memory", "cc");
}

int ParameterTextEditor::FinishEntry(char*, int) {
    asm volatile("lea 4(%%esp),%%edx\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 8(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&FinishIncoming) : "eax", "ecx", "edx", "memory", "cc");
}

int ParameterTextEditor::Remove(char* text, const char* name) {
    ParameterRemoval edit{text};
    if (!edit.LocateValue(name)) return -1;
    edit.LocateCut();
    edit.LocateTail();
    edit.SlideTail();
    return edit.Publish();
}

int ParameterTextEditor::Rename(char* text, int capacity, const char* name,
                                const char* replacement) {
    ParameterRename edit{text, replacement};
    if (!edit.LocateValue(name)) return -1;
    edit.LocateName();
    edit.MeasureReplacement();
    if (!edit.SlideTail(capacity)) return -1;
    return edit.PublishReplacement();
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083c4e0, nfs::net::ParameterTextEditor::Remove);
NFS_DIAGNOSTIC_CODE(0x0083c4e0, nfs::net::ParameterTextEditor::Remove);
NFS_BIND_CODE(0x0083c580, nfs::net::ParameterTextEditor::Rename);
NFS_DIAGNOSTIC_CODE(0x0083c580, nfs::net::ParameterTextEditor::Rename);

NFS_BIND_CODE(0x0083a560, nfs::net::ParameterTextEditor::SetSeparator);
NFS_DIAGNOSTIC_CODE(0x0083a560, nfs::net::ParameterTextEditor::SetSeparator);
NFS_BIND_CODE(0x0083a500, nfs::net::ParameterTextEditor::TrimLastControlEntry);
NFS_DIAGNOSTIC_CODE(0x0083a500, nfs::net::ParameterTextEditor::TrimLastControlEntry);
NFS_BIND_CODE(0x0083a530, nfs::net::ParameterTextEditor::FinishEntry);
NFS_DIAGNOSTIC_CODE(0x0083a530, nfs::net::ParameterTextEditor::FinishEntry);
