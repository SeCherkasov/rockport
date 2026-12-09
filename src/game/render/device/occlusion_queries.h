#pragma once

#include <cstddef>

namespace nfs::render {

// Proven prefix of the query owner; the probe's numerical fields remain raw.
struct __attribute__((may_alias)) OcclusionQueryState {
    unsigned volatile unk_00;
    unsigned volatile unk_04;
    unsigned volatile unk_08;
    unsigned volatile unk_0c;
    unsigned char volatile unk_10;
    unsigned char unk_11[3];
    unsigned volatile unk_14;
    unsigned volatile unk_18;
    unsigned volatile unk_1c;
    unsigned volatile unk_20;
    void* volatile queries[4];
};
static_assert(offsetof(OcclusionQueryState, queries) == 0x24);
static_assert(sizeof(OcclusionQueryState) == 0x34);

// The sun flare passes the whole probe to the legacy update entry. Its query
// slots are a prefix; the unclassified tail remains part of the same object.
struct __attribute__((may_alias)) SceneOcclusionProbe {
    OcclusionQueryState occlusion;
    unsigned char probeState[0x76c];

    static SceneOcclusionProbe& Global();
};
static_assert(offsetof(SceneOcclusionProbe, occlusion) == 0);
static_assert(offsetof(SceneOcclusionProbe, probeState) == 0x34);
static_assert(sizeof(SceneOcclusionProbe) == 0x7a0);

class OcclusionQueries final {
public:
    static OcclusionQueryState& Global();
    static void Initialize(OcclusionQueryState&);
    static void Release(OcclusionQueryState&);
};

}  // namespace nfs::render
