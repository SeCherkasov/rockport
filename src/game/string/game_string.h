#pragma once

#include <cstddef>

namespace nfs::str {

// The game's 0x1c-byte string. Existing embedded strings retain their allocator
// word and inline-storage padding; construction initializes only the text state.
struct __attribute__((may_alias)) GameString {
    unsigned unk_00;
    union Storage {
        char inlineText[16];
        char* heapText;
    } storage;
    unsigned size;
    unsigned capacity;

    static GameString* Construct(void* storage, const char* text);
    static GameString* ConstructCopy(void* storage, const GameString* source);

    char* Data();
    const char* Data() const;
    int Grow(unsigned count, int trim);
    char* CopyStorage(unsigned requested, unsigned oldLength);
    GameString* Assign(const char* text, unsigned count);
    GameString* Assign(const char* text);
    GameString* AssignSlice(const GameString* source, unsigned at, unsigned count);
    GameString* Erase(unsigned at, unsigned count);
    void Tidy(bool built, unsigned kept);
    void Clear();
};
static_assert(offsetof(GameString, storage) == 0x04);
static_assert(offsetof(GameString, size) == 0x14);
static_assert(offsetof(GameString, capacity) == 0x18);
static_assert(sizeof(GameString) == 0x1c);

}  // namespace nfs::str
