#include "game/containers/ordered_tree_cursor.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/car/physics/physicsobject.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep28 {
}  // namespace nfs::sweep28



// DetachKeyedLinks, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x006809F0 -- over every link of the list at +0x94, take the one that still
// names a key out of the index at +0xA0, forget the key, and tell the object
// itself what was let go.
//
// thiscall, no stack arguments, bare `ret`. Two callers, 0x00686C20 and
// 0x00687E40.
//
// The cursor is a local, not a register: 0x00675C30 (thiscall, no stack
// arguments) steps it in place, and the link the turn works on is read back
// out of it afterwards. That is why the walk here keeps `cursor` beside `node`
// rather than assigning one from the other.
//
// The index at +0xA0 is a circular list keyed at +0x08. The search that finds
// the key ends in one of two ways -- walked off the end, or landed on a match
// -- and only the match asks 0x0067AF40 (cdecl, five arguments) for the node
// to unlink, handing it the found node, its successor, the head, and the
// address of the key. Whatever comes back is unlinked and returned to FastMem
// as twelve bytes, which is what the index nodes are.
//
// The last step is virtual: slot 4 of the object's own vtable, thiscall, and
// its one argument is the *address* of a local holding the link's +0x0C.
void NFS_THISCALL DetachKeyedLinks_6809f0(void* self) {
    auto* const obj = static_cast<nfs::car::PhysicsObject*>(self);
    using FindFn = void(void** answer, void* next, void* head, void* found,
                        void** key);
    using ForgetFn = void NFS_THISCALL(void* owner, void* key);
    using NotifyFn = void NFS_THISCALL(void* self, void** what);

    void* const list = obj->field_94;
    void* cursor = At<void*>(list, 0x00);
    if (cursor == list) {
        return;
    }

    do {
        void* const node = cursor;
        void* const key = At<void*>(node, 0x10);
        if (key != nullptr) {
            void* payload = At<void*>(node, 0x0c);
            void* keyslot = key;

            void* const head = At<void*>(self, 0xa0);
            void* found = At<void*>(head, 0x00);
            if (found != head) {
                while (At<void*>(found, 0x08) != key) {
                    found = At<void*>(found, 0x00);
                    if (found == head) {
                        break;
                    }
                }
                if (found != head) {
                    void* answer = nullptr;
                    ::nfs::CodeAt<FindFn>(0x0067af40u)(
                        &answer, At<void*>(found, 0x00), head, found, &keyslot);
                    found = answer;
                }
            }

            if (found != At<void*>(self, 0xa0)) {
                At<void*>(At<void*>(found, 0x04), 0x00) = At<void*>(found, 0x00);
                At<void*>(At<void*>(found, 0x00), 0x04) = At<void*>(found, 0x04);
                ::nfs::memory::FastMemFree(
                    ::nfs::memory::kFastMem, found, 0xc, nullptr);
                At<unsigned>(self, 0xa4) -= 1;
            }

            ::nfs::CodeAt<ForgetFn>(0x0067dce0u)(
                static_cast<unsigned char*>(self) + 0x4c, key);
            At<void*>(node, 0x10) = nullptr;
            ::nfs::CodeAt<NotifyFn>(At<unsigned>(At<void*>(self, 0), 0x10))(
                self, &payload);
        }

        reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&cursor)->Next(

            ::nfs::containers::OrderedTreeNilByte::Byte15);
    } while (cursor != obj->field_94);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006809f0, nfs::car::DetachKeyedLinks_6809f0);
NFS_DIAGNOSTIC_CODE(0x006809f0, nfs::car::DetachKeyedLinks_6809f0);
