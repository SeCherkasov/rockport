#pragma once

#include <cstddef>

namespace nfs::anim {
struct BankEntries;
struct __attribute__((may_alias)) BankLink {
    BankLink* volatile next;
    BankLink* volatile previous;
};

// The serialized bank and the linked chunk owner retain the observed x86 layout.
struct __attribute__((may_alias)) CAnimBank {
    union { void* field_0; void** volatile table; };
    BankLink links;
    union { unsigned field_c; unsigned volatile present; };
    union { unsigned field_10; unsigned volatile unknown10; };
    union { void* field_14; void* volatile listener; };
    union { unsigned field_18; unsigned volatile resource; };
    union { unsigned field_1c; unsigned volatile unknown1c; };
    union { void* field_20; void* volatile loader; };
    union { unsigned field_24; unsigned volatile kind; };
    union { unsigned field_28; unsigned volatile unknown28; };
    union { unsigned field_2c; unsigned volatile unknown2c; };
    union { unsigned field_30; unsigned volatile unknown30; };
    union { unsigned char field_34; unsigned char volatile unknown34; };

    CAnimBank* Construct();
    void Destroy();
    CAnimBank* Delete(unsigned flags);
    int Initialize(unsigned name, unsigned kind);
    void Cleanup();

private:
    friend struct BankEntries;
    friend struct CNFSAnimBank;
    void ResetFields();
    CAnimBank* DeleteArgument(const volatile unsigned& flags);
    int InitializeArguments(volatile unsigned* words);
};

struct __attribute__((may_alias)) CNFSAnimBank {
    CAnimBank bank;
    void* volatile chunk;

    CNFSAnimBank* Construct(void* sourceChunk);
    void Destroy();
    CNFSAnimBank* Delete(unsigned flags);

private:
    friend struct BankEntries;
    CNFSAnimBank* ConstructArgument(void* const volatile& sourceChunk);
    CNFSAnimBank* DeleteArgument(const volatile unsigned& flags);
};

struct AnimationBanks {
    static int Load(void* chunk);
    static int Unload(void* chunk);
    static bool IsLoaded(unsigned key);

private:
    friend struct BankQueryEntries;
    static bool IsLoadedArgument(const volatile unsigned& key);
};

static_assert(offsetof(CAnimBank, links) == 4);
static_assert(offsetof(CAnimBank, present) == 0xc);
static_assert(offsetof(CAnimBank, unknown10) == 0x10);
static_assert(offsetof(CAnimBank, listener) == 0x14);
static_assert(offsetof(CAnimBank, resource) == 0x18);
static_assert(offsetof(CAnimBank, unknown1c) == 0x1c);
static_assert(offsetof(CAnimBank, loader) == 0x20);
static_assert(offsetof(CAnimBank, kind) == 0x24);
static_assert(offsetof(CAnimBank, unknown28) == 0x28);
static_assert(offsetof(CAnimBank, unknown2c) == 0x2c);
static_assert(offsetof(CAnimBank, unknown30) == 0x30);
static_assert(offsetof(CAnimBank, unknown34) == 0x34);
static_assert(offsetof(CNFSAnimBank, chunk) == 0x38);
static_assert(sizeof(CNFSAnimBank) == 0x3c);
}  // namespace nfs::anim
