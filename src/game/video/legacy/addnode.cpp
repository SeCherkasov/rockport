#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::shape22 {
}  // namespace nfs::shape22



namespace nfs::video {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007FA374, 64 bytes. Adds a frame node: 0x14 bytes from 0x007F9D09,
// built by 0x007F9DB7 (thiscall, two words); its link at +0x08 goes in
// at the head word of the list at +0x2C ({first, ...}; the old first's
// +0x04 and the link's +0x04/+0x00 rewired). A failed allocation links
// null, as the original does. thiscall, `ret 0x8`.
using Alloc7fa374Fn = void*(unsigned size);
using Build7fa374Fn = void* NFS_THISCALL(void* self, unsigned first,
                                         unsigned second);

void NFS_THISCALL AddNode_7fa374(void* self, unsigned first,
                                 unsigned second) {
    void* node = ::nfs::CodeAt<Alloc7fa374Fn>(0x007f9d09u)(0x14u);
    if (node != nullptr) {
        node = CodeAt<Build7fa374Fn>(0x007f9db7u)(node, first, second);
    }
    unsigned char* const link = ::nfs::Opaque(
        node != nullptr ? static_cast<unsigned char*>(node) + 8 : nullptr);
    unsigned char* const head = static_cast<unsigned char*>(self) + 0x2c;
    unsigned char* const old = At<unsigned char*>(head, 0x0);
    At<unsigned char*>(head, 0x0) = link;
    At<unsigned char*>(old, 0x4) = link;
    At<unsigned char*>(link, 0x4) = head;
    At<unsigned char*>(link, 0x0) = old;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fa374, nfs::video::AddNode_7fa374);
NFS_DIAGNOSTIC_CODE(0x007fa374, nfs::video::AddNode_7fa374);
