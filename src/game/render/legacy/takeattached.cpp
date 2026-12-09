#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// TakeAttached, zSim.obj.

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// 0x005D59F0, UTL::COM::Object::_IList::Find: thiscall, `ret 0x4`.
using FindFn = void* NFS_THISCALL(void* list, const void* key);

void* FindIn(void* object, unsigned key) {
    return ::nfs::CodeAt<FindFn>(0x005d59f0u)(
        At<void*>(object, 0x4), reinterpret_cast<const void*>(key));
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x006FC780, 150 bytes. Slot 36 of 0x008A9950, 0x008A9CB8, 0x008A9DD8 and
// 0x008B08B8, slot 40 of 0x008AB250; `self` is the subobject at +0x2C, the
// sibling of Model::Attach (0x006FC150). thiscall, `ret 0x4`. With nothing
// at +0x30 yet, the interface of `object` under 0x00402830 is kept there
// and the model hears of it through its slot +0x08. Then, when `object`
// has the interface under 0x0068B7E0 whose slot +0x58 names this model
// (+0x34 of it, none for none), that interface is appended to the vector
// at +0x44 (0x006FBB80), first grown to the byte at +0x16 of the record
// at +0x2C (0x006FAF50) when its capacity is short of it.
void NFS_THISCALL TakeAttached_6fc780(void* self, void* object) {
    if (At<void*>(self, 0x30) == nullptr) {
        void* const face = FindIn(object, CodeAddress(0x00402830u));
        if (face != nullptr) {
            At<void*>(self, 0x30) = face;
            unsigned char* const model =
                static_cast<unsigned char*>(self) - 0x2c;
            using PlainFn = void NFS_THISCALL(void* self);
            Slot<PlainFn>(model, 0x8)(model);
        }
    }
    void* link = FindIn(object, CodeAddress(0x0068b7e0u));
    if (link == nullptr) {
        return;
    }
    const unsigned address = reinterpret_cast<unsigned>(self);
    const unsigned model = address - 0x2cu != 0u ? address + 0x8u : 0u;
    using NextFn = unsigned NFS_THISCALL(void* self);
    if (Slot<NextFn>(link, 0x58)(link) != model) {
        return;
    }
    unsigned char* const vector = static_cast<unsigned char*>(self) + 0x44;
    void* const record = At<void*>(self, 0x2c);
    if (record != nullptr) {
        const unsigned first = At<unsigned>(vector, 0x4);
        const unsigned capacity =
            first != 0u ? (At<unsigned>(vector, 0xc) - first) >> 2 : 0u;
        const unsigned wanted = At<unsigned char>(record, 0x16);
        if (capacity < wanted) {
            using ReserveFn = void NFS_THISCALL(void* self, unsigned count);
            ::nfs::CodeAt<ReserveFn>(0x006faf50u)(vector, wanted);
        }
    }
    using PushBackFn = void NFS_THISCALL(void* self, const void* value);
    ::nfs::CodeAt<PushBackFn>(0x006fbb80u)(vector, &link);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006fc780, nfs::render::TakeAttached_6fc780);
NFS_DIAGNOSTIC_CODE(0x006fc780, nfs::render::TakeAttached_6fc780);
