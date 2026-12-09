#pragma once

#include "core/original.h"
#include <cstddef>
#include <cstdint>

namespace nfs::car {
struct RigidBodyState;
class RigidBodyGeometry;
struct RigidBodyPrimitive;
struct RigidBodyPrimitiveList;

// Values passed to a primitive's own physical constructor. The two vectors
// contain float representations; orientation and context remain raw words.
struct RigidBodyPrimitiveParameters {
    const float* dimensions;
    const float* offset;
    const unsigned* surface;
    unsigned kind;
    const unsigned* orientation;
    unsigned flags;
    const unsigned* context;
};

RigidBodyPrimitive* NFS_THISCALL InitializePrimitive(
    RigidBodyPrimitive*, const float*, const float*, const unsigned*, unsigned,
    const unsigned*, unsigned, const unsigned*);
bool NFS_THISCALL SetCollision_68b8b0(void*, void*, void*);
unsigned NFS_THISCALL AddPrimitive(RigidBodyPrimitiveList*, const float*,
    const float*, const unsigned*, unsigned, const unsigned*, unsigned,
    const unsigned*);

struct __attribute__((may_alias)) RigidBodyPrimitive {
    union {
        struct {
            RigidBodyPrimitive* next;
            RigidBodyPrimitive* previous;
            unsigned orientation[4];
            union { float dimensions[3]; unsigned dimensionWords[3]; };
        };
        unsigned char pad_0[0x24];
    };
    union { unsigned kind; unsigned field_24; };
    union { float offset[3]; unsigned offsetWords[3]; };
    unsigned contextWord;
    union { float previousCenter[3]; unsigned previousCenterWords[3]; };
    unsigned flags;
    std::uintptr_t surfaceCollection;

    RigidBodyPrimitive* Initialize(RigidBodyPrimitiveParameters parameters);
    bool SetCollision(RigidBodyState* state, void* geometry);

private:
    RigidBodyPrimitive* InitializeArguments(const float* const& dimensions,
        const float* const& offset, const unsigned* const& surface,
        const unsigned& kind, const unsigned* const& orientation,
        const unsigned& flags, const unsigned* const& context);
    bool SetCollisionArguments(void* const& state, void* const& geometry);
    friend RigidBodyPrimitive* NFS_THISCALL InitializePrimitive(
        RigidBodyPrimitive*, const float*, const float*, const unsigned*, unsigned,
        const unsigned*, unsigned, const unsigned*);
    friend bool NFS_THISCALL SetCollision_68b8b0(void*, void*, void*);
};
#if defined(__i386__)
static_assert(sizeof(RigidBodyPrimitive) == 0x4c);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyPrimitive, next) == 0);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyPrimitive, previous) == 4);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyPrimitive, orientation) == 8);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyPrimitive, dimensions) == 0x18);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyPrimitive, field_24) == 0x24);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyPrimitive, offset) == 0x28);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyPrimitive, contextWord) == 0x34);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyPrimitive, previousCenter) == 0x38);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyPrimitive, flags) == 0x44);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyPrimitive, surfaceCollection) == 0x48);
#endif

struct __attribute__((may_alias)) RigidBodyPrimitiveList {
    union { RigidBodyPrimitive* next; unsigned char* field_0; };
    union { RigidBodyPrimitive* previous; unsigned char* field_4; };
    union { float radius; float field_8; };
    union { unsigned count; int field_c; };

    bool Add(RigidBodyPrimitiveParameters parameters);
    // Clear only owns linked blocks. Native leaves radius and count unchanged.
    void Clear();

private:
    unsigned AddWord(RigidBodyPrimitiveParameters parameters);
    unsigned AddArguments(const float*& dimensions, const float*& offset,
        const unsigned* const& surface, const unsigned& kind,
        const unsigned* const& orientation, const unsigned& flags,
        const unsigned* const& context);
    friend class RigidBodyGeometry;
    friend unsigned NFS_THISCALL AddPrimitive(RigidBodyPrimitiveList*, const float*,
        const float*, const unsigned*, unsigned, const unsigned*, unsigned,
        const unsigned*);
};
#if defined(__i386__)
static_assert(sizeof(RigidBodyPrimitiveList) == 0x10);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyPrimitiveList, field_0) == 0);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyPrimitiveList, field_4) == 4);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyPrimitiveList, field_8) == 8);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyPrimitiveList, field_c) == 0xc);
#endif
}  // namespace nfs::car
