#pragma once

namespace nfs::net {

class ParameterTextReader {
public:
    // Eight-byte field descriptions: kind first, then the byte offset.
    struct Field {
        int kind;
        int offset;
    };
    static_assert(sizeof(Field) == 8);
    static_assert(__builtin_offsetof(Field, kind) == 0);
    static_assert(__builtin_offsetof(Field, offset) == 4);
    static int ReadFieldLayout(const char* spec, Field* records, int room)
        __attribute__((force_align_arg_pointer));
    // The three unused words remain part of the canonical five-word packet.
    static const char* FindFirstValueOrDefault(const char* text, int, int, int,
                                              const char* fallback)
        __attribute__((force_align_arg_pointer));
    static const char* FindFirstValue(const char* text);
    static int CopyField(const char* quoted, char* destination, int limit,
                         const char* plain)
        __attribute__((force_align_arg_pointer,
                       optimize("no-tree-loop-distribute-patterns")));
    static int CopyFirstName(const char* text, char* destination, int capacity)
        __attribute__((optimize("no-tree-loop-distribute-patterns")));
    static const char* SplitHeadName(const char* text, char* destination, int limit)
        __attribute__((optimize("no-tree-loop-distribute-patterns")));
};

}  // namespace nfs::net
