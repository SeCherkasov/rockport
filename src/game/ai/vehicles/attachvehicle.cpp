#include "core/hook.h"
#include "core/original.h"
#include "game/ai/pursuit/aicopmanager.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// 0x00439CF0 of zAI.obj, 224 bytes, thiscall with one stack word: a vehicle
// holder handed in, sorted by what its object list carries. The three keys
// are the TypeName addresses the game uses as interface identifiers --
// 0x004040E0, 0x004038C0 and 0x004038D0 -- and 0x005D59F0 is
// UTL::COM::Object::_IList::Find, ours, asked on the holder's list at +0x04.
//
// Only the first of the three matches ends anywhere but a list. It goes into
// the vector at +0x8C, whose own layout the body names by its offsets: the
// table at +0x00, the elements at +0x04, the room at +0x08 and the count at
// +0x0C. When the count has caught the room up, the vector's own third slot
// is asked how much room a count one greater wants and 0x0041AE90 is given
// that answer; both are the game's, and the second is called by address.
//
// The store is guarded on the address rather than on the pointer -- `lea
// eax,[ecx+eax*4]; test eax,eax` at 0x00439D39 -- which is only nought when
// an empty vector has no buffer at all. The count is raised either way, as
// the original raises it (0x00439D42), outside that guard.
//
// The watcher at +0x108 is told about the new element through the second slot
// of its own table, and only about that one: neither of the other two matches
// reaches it.
//
// 0x00438610, the push_back the third match goes to, is not written here: it
// is the same four lines every other list takes, and stl/listinsert.cpp
// already stands for it as ListPushBack<L_41c510>. This body reaches it by
// address, as the original does.

namespace nfs::ai {
namespace {

struct Links {
    Links* next;
    Links* prev;
};

struct Head {
    void* allocator;
    Links* head;
    unsigned size;
};

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

Head* ListAt(void* base, unsigned offset) {
    return reinterpret_cast<Head*>(static_cast<unsigned char*>(base) + offset);
}

// The table is reached through the object, so the object rides in ecx: this
// is a vtable and not a flat table of pointers.
void* const* VtableOf(void* object) {
    return *reinterpret_cast<void* const* const*>(object);
}

using FindFn = void* NFS_THISCALL(void* self, unsigned key);
using RoomForFn = unsigned NFS_THISCALL(void* self, unsigned count);
using ReserveFn = void NFS_THISCALL(void* self, unsigned room);
using TellFn = void NFS_THISCALL(void* self, void* added);
using NodeFn = void* NFS_STDCALL(void* next, void* prev, const void* value);
using IncsizeFn = void NFS_THISCALL(void* self, unsigned count);

constexpr unsigned kDriven = 0x004040e0u;
constexpr unsigned kTraffic = 0x004038c0u;
constexpr unsigned kParked = 0x004038d0u;

void PushBack(Head* list, const void* value, unsigned node_at,
              unsigned incsize_at) {
    Links* const where = list->head;
    Links* const node = static_cast<Links*>(
        ::nfs::CodeAt<NodeFn>(node_at)(where, where->prev, value));
    ::nfs::CodeAt<IncsizeFn>(incsize_at)(list, 1u);
    where->prev = node;
    node->prev->next = node;
}

}  // namespace

void NFS_THISCALL AttachByInterface_439cf0(void* self, void* holder) {
    void* const objects = At<void*>(holder, 0x4u);

    void* const driven = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(objects,
        CodeAddress(kDriven));
    if (driven != nullptr) {
        void* const vector = Byte(self, 0x8cu);
        if (At<unsigned>(vector, 0xcu) >= At<unsigned>(vector, 0x8u)) {
            const unsigned room =
                reinterpret_cast<RoomForFn*>(VtableOf(vector)[3])(
                    vector, At<unsigned>(vector, 0xcu) + 1u);
            ::nfs::CodeAt<ReserveFn>(0x0041ae90u)(vector, room);
        }

        void** const slot =
            At<void**>(vector, 0x4u) + At<unsigned>(vector, 0xcu);
        if (slot != nullptr) {
            *slot = driven;
        }
        At<unsigned>(vector, 0xcu) += 1u;

        // self is the subobject at +0x38: this body is a slot of table
        // 0x00891940, which the destructor 0x00430AF0 stores there.
        auto* const cm = reinterpret_cast<AICopManager*>(
            static_cast<unsigned char*>(self) - 0x38);
        void* const watcher = cm->field_140;
        if (watcher != nullptr) {
            reinterpret_cast<TellFn*>(VtableOf(watcher)[2])(watcher, driven);
        }
        return;
    }

    void* const traffic = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(objects,
        CodeAddress(kTraffic));
    if (traffic != nullptr) {
        PushBack(ListAt(self, 0xecu), &traffic, CodeAddress(0x0041c4e0u),
                 CodeAddress(0x00434240u));
        return;
    }

    void* const parked = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(objects,
        CodeAddress(kParked));
    if (parked != nullptr) {
        ::nfs::CodeAt<void NFS_THISCALL(void*, const void*)>(0x00438610u)(
            Byte(self, 0xf8u), &parked);
    }
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00439cf0, nfs::ai::AttachByInterface_439cf0);
NFS_DIAGNOSTIC_CODE(0x00439cf0, nfs::ai::AttachByInterface_439cf0);
