#pragma once

namespace nfs::net {

// Named values borrow their source text. Composite keys keep the existing
// temporary 0x100-byte representation and formatting policy.
class ParameterLookup {
public:
    static const char* Find(const char* text, const char* name);
    static const char* FindJoined(const char* text, const char* head, const char* tail)
        __attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")));
    static const char* FindNumbered(const char* text, const char* head, int index);
};

}  // namespace nfs::net
