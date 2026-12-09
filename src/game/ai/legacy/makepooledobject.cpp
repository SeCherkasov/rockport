#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/ai/original_data/objects.h"
#include "core/original.h"
#include "game/ai/goals/aiaction.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::ai {
}  // namespace nfs::ai



namespace nfs::shape35 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// 0x00418D90 -- the constructor the three factories share. This in ecx, two
// arguments on the stack, and it takes them off itself (ret 8). It answers
// the object, which the factories do not use.

// The size of the block the three factories take, and the offsets of the two
// vtable pointers in it.
constexpr unsigned kObjectSize = 0x48u;
constexpr unsigned kFirstVtableAt = 0x0u;
constexpr unsigned kSecondVtableAt = 0x8u;

}  // namespace

// Make one object out of gFastMem, run the shared constructor over it, and put
// the derived class's two vtable pointers in.
template <auto FirstVtable, auto SecondVtable>
void* MakePooledObject(void* source) {
    void* const object =
        memory::FastMemAlloc(memory::kFastMem, kObjectSize, nullptr);
    if (object == nullptr) {
        return nullptr;
    }
    ::nfs::ai::AIAction::Initialize(
        object, static_cast<const unsigned*>(source), 0u);
    At<unsigned>(object, kFirstVtableAt) = FirstVtable.Address();
    At<unsigned>(object, kSecondVtableAt) = SecondVtable.Address();
    return object;
}

}  // namespace nfs::shape35

NFS_BIND_CODE(0x0041fb00,
            nfs::shape35::MakePooledObject<NFS_COPY_LOCATION(rdata_0089125C, 0x8), NFS_COPY_LOCATION(rdata_0089125C)>);
NFS_DIAGNOSTIC_CODE(0x0041fb00,
            nfs::shape35::MakePooledObject<NFS_COPY_LOCATION(rdata_0089125C, 0x8), NFS_COPY_LOCATION(rdata_0089125C)>);
NFS_BIND_CODE(0x004219f0,
            nfs::shape35::MakePooledObject<NFS_COPY_LOCATION(rdata_008913E4, 0x64), NFS_COPY_LOCATION(rdata_008913E4, 0x5c)>);
NFS_DIAGNOSTIC_CODE(0x004219f0,
            nfs::shape35::MakePooledObject<NFS_COPY_LOCATION(rdata_008913E4, 0x64), NFS_COPY_LOCATION(rdata_008913E4, 0x5c)>);
NFS_BIND_CODE(0x00421b50,
            nfs::shape35::MakePooledObject<NFS_COPY_LOCATION(rdata_008913E4, 0x90), NFS_COPY_LOCATION(rdata_008913E4, 0x88)>);
NFS_DIAGNOSTIC_CODE(0x00421b50,
            nfs::shape35::MakePooledObject<NFS_COPY_LOCATION(rdata_008913E4, 0x90), NFS_COPY_LOCATION(rdata_008913E4, 0x88)>);
