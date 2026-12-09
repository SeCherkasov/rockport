#pragma once

#include "core/original.h"
#include <cstddef>
#include <cstdint>

namespace nfs::car {
struct ArticulationBindingEntries;
struct ArticulationRegistryEntries;
struct ArticulationMembershipEntries;

struct ArticulationLink {
    ArticulationLink* volatile next;
    ArticulationLink* volatile previous;
};

struct ArticulationAnchor {
    volatile std::uintptr_t table;
    volatile unsigned pointWords[3];
    void* volatile body;
    volatile unsigned char fixed;
    unsigned char unk_15[3];
};

struct ArticulationPayloadNode {
    ArticulationPayloadNode* volatile next;
    ArticulationPayloadNode* volatile previous;
    void* volatile payload;
};

// Native table89542C and allocation4C. Anchors retain raw point words; the
// existing solver owns their numerical interpretation.
struct ArticulationBinding {
    volatile unsigned table;
    ArticulationLink registryLink;
    ArticulationAnchor first;
    ArticulationAnchor second;
    volatile unsigned key;
    unsigned unk_40;
    ArticulationPayloadNode* volatile payloadHead;
    volatile unsigned payloadCount;

    static void* NFS_THISCALL Construct(ArticulationBinding*, void*, const void*,
                                        void*, const void*, unsigned);
    static void NFS_THISCALL Destroy(ArticulationBinding*);
    static void* NFS_THISCALL Delete(void* storage, unsigned flags);
    static void NFS_THISCALL AddTwoAngleJoint(ArticulationBinding*, void* firstBody,
                                              const void* matrix,
                                              unsigned firstLimitWord,
                                              unsigned secondLimitWord,
                                              const float* axis, unsigned tag);

private:
    friend struct ArticulationBindingEntries;
    void InitializeAnchors(volatile unsigned* incoming, const void* firstPoint);
    void InitializePayloadList();
    void ReleasePayloads(ArticulationPayloadNode*, ArticulationPayloadNode*);
    void ResetPayloadRing(ArticulationPayloadNode*);
    struct Destruction;
    struct JointCreation;
};

struct ArticulationRegistry {
    static unsigned JoinAtWorldPoint(void* first, void* second,
                                     const float* worldPoint, unsigned flags);
    static unsigned char BuildNamedHitch(void* owner, unsigned ownerKey,
                                          void* subject, unsigned subjectKey,
                                          float* ownerPoint, float* subjectPoint,
                                          unsigned flags);
    static bool IsJoined(void* body);
    static bool ContainsPair(void* firstBody, void* secondBody);
    static void Visit();
    static void Release(void* body);
    static int InitializeAtStartup();
    static void* Create(void*, const void*, void*, const void*, unsigned);
    static void Forward(void* key, void* body, const void* matrix,
                        unsigned angleWord, unsigned againWord,
                        const void* axis, unsigned kind);

private:
    friend struct ArticulationRegistryEntries;
    friend struct ArticulationMembershipEntries;
    struct Membership;
    static ArticulationBinding* First();
    static ArticulationBinding* End();
    static ArticulationBinding* Next(ArticulationBinding*);
    static void Unlink(ArticulationBinding*);
    static void LinkAtTail(ArticulationBinding*);
    static void ReleaseBody(void*);
    static void Clear(ArticulationLink* sentinel);
    struct Creation;
    struct WorldJoin;
    struct NamedHitch;
};

#if defined(__i386__)
static_assert(sizeof(ArticulationLink) == 8);
static_assert(sizeof(ArticulationAnchor) == 0x18);
static_assert(sizeof(ArticulationPayloadNode) == 0xc);
static_assert(offsetof(ArticulationBinding, registryLink) == 4);
static_assert(offsetof(ArticulationBinding, first) == 0xc);
static_assert(offsetof(ArticulationBinding, second) == 0x24);
static_assert(offsetof(ArticulationBinding, key) == 0x3c);
static_assert(offsetof(ArticulationBinding, payloadHead) == 0x44);
static_assert(offsetof(ArticulationBinding, payloadCount) == 0x48);
static_assert(sizeof(ArticulationBinding) == 0x4c);
#endif
} // namespace nfs::car
