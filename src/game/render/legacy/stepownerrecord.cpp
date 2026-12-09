#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"

// StepOwnerRecord, zSim.obj.

namespace nfs::world {
// 0x00744D40, ours since world/unlink.cpp.
void* FindByField30_744d40(void* key);
}  // namespace nfs::world

namespace nfs::render {
using ::nfs::world::FindByField30_744d40;


namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// The fourth slot of a plain C++ vtable: the object in ecx, nothing on the
// stack.
using StepFn = void* NFS_THISCALL(void* self);

}  // namespace

// 0x006D79D0. The owner's list at +0x44 is asked for its first node; a node
// that is the sentinel itself, or null, means there is nothing to do. The node
// is stepped back four bytes to reach the object it is embedded in
// (0x006D79E8) and that object's fourth virtual slot is called with no
// arguments.
//
// Three tests stand between the step and the call (0x006D79F1, 0x006D79F5 and
// the `xor ecx,ecx` they lead to) and all three are already answered above:
// the node has been compared against the sentinel at 0x006D79DF and against
// null at 0x006D79E3. What MSVC left there is the iterator's own guard,
// inlined twice. Not reproduced.
//
// A null answer means the caller's own record is stale: the walk at
// 0x00744D40 is handed whatever 0x00901940 already holds, as a tail call
// (0x006D7A33), and its answer is ours. Otherwise the record's key at +0x94
// goes through the same walk and is then remembered in 0x00901940 -- read a
// second time (0x006D7A17), because the walk may have moved it.
void* StepOwnerRecord_6d79d0(void* owner) {
    if (owner == nullptr) {
        return nullptr;
    }
    void** const sentinel =
        reinterpret_cast<void**>(static_cast<unsigned char*>(owner) + 0x44u);
    void** const node = static_cast<void**>(sentinel[0]);
    if (node == sentinel || node == nullptr) {
        return nullptr;
    }
    // `lea esi,[ecx-4]` followed by `test esi,esi`: only a node at address 4
    // could answer, and the original bails out with zero when it does.
    if (reinterpret_cast<unsigned>(node) == 4u) {
        return nullptr;
    }

    void* const object = reinterpret_cast<unsigned char*>(node) - 4;
    StepFn* const step = reinterpret_cast<StepFn*>(
        (*reinterpret_cast<void***>(object))[4]);
    void* const record = step(object);

    if (record == nullptr) {
        return FindByField30_744d40(
            *reinterpret_cast<void**>(NFS_AT(data_00901940)));
    }
    void* const answer = FindByField30_744d40(At<void*>(record, 0x94u));
    *reinterpret_cast<void**>(NFS_AT(data_00901940)) = At<void*>(record, 0x94u);
    return answer;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006d79d0, nfs::render::StepOwnerRecord_6d79d0);
NFS_DIAGNOSTIC_CODE(0x006d79d0, nfs::render::StepOwnerRecord_6d79d0);
