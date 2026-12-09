#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::file {
struct __attribute__((may_alias)) LzMatchNode {
    int position;
    const unsigned char* text;
    LzMatchNode* previous;
    LzMatchNode* next;
};
struct LzMatchArguments;

// A ring of match slots linked into 8192 three-byte hash buckets.
struct __attribute__((may_alias)) LzMatchIndex {
    LzMatchNode* nodes;
    LzMatchNode** buckets;
    int capacity;

    static unsigned NFS_THISCALL Hash(const unsigned char* key);
    static LzMatchNode* NFS_THISCALL Rebind(LzMatchIndex* index,
        const unsigned char* text, int position);
    static LzMatchNode* RebindIncoming(LzMatchIndex* index,
        volatile LzMatchArguments& incoming);
    static LzMatchNode* NFS_THISCALL BucketHead(LzMatchIndex* index,
        const unsigned char* key);
};
static_assert(sizeof(LzMatchNode) == 16);
static_assert(offsetof(LzMatchNode, position) == 0);
static_assert(offsetof(LzMatchNode, text) == 4);
static_assert(offsetof(LzMatchNode, previous) == 8);
static_assert(offsetof(LzMatchNode, next) == 12);
static_assert(sizeof(LzMatchIndex) == 12);
static_assert(offsetof(LzMatchIndex, nodes) == 0);
static_assert(offsetof(LzMatchIndex, buckets) == 4);
static_assert(offsetof(LzMatchIndex, capacity) == 8);
} // namespace nfs::file
