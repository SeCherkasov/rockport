#include "core/hook.h"
#include "game/frontend/packages/fepackage.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



namespace nfs::frontend {

void* NFS_THISCALL Dispatch_4ae8f0(void* self, int code);

}  // namespace nfs::frontend

namespace nfs::shape16 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Something announced with a hash and then a fixed question asked of a global.
// The hash is the copy's own; the two numbers beside it and the question are
// the same in all six.
template <unsigned Field, unsigned Hash>
void NFS_THISCALL AnnounceAndPoll(void* self) {
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
        static_cast<const char*>(At<void*>(self, Field)), Hash, 0x280164fu, 1u);
    ::nfs::frontend::Dispatch_4ae8f0(*reinterpret_cast<void**>(NFS_AT_INT(bss_00911FA8)), 7);
}

}  // namespace nfs::shape16

namespace {

NFS_BIND_CODE(0x007aa200, nfs::shape16::AnnounceAndPoll<0x4u, 0xcffb7033u>);
NFS_DIAGNOSTIC_CODE(0x007aa200, nfs::shape16::AnnounceAndPoll<0x4u, 0xcffb7033u>);
NFS_BIND_CODE(0x007aa230, nfs::shape16::AnnounceAndPoll<0x4u, 0xd0582febu>);
NFS_DIAGNOSTIC_CODE(0x007aa230, nfs::shape16::AnnounceAndPoll<0x4u, 0xd0582febu>);
NFS_BIND_CODE(0x007aa260, nfs::shape16::AnnounceAndPoll<0x4u, 0xd0582febu>);
NFS_DIAGNOSTIC_CODE(0x007aa260, nfs::shape16::AnnounceAndPoll<0x4u, 0xd0582febu>);
NFS_BIND_CODE(0x007aa320, nfs::shape16::AnnounceAndPoll<0x158u, 0xcffb7033u>);
NFS_DIAGNOSTIC_CODE(0x007aa320, nfs::shape16::AnnounceAndPoll<0x158u, 0xcffb7033u>);
NFS_BIND_CODE(0x007aa350, nfs::shape16::AnnounceAndPoll<0x158u, 0xd0582febu>);
NFS_DIAGNOSTIC_CODE(0x007aa350, nfs::shape16::AnnounceAndPoll<0x158u, 0xd0582febu>);
NFS_BIND_CODE(0x007aa380, nfs::shape16::AnnounceAndPoll<0x158u, 0xd0582febu>);
NFS_DIAGNOSTIC_CODE(0x007aa380, nfs::shape16::AnnounceAndPoll<0x158u, 0xd0582febu>);

}  // namespace
