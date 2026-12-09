#include "core/original_data/shared/text_tokens.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/widgets/festring.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/frontend/legacy/class_0089c310.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void PublishField_515c00(void* field, unsigned value);
}  // namespace nfs::frontend
namespace nfs::sweep31 {
}  // namespace nfs::sweep31



// Bodies of zFe.obj that have no file of their own yet.

namespace nfs::sweep14 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::sweep14

namespace nfs::sweep07 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::sweep07

namespace nfs::frontend {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

namespace {

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00515D70 -- FEPrintf, variadic cdecl.
using Printf_519480Fn = int (void* object, const char* format, ...);

// 0x005739D0 -- the base class's slot 3, thiscall `ret 0x8`.
using BaseSetup_51eca0Fn = void NFS_THISCALL(void* self, void* record,
                                             void* extra);
// 0x00515C00 -- FEngSetLanguageHash, cdecl.
using LanguageHash_51eca0Fn = void(void* object, unsigned hash);
// Slot 0 of the object at 0x0091DD08: thiscall `ret 0x4`.
using Register_51eca0Fn = void NFS_THISCALL(void* registry, void* object);

// 0x0051ECA0, 233 bytes. Slot 3 of vtable 0x0089C308: after the base
// setup (0x005739D0), fills the row from `record` (nothing more without
// one): +0x20 prints +0x24 through 0x0089C320; +0x14 prints the count
// +0x18 through 0x0089C2D0, or for 16 becomes the image 0x0FC1BF40
// (flag 0x400000, registered with 0x0091DD08 when present, flag 0x2
// dropped); +0x1C takes the language hash +0x20 or the empty string;
// +0x18 takes the hash +0x1C, or for 1 the player's profile name through
// 0x008941F8. Thiscall, `ret 0x8`.
void NFS_THISCALL Fill_51eca0(void* self, void* record, void* extra) {
    auto* const obj = static_cast<::nfs::frontend::Class_0089C310*>(self);
    ::nfs::CodeAt<BaseSetup_51eca0Fn>(0x005739d0u)(self, record, extra);
    if (record == nullptr) {
        return;
    }
    ::nfs::frontend::FEString::Format(
        obj->field_20, reinterpret_cast<const char*>(NFS_AT(rdata_0089C320)),
        static_cast<double>(At<float>(record, 0x24u)));
    const int count = At<int>(record, 0x18u);
    if (count != 0x10) {
        ::nfs::frontend::FEString::Format(
            obj->field_14, reinterpret_cast<const char*>(NFS_AT(rdata_0089C2BC, 0x14)),
            count);
    } else {
        void* const image = obj->field_14;
        if (image != nullptr) {
            At<unsigned>(image, 0x1cu) |= 0x400000u;
            At<unsigned>(image, 0x60u) = 0x0fc1bf40u;
            void* const registry = NFS_OBJ(bss_0091DD08);
            if (registry != nullptr) {
                Slot<Register_51eca0Fn>(registry, 0x0u)(registry, image);
            }
            At<unsigned>(image, 0x1cu) =
                (At<unsigned>(image, 0x1cu) & ~2u) | 0x400000u;
        }
    }
    const unsigned title = At<unsigned>(record, 0x20u);
    if (title != 0) {
        ::nfs::Named<LanguageHash_51eca0Fn>(&::nfs::frontend::PublishField_515c00)(
            obj->field_1c, title);
    } else {
        ::nfs::frontend::FEString::Format(
            obj->field_1c,
            reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
    }
    const unsigned owner = At<unsigned>(record, 0x1cu);
    if (owner != 1) {
        ::nfs::Named<LanguageHash_51eca0Fn>(&::nfs::frontend::PublishField_515c00)(
            obj->field_18, owner);
        return;
    }
    const char* const name = attrib::UserProfile::Name(
        At<attrib::UserProfile*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10u));
    ::nfs::frontend::FEString::Format(
        obj->field_18, reinterpret_cast<const char*>(NFS_AT(singleStringFormat)),
        name);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0051eca0, nfs::frontend::Fill_51eca0);
NFS_DIAGNOSTIC_CODE(0x0051eca0, nfs::frontend::Fill_51eca0);
