#include "core/hook.h"
#include "core/original.h"

// An unreferenced constructor among the pursuit vehicle bodies of
// ai/aivehiclepursuit.cpp (0x00409820..0x00409890 before it, the helicopter
// and AI helpers after it): a float and a flag. Placed by those neighbours.

namespace nfs::ai {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004098C0, 13 bytes. The float at +0x00 set to 1000.0 (0x447A0000) and
// the byte at +0x04 cleared; the object is answered. Thiscall, `ret`.
void* NFS_THISCALL Construct_4098c0(void* self) {
    At<float>(self, 0x0) = 1000.0f;
    At<unsigned char>(self, 0x4) = 0;
    return self;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x004098c0, nfs::ai::Construct_4098c0);
NFS_DIAGNOSTIC_CODE(0x004098c0, nfs::ai::Construct_4098c0);
