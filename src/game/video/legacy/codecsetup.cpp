#include "core/hook.h"
#include "core/original.h"

// Slot 1 of the two movie codec classes of video/codecs.cpp: the table at
// 0x008C2850 (the VP6 object of video/codecadvance.cpp, whose chunk helper
// 0x007F9D86 fetches from the stream at +0x34 and counts at +0x20) and the
// table at 0x008C2930 (slot 0 is 0x007FAAA2 in video/avplayerparts.cpp;
// its stream word is +0x30). Each takes the stream, clears its counters
// and answers 2. Found only in those tables.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007F9D6A, 20 bytes. Slot 1 of 0x008C2850 (the word at 0x008C2854):
// clears +0x20, stores the first argument at +0x34 and answers 2; the
// second argument is not read. Thiscall, two words, `ret 0x8`.
int NFS_THISCALL Attach_7f9d6a(void* self, void* stream, unsigned) {
    At<unsigned>(self, 0x20) = 0;
    At<void*>(self, 0x34) = stream;
    return 2;
}

// 0x007FA435, 24 bytes. Slot 1 of 0x008C2930 (the word at 0x008C2934):
// clears +0x1C and +0x18, stores the first argument at +0x30 and answers
// 2; the second argument is not read. Thiscall, two words, `ret 0x8`.
int NFS_THISCALL Attach_7fa435(void* self, void* stream, unsigned) {
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<void*>(self, 0x30) = stream;
    return 2;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007f9d6a, nfs::video::Attach_7f9d6a);
NFS_DIAGNOSTIC_CODE(0x007f9d6a, nfs::video::Attach_7f9d6a);
NFS_BIND_CODE(0x007fa435, nfs::video::Attach_7fa435);
NFS_DIAGNOSTIC_CODE(0x007fa435, nfs::video::Attach_7fa435);
