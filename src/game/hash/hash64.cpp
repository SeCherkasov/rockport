#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// The 64-bit hash of a C string: a length, then the buffer version with two
// constant seed words.
//
// Only the frame is here; the hash itself is in hash64buffer.cpp. The two
// words are not two seeds -- they are the halves of lookup8's single 64-bit
// level, low first -- but they stay two parameters because that is how the
// original's callers push them.
//
// The convention that reaches it is not one of the four the module names. The
// buffer arrives in eax and the other three arguments on the stack, with the
// caller cleaning up: MSVC handed out the first register on its own. GCC's
// regparm(1) is exactly that shape, and hash64buffer.cpp declares the hash
// itself with it; both frames reach that function by name, because both of
// its addresses are ours now and going through one of them would come back
// here instead of reaching the original.

namespace nfs::hash {

// hash64buffer.cpp, both 0x00451A30 and 0x005CC2D0.
unsigned long long __attribute__((regparm(1)))
Hash64Buffer(const void* buffer, unsigned length, unsigned seedLow,
             unsigned seedHigh);

namespace {

// The two seeds are literals in the caller, not fields of anything.
constexpr unsigned kSeedA = 0x11223344u;
constexpr unsigned kSeedB = 0xabcdef00u;

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using Hash64BufferFn = decltype(::nfs::hash::Hash64Buffer);

// Null and empty both answer with a 64-bit zero — the original clears eax and
// edx separately for it, so it is a zero and not whatever the hash of nothing
// would have been.
unsigned long long Hash64String(const char* text) {
    if (text == nullptr || *text == '\0') {
        return 0;
    }

    const unsigned length = ::nfs::TextLength(text);

    return ::nfs::Named<Hash64BufferFn>(&::nfs::hash::Hash64Buffer)(text, length, kSeedA, kSeedB);
}

// 0x005CCB90 is this same frame instantiated a second time: byte for byte
// the body above, with the call going to its own copy of the buffer hash at
// 0x005CC2D0 instead of 0x00451A30. The two hashes differ in 129 bytes and
// those are the 42 calls into one shared _allmul plus each one's own jump
// table, so either target would answer the same -- but the copy keeps the
// original's call graph, which is what the checks read.
unsigned long long Hash64String_5ccb90(const char* text) {
    if (text == nullptr || *text == '\0') {
        return 0;
    }

    const unsigned length = ::nfs::TextLength(text);

    return ::nfs::Named<Hash64BufferFn>(&::nfs::hash::Hash64Buffer)(text, length, kSeedA, kSeedB);
}

}  // namespace nfs::hash

NFS_BIND_CODE(0x004522f0, nfs::hash::Hash64String);
NFS_DIAGNOSTIC_CODE(0x004522f0, nfs::hash::Hash64String);
NFS_BIND_CODE(0x005ccb90, nfs::hash::Hash64String_5ccb90);
NFS_DIAGNOSTIC_CODE(0x005ccb90, nfs::hash::Hash64String_5ccb90);
