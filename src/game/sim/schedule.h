#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::sim {

struct Schedule;

// Stored request representation; the two unknown fields remain uninitialized.
struct __attribute__((may_alias)) ScheduleRequest {
    unsigned handlerId;
    unsigned argument;
    unsigned char phase;
    unsigned char unk_09;
    unsigned short delay;
    unsigned short repeats;
    unsigned short unk_0e;
    unsigned serial;
};

struct __attribute__((may_alias)) ScheduleNode {
    ScheduleNode* next;
    ScheduleNode* previous;
    unsigned handlerId;
    unsigned argument;
    unsigned char phase;
    unsigned char unk_11;
    unsigned short delay;
    unsigned short repeats;
    unsigned short unk_16;
    void* task;

    bool ReadyForPhase(const volatile unsigned short& currentPhase);
    void Dispatch();
    ScheduleNode* AdvanceAfterDispatch(Schedule& owner);
};

// A ring of the worker's 20-byte schedule requests.
struct __attribute__((may_alias)) ScheduleList {
    unsigned unk_00;
    ScheduleNode* sentinel;
    unsigned size;

    static ScheduleNode* CreateSentinel()
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static ScheduleNode* CreateNode(ScheduleNode* next, ScheduleNode* previous,
                                    const void* request);
    ScheduleList* Initialize();
    unsigned Grow(unsigned count);
    unsigned InsertBefore(ScheduleNode* where, const void* request);
    unsigned Append(const void* request);
    // Native ingress keeps the physical calling convention at the owner.
    static ScheduleNode* NFS_STDCALL CreateNodeStorage(
        ScheduleNode* next, ScheduleNode* previous, const void* request)
        __attribute__((force_align_arg_pointer, noipa,
                       optimize("no-optimize-sibling-calls")));
    template <unsigned Identity>
    static ScheduleList* NFS_THISCALL InitializeStorage(ScheduleList* list)
        __attribute__((no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static unsigned NFS_THISCALL GrowStorage(ScheduleList* list, unsigned count)
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static unsigned NFS_THISCALL InsertStorage(
        ScheduleList* list, ScheduleNode* where, const void* request)
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static unsigned NFS_THISCALL AppendStorage(ScheduleList* list,
                                              const void* request)
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    void Erase(ScheduleNode* node);
    void ClearForReset();
    void ClearForDestroy();
    void ReleaseSentinel();

private:
    static ScheduleNode* CreateNodeBorrowed(
        ScheduleNode* const volatile* next,
        ScheduleNode* const volatile* previous,
        const void* const volatile* request);
};

// A set of task lists serviced by one fixed-step scheduler worker.
struct Schedule {
    unsigned vtable;
    int listCount;
    ScheduleList* lists[8];
    unsigned nextSerial;

    static Schedule* Construct(void* storage, int count);
    template <unsigned Identity>
    static Schedule* NFS_THISCALL DeleteStorage(Schedule* self, unsigned flags)
        __attribute__((noipa, force_align_arg_pointer));
    void Destroy();
    void ResetLists();
    bool RemoveTask(void* task);
    void RunPhase(unsigned index, unsigned phase);
    unsigned HandToLeast(unsigned handlerId, unsigned argument,
                         unsigned char phase, unsigned short delay,
                         unsigned short repeats);

private:
    friend struct SchedulePhaseEntry;
    void RunPhaseArgument(unsigned index, const volatile unsigned short& phase);
    ScheduleList* LeastOccupiedQueue() const;
    unsigned PublishRequest(ScheduleList& queue, ScheduleNode* where,
                            const ScheduleRequest& request);
};

static_assert(sizeof(ScheduleRequest) == 20);
static_assert(offsetof(ScheduleRequest, handlerId) == 0);
static_assert(offsetof(ScheduleRequest, argument) == 4);
static_assert(offsetof(ScheduleRequest, phase) == 8);
static_assert(offsetof(ScheduleRequest, delay) == 0xa);
static_assert(offsetof(ScheduleRequest, repeats) == 0xc);
static_assert(offsetof(ScheduleRequest, serial) == 0x10);
static_assert(sizeof(ScheduleNode) == 0x1c);
static_assert(offsetof(ScheduleNode, phase) == 0x10);
static_assert(offsetof(ScheduleNode, delay) == 0x12);
static_assert(offsetof(ScheduleNode, repeats) == 0x14);
static_assert(offsetof(ScheduleNode, task) == 0x18);
static_assert(sizeof(ScheduleList) == 0xc);
static_assert(offsetof(ScheduleList, sentinel) == 4);
static_assert(offsetof(ScheduleList, size) == 8);
static_assert(sizeof(Schedule) == 0x2c);
static_assert(offsetof(Schedule, listCount) == 4);
static_assert(offsetof(Schedule, lists) == 8);
static_assert(offsetof(Schedule, nextSerial) == 0x28);

}  // namespace nfs::sim
