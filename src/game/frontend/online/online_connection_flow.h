#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// The eight registered login stages share a 20-byte intrusive record. Their
// existing handlers remain address-bound callbacks, not a new calling policy.
struct OnlineConnectionStage;
struct OnlineConnectionLinks {
    OnlineConnectionStage* next;
    OnlineConnectionStage* previous;
};
struct OnlineConnectionStage {
    OnlineConnectionLinks links;
    const char* package;
    unsigned updateHandler;
    unsigned destinationHandler;
};
static_assert(sizeof(OnlineConnectionStage) == 0x14);

// Native5496A0 and allocation553904 establish the 0x164-byte layout.
class OnlineConnectionFlow {
public:
    unsigned table;
    int result;
    unsigned char stageFlags[11];
    char firstName[16];
    unsigned char unk23[4];
    char secondName[16];
    unsigned char unk37[0x119];
    OnlineConnectionLinks stages;
    OnlineConnectionStage* current;
    unsigned firstContinuation;
    unsigned secondContinuation;

    OnlineConnectionFlow* Initialize(unsigned unused, unsigned firstContinuation, unsigned secondContinuation);
    void Destroy();
    OnlineConnectionFlow* Delete(const volatile unsigned& flags);
    void OpenStage(const char* package);
    static OnlineConnectionFlow* Start(void* const volatile& argument);

private:
    struct Construction;
    struct Allocation;
    void RegisterStage(unsigned nameSlot, unsigned update, unsigned destination);
    void ClearStages();
    static void ConstructBody(void*);
    static void ReleaseStages(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
};
static_assert(offsetof(OnlineConnectionFlow, stageFlags) == 0x8);
static_assert(offsetof(OnlineConnectionFlow, firstName) == 0x13);
static_assert(offsetof(OnlineConnectionFlow, secondName) == 0x27);
static_assert(offsetof(OnlineConnectionFlow, stages) == 0x150);
static_assert(offsetof(OnlineConnectionFlow, current) == 0x158);
static_assert(offsetof(OnlineConnectionFlow, firstContinuation) == 0x15c);
static_assert(offsetof(OnlineConnectionFlow, secondContinuation) == 0x160);
static_assert(sizeof(OnlineConnectionFlow) == 0x164);

namespace connection_flow_entries {
OnlineConnectionFlow* Create(void* argument);
}

} // namespace nfs::frontend
