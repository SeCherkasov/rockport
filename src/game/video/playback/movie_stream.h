#pragma once

#include <cstddef>

namespace nfs::video {
struct MovieStreamReaderEntries;

struct MovieAllocator {
    static void Release(void* block);
    static void* DeleteBlock(void* block, unsigned flags);
};

// Borrowed observed prefix, not the reader's allocation size.
struct __attribute__((may_alias)) MovieStreamReader {
    unsigned unknown00;
    void* volatile buffer;
    unsigned unknown08;
    int volatile handle;
    int volatile voiceHandle;

    int ClearVoiceField();
    void Close();
    MovieStreamReader* Delete(unsigned flags);

private:
    friend struct MovieStreamReaderEntries;
    MovieStreamReader* DeleteArgument(const volatile unsigned char& flags);
};
static_assert(offsetof(MovieStreamReader, buffer) == 4);
static_assert(offsetof(MovieStreamReader, handle) == 0xc);
static_assert(offsetof(MovieStreamReader, voiceHandle) == 0x10);
}
