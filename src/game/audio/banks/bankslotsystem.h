#pragma once

#include <cstddef>

namespace nfs::audio {

struct BankSlotValue {
    unsigned kind;
    unsigned budget;
    void* block;
    void* cursor;
    unsigned size;
    unsigned charged;
    unsigned reserved;
    unsigned char index;
    unsigned char unk_1d[3];
    void* associatedRecord;

    void Reset();
};

struct BankSlotNode {
    BankSlotNode* next;
    BankSlotNode* previous;
    BankSlotValue value;

    void Reset();
};

// The ring at EAXAemsManager+a4. Its budget is a separate manager member.
struct BankSlotSystem {
    unsigned unk_00;
    BankSlotNode* head;
    unsigned count;

    void Initialize();
    void Register(unsigned kind, int number, unsigned charged, unsigned size,
                  unsigned& remainingBudget);
    BankSlotValue* FindFree(unsigned wanted);
    void ReleaseBanks();
    void Clear();
    void Destroy();
};

static_assert(sizeof(BankSlotValue) == 0x24);
static_assert(offsetof(BankSlotValue, kind) == 0x00);
static_assert(offsetof(BankSlotValue, budget) == 0x04);
static_assert(offsetof(BankSlotValue, block) == 0x08);
static_assert(offsetof(BankSlotValue, cursor) == 0x0c);
static_assert(offsetof(BankSlotValue, size) == 0x10);
static_assert(offsetof(BankSlotValue, charged) == 0x14);
static_assert(offsetof(BankSlotValue, reserved) == 0x18);
static_assert(offsetof(BankSlotValue, index) == 0x1c);
static_assert(offsetof(BankSlotValue, associatedRecord) == 0x20);
static_assert(sizeof(BankSlotNode) == 0x2c);
static_assert(offsetof(BankSlotNode, previous) == 0x04);
static_assert(offsetof(BankSlotNode, value) == 0x08);
static_assert(sizeof(BankSlotSystem) == 0x0c);
static_assert(offsetof(BankSlotSystem, head) == 0x04);
static_assert(offsetof(BankSlotSystem, count) == 0x08);

}  // namespace nfs::audio
