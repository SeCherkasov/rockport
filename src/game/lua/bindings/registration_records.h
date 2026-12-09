#pragma once
#include <cstddef>
namespace nfs::lua {
struct __attribute__((may_alias)) RegistrationRecord {
    unsigned words[3];
    unsigned triple[3];
    unsigned char flag;
    unsigned char unk_19;
    unsigned char unk_1a[2];
    // The allocator runs before any of the five incoming words is sampled.
    static RegistrationRecord* Create(const volatile unsigned* incoming);
};
static_assert(sizeof(RegistrationRecord) == 0x1c);
static_assert(offsetof(RegistrationRecord, triple) == 0xc);
static_assert(offsetof(RegistrationRecord, flag) == 0x18);
static_assert(offsetof(RegistrationRecord, unk_19) == 0x19);

using RegistrationVisitor = void(void*);
struct __attribute__((may_alias)) RegistrationGroup {
    unsigned unk_00;
    void** begin;
    unsigned unk_08;
    unsigned count;
    unsigned char unk_10[0x50];
    static RegistrationGroup& At(int index);
    RegistrationVisitor* __attribute__((noipa)) Visit(RegistrationVisitor* visitor);
};
static_assert(sizeof(RegistrationGroup) == 0x60);
static_assert(offsetof(RegistrationGroup, begin) == 4);
static_assert(offsetof(RegistrationGroup, count) == 0xc);
}  // namespace nfs::lua
