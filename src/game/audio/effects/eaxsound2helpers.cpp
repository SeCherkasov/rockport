#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/banks/aems_manager.h"
#include "game/audio/controllers/sound_controller.h"
#include "game/audio/legacy/class_00898614.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::audio {
int RegisterUnderMutex(void* fn);
}  // namespace nfs::audio
namespace nfs::hash {
unsigned long long Hash64String(const char* text);
}  // namespace nfs::hash



// Bodies of zEAXSound2.obj that have no file of their own yet.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004D59F0, 17 bytes. Address of the block at +0xD0 when the word at
// +0x34 is set, otherwise of the block at +0x48. Thiscall, `ret`.
unsigned char* NFS_THISCALL Block_4d59f0(void* self) {
    unsigned char* const base = static_cast<unsigned char*>(self);
    return At<unsigned>(self, 0x34u) != 0u ? base + 0xd0u : base + 0x48u;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x004D6130, 21 bytes. Entry `index` of the table 0x009142AC, falling
// back to its entry zero when empty. Cdecl, `ret`.
unsigned Entry_4d6130(unsigned index) {
    const unsigned entry = Global<unsigned>(NFS_AT(bss_009142AC) + index * 4u);
    if (entry != 0u) {
        return entry;
    }
    return NFS_OBJ(bss_009142AC, [0]);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// Slot 0 of a vtable: the scalar deleting destructor, `ret 0x4`.
using DeleteFn = void NFS_THISCALL(void* self, int flags);

}  // namespace

// 0x004D9250, 69 bytes. Delete both chains, +0x20 and +0x24 (each node
// keeps the next at +0x4, read before slot 0 runs with 1), then clear
// +0x20, +0x24, +0x2C and +0x30. thiscall, bare `ret`.
void NFS_THISCALL Clear_4d9250(void* self) {
    void* node = At<void*>(self, 0x20);
    while (node != nullptr) {
        void* const next = At<void*>(node, 0x4);
        Slot<DeleteFn>(node, 0x0)(node, 1);
        node = next;
    }
    node = At<void*>(self, 0x24);
    while (node != nullptr) {
        void* const next = At<void*>(node, 0x4);
        Slot<DeleteFn>(node, 0x0)(node, 1);
        node = next;
    }
    At<void*>(self, 0x20) = nullptr;
    At<void*>(self, 0x24) = nullptr;
    At<unsigned>(self, 0x2c) = 0u;
    At<unsigned>(self, 0x30) = 0u;
}

void NFS_THISCALL Class_00898614::Destroy(Class_00898614* sound) {
    // 4E53B0, 4E54F0, 4E5590, 4E5670 and 4E5700 share this teardown.
    static_cast<volatile unsigned&>(sound->field_0) = NFS_AT(rdata_008985D0, 0x44);
    platform::RunWithRuntimeCleanup(
        [](void* object) { Clear_4d9250(object); },
        [](void* object) {
            auto& sound = *static_cast<Class_00898614*>(object);
            static_cast<volatile unsigned&>(sound.field_0) = NFS_AT(soundObjectBaseDispatch);
        },
        sound);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
using PlainFn = void NFS_THISCALL(void* self);

}  // namespace

// 0x004D9300, 48 bytes. vtable 0x008985D0 slot 20, 0x00898BBC slots 41
// and 63. Keep the argument at +0x1C, set the byte +0x38, call slot +0x1C
// of every member of the chain at +0x20 (next at +0x4), then this's slot
// +0x10 (thiscall, no stack words). thiscall, `ret 0x4`.
void NFS_THISCALL Start_4d9300(void* self, unsigned value) {
    At<unsigned>(self, 0x1c) = value;
    At<unsigned char>(self, 0x38) = 1u;
    for (void* node = At<void*>(self, 0x20); node != nullptr;
         node = At<void*>(node, 0x4)) {
        Slot<PlainFn>(node, 0x1c)(node);
    }
    Slot<PlainFn>(self, 0x10)(self);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004D9350, 0x004D94D0, 0x004D9D90: 58 bytes each, the same body in slots
// 30, 74 and 101 of vtable_00898BBC. Stores `value` at +0x44 and +0x1C and
// marks +0x38, runs slot +0x1C of every control (from +0x20, next at +0x4)
// and then slot +0x10 of the owner. Thiscall, `ret 0x4`.
template <unsigned Address>
void NFS_THISCALL Restart_4d9350(void* self, int value) {
    At<int>(self, 0x44u) = value;
    At<int>(self, 0x1cu) = value;
    At<unsigned char>(self, 0x38u) = 1;
    for (void* control = At<void*>(self, 0x20u); control != nullptr;
         control = At<void*>(control, 0x4u)) {
        Slot<PlainFn>(control, 0x1cu)(control);
    }
    Slot<PlainFn>(self, 0x10u)(self);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004D9660, 32 bytes. Shared by thirteen vtable slots. When the byte
// +0x18 is set, call slot +0x18 of every node of the list at +0x10 (next
// at +0x4). thiscall, bare `ret`.
void NFS_THISCALL UpdateAll_4d9660(void* self) {
    if (At<unsigned char>(self, 0x18) == 0u) {
        return;
    }
    for (void* node = At<void*>(self, 0x10); node != nullptr;
         node = At<void*>(node, 0x4)) {
        Slot<PlainFn>(node, 0x18)(node);
    }
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {using PointerFn = void NFS_THISCALL(void* self, void* pointer);

}  // namespace

// 0x004D9840, 48 bytes. vtable 0x008985D0 slot 7. Reset the base,
// clear the three words at +0x60, hand +0x60 to
// slot +0x38 and [[+0x14]+0x34]+0x10 to slot +0x3C (thiscall, one stack
// word each). thiscall, bare `ret`.
void NFS_THISCALL Reset_4d9840(void* self) {
    SoundController::Reset(static_cast<SoundController*>(self));
    unsigned char* const at = static_cast<unsigned char*>(self);
    At<unsigned>(self, 0x60) = 0u;
    At<unsigned>(self, 0x64) = 0u;
    At<unsigned>(self, 0x68) = 0u;
    Slot<PointerFn>(self, 0x38)(self, at + 0x60);
    unsigned char* const source =
        At<unsigned char*>(At<void*>(self, 0x14), 0x34);
    Slot<PointerFn>(self, 0x3c)(self, source + 0x10);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004DC1D0, 75 bytes. Two owned blocks, +0x28 and +0x30: when set, the
// object its first word points at is destroyed under the CRT lock
// (0x00831782, thiscall, bare `ret`) if that word is not null, the block
// freed (0x00831682, cdecl) and the field cleared -- inside the branch.
// thiscall, bare `ret`.
using Release4dc1d0DestroyFn = void* NFS_THISCALL(void* object);
using Release4dc1d0FreeFn = int(void* block);

void NFS_THISCALL Release_4dc1d0(void* self) {
    void* held = At<void*>(self, 0x28);
    if (held != nullptr) {
        if (At<void*>(held, 0) != nullptr) {
            ::nfs::CodeAt<Release4dc1d0DestroyFn>(0x00831782u)(
                At<void*>(held, 0));
        }
        ::nfs::Named<Release4dc1d0FreeFn>(&::nfs::audio::RegisterUnderMutex)(held);
        At<void*>(self, 0x28) = nullptr;
    }
    held = At<void*>(self, 0x30);
    if (held != nullptr) {
        if (At<void*>(held, 0) != nullptr) {
            ::nfs::CodeAt<Release4dc1d0DestroyFn>(0x00831782u)(
                At<void*>(held, 0));
        }
        ::nfs::Named<Release4dc1d0FreeFn>(&::nfs::audio::RegisterUnderMutex)(held);
        At<void*>(self, 0x30) = nullptr;
    }
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004DC710, 85 bytes. Looks a name up in the table at 0x00912270: the
// 16-byte key {StringHash64 (0x004522F0, cdecl, edx:eax), StringHash32
// (0x004519D0, cdecl), name} goes by value to 0x004AF470 (thiscall,
// `ret 0x10`). A miss (-1) answers 0; a hit's 0x68-byte record answers
// the +0x8 of its object at 0x0091287C when there is one, else the word
// at 0x00912880. Cdecl, `ret`.
using Find4dc710Hash64Fn = unsigned long long(const char* text);
using Find4dc710Hash32Fn = unsigned(const char* text);

unsigned FindByName_4dc710(const char* name) {
    const unsigned long long wide =
        ::nfs::Named<Find4dc710Hash64Fn>(&::nfs::hash::Hash64String)(name);
    const unsigned hash = ::nfs::Named<Find4dc710Hash32Fn>(&::nfs::HashString)(name);
    const int index = ::nfs::audio::AemsManager::Global()->FindListing(static_cast<unsigned>(wide), static_cast<unsigned>(wide >> 32), hash, reinterpret_cast<unsigned>(name));
    if (index == -1) {
        return 0u;
    }
    const auto& listing = SoundLoadListings::Records()[index];
    void* const object = listing.asset;
    if (object != nullptr) {
        return At<unsigned>(object, 0x8);
    }
    return listing.dataWord;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004d59f0, nfs::audio::Block_4d59f0);
NFS_DIAGNOSTIC_CODE(0x004d59f0, nfs::audio::Block_4d59f0);
NFS_BIND_CODE(0x004d6130, nfs::audio::Entry_4d6130);
NFS_DIAGNOSTIC_CODE(0x004d6130, nfs::audio::Entry_4d6130);
NFS_BIND_CODE(0x004d9250, nfs::audio::Clear_4d9250);
NFS_DIAGNOSTIC_CODE(0x004d9250, nfs::audio::Clear_4d9250);
NFS_BIND_CODE(0x004d9300, nfs::audio::Start_4d9300);
NFS_DIAGNOSTIC_CODE(0x004d9300, nfs::audio::Start_4d9300);
NFS_BIND_CODE(0x004d9350, nfs::audio::Restart_4d9350<0x004d9350u>);
NFS_DIAGNOSTIC_CODE(0x004d9350, nfs::audio::Restart_4d9350<0x004d9350u>);
NFS_BIND_CODE(0x004d94d0, nfs::audio::Restart_4d9350<0x004d94d0u>);
NFS_DIAGNOSTIC_CODE(0x004d94d0, nfs::audio::Restart_4d9350<0x004d94d0u>);
NFS_BIND_CODE(0x004d9d90, nfs::audio::Restart_4d9350<0x004d9d90u>);
NFS_DIAGNOSTIC_CODE(0x004d9d90, nfs::audio::Restart_4d9350<0x004d9d90u>);
NFS_BIND_CODE(0x004d9660, nfs::audio::UpdateAll_4d9660);
NFS_DIAGNOSTIC_CODE(0x004d9660, nfs::audio::UpdateAll_4d9660);
NFS_BIND_CODE(0x004d9840, nfs::audio::Reset_4d9840);
NFS_DIAGNOSTIC_CODE(0x004d9840, nfs::audio::Reset_4d9840);
NFS_BIND_CODE(0x004dc1d0, nfs::audio::Release_4dc1d0);
NFS_DIAGNOSTIC_CODE(0x004dc1d0, nfs::audio::Release_4dc1d0);
NFS_BIND_CODE(0x004dc710, nfs::audio::FindByName_4dc710);
NFS_DIAGNOSTIC_CODE(0x004dc710, nfs::audio::FindByName_4dc710);
// Native constructor unwind funclets can still enter this shared base.
NFS_BIND_CODE(0x004e53b0, nfs::audio::Class_00898614::Destroy);
NFS_DIAGNOSTIC_CODE(0x004e53b0, nfs::audio::Class_00898614::Destroy);
