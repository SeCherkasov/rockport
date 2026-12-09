#pragma once
#include <cstddef>

namespace nfs::save {
struct StorageConsumerEntries;
struct StorageConsumerFrame;

// No operation has identified the contents of these two records yet.
struct __attribute__((may_alias)) StorageOpaqueRecord {
    unsigned unknown00[16];
    unsigned short unknown40;
    unsigned char unknown42[2];
    unsigned unknown44;
    unsigned char unknown48, unknown49;
    void Clear();
};
struct __attribute__((may_alias)) StorageStatusPair {
    unsigned unknown00;
    int unknown04;
    void Reset();
};
struct __attribute__((may_alias)) StorageInterfacePrefix {
    unsigned table;
    void SetTable();
};

struct __attribute__((may_alias)) StorageCommandPair {
    int key;
    void* text;
};

// The 0x68-byte command has a formatter key/text and byte-split tail.
struct __attribute__((may_alias)) StorageNamedCommand {
    unsigned unknown00, operation, unknown08, unknown0c;
    int key;
    void* text;
    unsigned pairCount;
    unsigned unknown1c[19];
    void Initialize(int requestedKey, const char* source, int split);
    void Initialize(int requestedKey, int split);
    void SplitPairs(int split);
private:
    friend struct StorageConsumerEntries;
    void* PrepareBorrowed(volatile unsigned* words);
    void PrepareKeyBorrowed(volatile unsigned* words, StorageConsumerFrame* registers);
    void SplitPairsBorrowed(volatile int& split, StorageConsumerFrame* registers);
    StorageCommandPair& PairAt(unsigned index);
};

class StorageMemory {
public:
    static void* Allocate(unsigned bytes);
    static int Request(unsigned first, unsigned bytes, unsigned third);
    static unsigned Release(void* block, unsigned bytes = 0);
    static void ReleaseInterface();
};
static_assert(offsetof(StorageOpaqueRecord, unknown44) == 0x44);
static_assert(offsetof(StorageOpaqueRecord, unknown49) == 0x49);
static_assert(sizeof(StorageStatusPair) == 8);
static_assert(sizeof(StorageNamedCommand) == 0x68);
static_assert(offsetof(StorageNamedCommand, text) == 0x14);
static_assert(offsetof(StorageNamedCommand, pairCount) == 0x18);
static_assert(offsetof(StorageNamedCommand, unknown1c) == 0x1c);
static_assert(sizeof(StorageCommandPair) == 8);
static_assert(offsetof(StorageCommandPair, text) == 4);
}  // namespace nfs::save
