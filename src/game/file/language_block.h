#pragma once

namespace nfs::file {

// Only the prefix used by the language resource loader is established.
struct __attribute__((may_alias)) LanguageBlockOwner {
    unsigned unk_00[4];
    void* block;
};
static_assert(sizeof(LanguageBlockOwner) == 0x14);
static_assert(__builtin_offsetof(LanguageBlockOwner, block) == 0x10);

class LanguageBlock {
public:
    static void Load(int language);
private:
    static void LoadBorrowed(volatile int* language);
};

}  // namespace nfs::file
