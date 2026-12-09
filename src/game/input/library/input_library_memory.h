#pragma once

#include <cstddef>

namespace nfs::input {

// Stack records passed to the registered sink's request callback.
struct InputMemoryParameter {
    unsigned tag;
    unsigned value;
    InputMemoryParameter* next;
};
static_assert(sizeof(InputMemoryParameter) == 0x0c);
static_assert(offsetof(InputMemoryParameter, next) == 8);

struct InputMemoryRequest {
    unsigned unk_00;
    unsigned bytes;
    unsigned unk_08;
    unsigned flags;
    unsigned unk_10;
};
static_assert(sizeof(InputMemoryRequest) == 0x14);

int SetSink_7f18ee(void* sink);
void* Post_7f190b(unsigned first, unsigned bytes, unsigned third,
                 unsigned fourth, unsigned fifth);
int Post_7f1948(unsigned first, unsigned bytes, unsigned third,
                unsigned fourth, unsigned fifth);
int FreeOne_7f191d(void* block);
int FreeSized_7f1932(void* block, unsigned bytes);
void* Fill_7f0fe0(void* block, int value, unsigned bytes);
void* Zero_7f1cdb(void* block, unsigned bytes);

// Owns the process-wide sink registration. The sink and its callback
// implementations remain external; registration does not imply block ownership.
class InputLibraryMemory {
public:
    static void* Current();
    static void Release();
    static void Install(void* sink);
    static void* Submit(const InputMemoryRequest& request);
    static void* Allocate(unsigned bytes);
    static void* AllocateArray(unsigned bytes);
    static void Free(void* block);
    static void FreeSized(void* block, unsigned bytes);
    static void Fill(void* block, int value, unsigned bytes);
    static void Zero(void* block, unsigned bytes);

private:
    // References retain the physical argument cells until their native load point.
    // Raw callback results belong only to the compatibility entries.
    static unsigned InstallRaw(void* const& sink);
    static unsigned SubmitRaw(const unsigned& first, const unsigned& bytes,
                              const unsigned& third, const unsigned& fourth,
                              const unsigned& fifth);
    static unsigned FreeRaw(void* const& block);
    static unsigned FreeSizedRaw(void* const& block, const unsigned& bytes);
    static void* FillRaw(void* block, int value, unsigned bytes);

    friend int SetSink_7f18ee(void*);
    friend void* Post_7f190b(unsigned, unsigned, unsigned, unsigned, unsigned);
    friend int Post_7f1948(unsigned, unsigned, unsigned, unsigned, unsigned);
    friend int FreeOne_7f191d(void*);
    friend int FreeSized_7f1932(void*, unsigned);
    friend void* Fill_7f0fe0(void*, int, unsigned);
    friend void* Zero_7f1cdb(void*, unsigned);
};

}  // namespace nfs::input
