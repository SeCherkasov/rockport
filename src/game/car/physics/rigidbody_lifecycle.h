#pragma once

#include <cstddef>

namespace nfs::car {

struct RigidBodyConfiguration;
struct __attribute__((may_alias)) RigidBodyParameterRecord {
    const void* name;
    unsigned type;
    const RigidBodyConfiguration* configuration;
};
#if defined(__i386__)
static_assert(offsetof(RigidBodyParameterRecord, type) == 4);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyParameterRecord, configuration) == 8);
#endif

// Borrowed construction inputs; the surrounding parameter record remains external.
struct __attribute__((may_alias)) RigidBodyParameters {
    union { unsigned unknown_00; RigidBodyParameterRecord* record; };
    void* interfaceOwner;
};

struct __attribute__((may_alias)) RigidBodyConfiguration {
    unsigned char unknown_00[0x10];
    const unsigned* position;
    const unsigned* velocity;
    const unsigned* angularVelocity;
    const float* orientation;
    unsigned massWord;
    const unsigned* referenceVector;
    const float* dimensions;
    unsigned char modeling;
    unsigned char unknown_2d[3];
    unsigned geometryWord;
    unsigned colliderWord;
};
#if defined(__i386__)
static_assert(offsetof(RigidBodyParameters, interfaceOwner) == 4);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyConfiguration, position) == 0x10);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyConfiguration, massWord) == 0x20);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyConfiguration, dimensions) == 0x28);
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBodyConfiguration, modeling) == 0x2c);
#endif
#if defined(__i386__)
static_assert(sizeof(RigidBodyConfiguration) == 0x38);
#endif

struct __attribute__((may_alias)) RigidBodyList {
    void* next;
    void* previous;
    unsigned count;
    unsigned unknown_0c;
};
#if defined(__i386__)
static_assert(sizeof(RigidBodyList) == 0x10);
#endif

}  // namespace nfs::car
