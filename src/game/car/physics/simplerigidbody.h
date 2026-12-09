#pragma once

#include <cstddef>
#include <cstdint>
#include "core/original.h"

namespace nfs::car {
using SimpleBodyTableWord = std::uintptr_t;
void* Create_6b79c0(void*);

// Each row stores contact bits for one simple rigid body.
struct SimpleBodyContactRow {
    unsigned words[6];
    static void NFS_THISCALL MarkIndex(SimpleBodyContactRow*, unsigned index);
};
static_assert(sizeof(SimpleBodyContactRow) == 24);

// The factory copies nine DWORDs. The fourth word is intentionally unwritten.
struct __attribute__((may_alias)) SimpleBodyConfiguration {
    unsigned unk_00[3];
    unsigned char unk_0c[4];
    const unsigned* firstVector;
    const unsigned* secondVector;
    const unsigned* thirdVector;
    void* matrix;
    unsigned unk_20;
    unsigned unk_24;
};

// Whole-object view; the interfaces at +0x48 and +0x50 remain external owners.
struct __attribute__((may_alias)) SimpleRigidBody {
    union { volatile SimpleBodyTableWord table; SimpleBodyTableWord field_0; };
    unsigned char pad_4[4];
    union { volatile SimpleBodyTableWord secondaryTable; SimpleBodyTableWord field_8; };
    unsigned char pad_c[0x3c];
    union { volatile SimpleBodyTableWord firstInterfaceTable; SimpleBodyTableWord field_48; };
    union { void* volatile firstInterfaceOwner; unsigned char pad_4c[4]; };
    union { volatile SimpleBodyTableWord secondInterfaceTable; SimpleBodyTableWord field_50; };
    union {
        struct {
            void* volatile secondInterfaceOwner;
            void* volatile next;
            void* volatile previous;
        };
        unsigned char pad_54[0xc];
    };
    union { void* volatile arenaHolder; void* field_60; };

    SimpleRigidBody* Initialize(void* source, const SimpleBodyConfiguration* configuration);
    void Destroy();
    SimpleRigidBody* Delete(const unsigned& flags);
    static SimpleRigidBody* Create(void* parameters);

    static void SimulateAllEncoded(unsigned stepBits);

    // Entry borrows its actual step word; callbacks may change that cell.
    static void NFS_THISCALL MarkSweptContactsEntry(SimpleRigidBody*, unsigned stepBits);
    void MarkSweptContacts(const unsigned& stepBits);
    static void NFS_THISCALL MarkPairContactsEntry(SimpleRigidBody*, SimpleRigidBody*);

private:
    friend struct BodySimulationEntries;
    static void SimulateAllArgument(const unsigned& stepBits);
    struct PairContacts;
    struct Lifetime;
    struct Allocation;
    SimpleRigidBody* InitializeArguments(void* const& source, const void* const& configuration);
    static SimpleRigidBody* CreateArgument(void*& parameters);
    static void Construct(void*);
    static void Destruct(void*);
    static void ReleaseCredit(void*);
    static void ReleaseRemaining(void*);
    static void AllocateAndConstruct(void*);
    static void ReleaseAllocation(void*);
    friend void* Create_6b79c0(void*);
};

#if defined(__i386__)
static_assert(sizeof(SimpleBodyConfiguration) == 0x28);
static_assert(offsetof(SimpleBodyConfiguration, firstVector) == 0x10);
static_assert(offsetof(SimpleBodyConfiguration, matrix) == 0x1c);
static_assert(offsetof(SimpleRigidBody, field_0) == 0x0);
static_assert(offsetof(SimpleRigidBody, field_8) == 0x8);
static_assert(offsetof(SimpleRigidBody, field_48) == 0x48);
static_assert(offsetof(SimpleRigidBody, firstInterfaceOwner) == 0x4c);
static_assert(offsetof(SimpleRigidBody, field_50) == 0x50);
static_assert(offsetof(SimpleRigidBody, secondInterfaceOwner) == 0x54);
static_assert(offsetof(SimpleRigidBody, next) == 0x58);
static_assert(offsetof(SimpleRigidBody, previous) == 0x5c);
static_assert(offsetof(SimpleRigidBody, field_60) == 0x60);
static_assert(sizeof(SimpleRigidBody) == 0x64);
#endif

}  // namespace nfs::car
