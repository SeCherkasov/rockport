#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/message/events/original_event_tables.h"
#include "game/message/events/arena.h"
#include "game/render/particles/emittersystem.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/init/legacy/class_008a7094.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Construct, Destroy, MakeEvent, zMain.obj.

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x006235D0, 88 bytes. Constructor: +0x4 takes 0x10 and +0x0 the vtable
// 0x008A7094; then the emitter system at 0x009166C0 kills every emitter
// (0x0050AF20, thiscall, bare `ret`) and refreshes the world effects
// (0x0050D170, thiscall). Answers the object. Thiscall, no stack words,
// bare `ret`. The EH frame only unwinds.
void* NFS_THISCALL Construct_6235d0(void* self) {
    auto* const events = static_cast<::nfs::init::Class_008A7094*>(self);
    events->field_4 = 0x10u;
    events->field_0 = NFS_AT(rdata_008A7084, __builtin_offsetof(::nfs::copy::Rdata_008A7084, field_10));
    render::EmitterSystem::Current().ClearTransientEffects();
    render::EmitterSystem::Current().RefreshWorldEffects();
    return self;
}

}  // namespace nfs::init

namespace nfs::init {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x005257F0: queues a package push on the front end (thiscall on the
// front end at 0x0091CADC, `ret 0x10`).
using Push624830Fn = void NFS_THISCALL(void* fe, const char* name,
                                       unsigned argument, unsigned a,
                                       unsigned b);

// The shared shape: own vtable, push the package with the word at
// `offset`, then the base vtable 0x008A66F8.
void DestroyPushing_624830(void* self, unsigned vtable, unsigned name,
                           unsigned offset) {
    At<unsigned>(self, 0x0) = vtable;
    ::nfs::frontend::ScreenPackageStack::PushAs<Push624830Fn>(
        NFS_OBJ(publishedFrontendController), reinterpret_cast<const char*>(name),
        At<unsigned>(self, offset), 0u, 0u);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace

// 0x00624830, 89 bytes. Destructor body: vtable 0x008A732C; the package
// 0x0089FBC4 is queued on the front end at 0x0091CADC (0x005257F0) with the
// word +0xC and two zeros; the base vtable 0x008A66F8 goes back. Thiscall,
// no stack words, bare `ret`. The EH frame only unwinds.
void NFS_THISCALL Destroy_624830(void* self) {
    DestroyPushing_624830(self, NFS_AT(rdata_008A7314, __builtin_offsetof(::nfs::copy::Rdata_008A7314, field_18)), NFS_AT(rdata_0089FBC4), 0xcu);
}

}  // namespace nfs::init

namespace nfs::init {
// 0x00625090, 89 bytes. The same with vtable 0x008A74CC, the package
// 0x008973E0 and the word +0x8. Thiscall, no stack words, bare `ret`.
void NFS_THISCALL Destroy_625090(void* self) {
    DestroyPushing_624830(self, NFS_AT(rdata_008A74B4, __builtin_offsetof(::nfs::copy::Rdata_008A74B4, field_18)), NFS_AT(rdata_008973E0), 0x8u);
}

}  // namespace nfs::init

namespace nfs::init {
namespace {
// The text-event constructor shape: +0x4 takes 0x10 (the counter the copy
// adds to), +0x0 the vtable, and +0x8 the text copied into the arena by
// 0x00629A90 (cdecl, two words: the object, the text).
void* ConstructText_62b720(void* self, unsigned vtable, const char* text) {
    At<unsigned>(self, 0x4) = 0x10u;
    At<unsigned>(self, 0x0) = vtable;
    At<char*>(self, 0x8) = ::nfs::message::EventArena::CopyText(self, text);
    return self;
}

}  // namespace

// 0x0062B720, 87 bytes. Constructor of a text event with the vtable
// 0x008A7AA4. Answers the object. Thiscall, one stack word, `ret 0x4`.
// The EH frame only unwinds.
void* NFS_THISCALL Construct_62b720(void* self, const char* text) {
    return ConstructText_62b720(self, NFS_AT(rdata_008A7A9C, 0x8), text);
}

}  // namespace nfs::init


NFS_BIND_CODE(0x006235d0, nfs::init::Construct_6235d0);
NFS_DIAGNOSTIC_CODE(0x006235d0, nfs::init::Construct_6235d0);
NFS_BIND_CODE(0x00624830, nfs::init::Destroy_624830);
NFS_DIAGNOSTIC_CODE(0x00624830, nfs::init::Destroy_624830);
NFS_BIND_CODE(0x00625090, nfs::init::Destroy_625090);
NFS_DIAGNOSTIC_CODE(0x00625090, nfs::init::Destroy_625090);
NFS_BIND_CODE(0x0062b720, nfs::init::Construct_62b720);
NFS_DIAGNOSTIC_CODE(0x0062b720, nfs::init::Construct_62b720);
