#include "game/net/sessions/session_request_queue.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape4 {

// As above, but the object is the fourth argument rather than the first, and
// the first is not passed on at all.
template <unsigned Target>
unsigned CallAsMethodFourth(void*, void* b, void* c, void* self) {
    return CodeAt<unsigned NFS_THISCALL(void*, void*, void*)>(Target)(
        self, b, c);
}

// Three arguments, a kind and a four-character tag, and the last two change
// places on the way in.
template <unsigned Tag>
void ForwardTagged(void* self, void* a, void* b) {
    ::nfs::net::SessionRequestQueue::Dispatch(
        static_cast<::nfs::net::SessionRequestQueue*>(self), 0u, 4, Tag,
        reinterpret_cast<unsigned>(b), reinterpret_cast<unsigned>(a));
}

}  // namespace nfs::shape4

namespace {

NFS_BIND_CODE(0x0079ae50, nfs::shape4::CallAsMethodFourth<0x79acc0u>);
NFS_DIAGNOSTIC_CODE(0x0079ae50, nfs::shape4::CallAsMethodFourth<0x79acc0u>);
NFS_BIND_CODE(0x00853320, nfs::shape4::ForwardTagged<0x62756464u>);
NFS_DIAGNOSTIC_CODE(0x00853320, nfs::shape4::ForwardTagged<0x62756464u>);
NFS_BIND_CODE(0x00853480, nfs::shape4::ForwardTagged<0x6b6f7468u>);
NFS_DIAGNOSTIC_CODE(0x00853480, nfs::shape4::ForwardTagged<0x6b6f7468u>);
NFS_BIND_CODE(0x008534b0, nfs::shape4::ForwardTagged<0x67616d65u>);
NFS_DIAGNOSTIC_CODE(0x008534b0, nfs::shape4::ForwardTagged<0x67616d65u>);
NFS_BIND_CODE(0x008534e0, nfs::shape4::ForwardTagged<0x6d6c6f67u>);
NFS_DIAGNOSTIC_CODE(0x008534e0, nfs::shape4::ForwardTagged<0x6d6c6f67u>);
NFS_BIND_CODE(0x00853870, nfs::shape4::ForwardTagged<0x706c6179u>);
NFS_DIAGNOSTIC_CODE(0x00853870, nfs::shape4::ForwardTagged<0x706c6179u>);

}  // namespace
