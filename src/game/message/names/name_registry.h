#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::message {
struct __attribute__((may_alias)) NameMapping { const char* name; unsigned value; };
struct __attribute__((may_alias)) EventNameArguments {
    unsigned volatile nameOrPlace;
    int* volatile answer;
};
struct __attribute__((may_alias)) NameChainArguments {
    void** volatile table;
    unsigned volatile keyOrPlace;
    void* volatile node;
};
// Shared by the event-name table and the sound name-indexed chains.
class NameRegistry {
public:
    unsigned char unk_00[6];
    unsigned short volatile count;
    NameMapping* volatile mappings;
    const char** volatile names;
    int volatile capacity;
    int volatile growth;

    static unsigned NFS_THISCALL __attribute__((naked, noipa)) Find(
        NameRegistry*, const char* key, volatile int* lowerBound);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) FindValue(NameRegistry*, const char*);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) RegisterEvent(NameRegistry*, const char*, int*);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) Link(NameRegistry*, void**, unsigned, void*);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) Unlink(NameRegistry*, void**, unsigned, void*);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) Clear(NameRegistry*, void**, unsigned);
private:
    static unsigned FindHeld(NameRegistry*, const char*, volatile int*);
    static unsigned RegisterHeld(NameRegistry*, EventNameArguments&, unsigned incomingEax);
    static unsigned LinkHeld(NameRegistry*, NameChainArguments&);
    static unsigned UnlinkHeld(NameRegistry*, NameChainArguments&);
    static unsigned ClearHeld(NameRegistry*, NameChainArguments&);
};
static_assert(sizeof(NameMapping)==8 && offsetof(NameMapping,value)==4);
static_assert(offsetof(NameRegistry,count)==6 && offsetof(NameRegistry,mappings)==8);
static_assert(offsetof(NameRegistry,names)==12 && offsetof(NameRegistry,capacity)==16);
static_assert(offsetof(NameRegistry,growth)==20 && sizeof(NameRegistry)==24);
static_assert(offsetof(EventNameArguments,answer)==4 && sizeof(EventNameArguments)==8);
static_assert(offsetof(NameChainArguments,keyOrPlace)==4 && offsetof(NameChainArguments,node)==8);
} // namespace nfs::message
