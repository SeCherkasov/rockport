#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "core/fill.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "core/hook.h"
#include "game/anim/channels/quantised_track_channel.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/channels/child_channel_group.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep05 {
void* NFS_THISCALL Construct_49c890(void* self);;
using Construct_49c890Fn = void* NFS_THISCALL(void* self);;
void* NFS_THISCALL Construct_499900(void* self);;
using Construct_499900Fn = void* NFS_THISCALL(void* self);;
void* NFS_THISCALL Construct_49cb60(void* self);;
using Construct_49cb60Fn = void* NFS_THISCALL(void* self);;
void* NFS_THISCALL Construct_49a4d0(void* self);;
using Construct_49a4d0Fn = void* NFS_THISCALL(void* self);;
void* NFS_THISCALL Construct_49c230(void* self);;
using Construct_49c230Fn = void* NFS_THISCALL(void* self);;
void* NFS_THISCALL Construct_49a320(void* self);;
using Construct_49a320Fn = void* NFS_THISCALL(void* self);;
void* NFS_THISCALL Construct_49ce10(void* self);;
using Construct_49ce10Fn = void* NFS_THISCALL(void* self);;
void* NFS_THISCALL Construct_497080(void* self);;
using Construct_497080Fn = void* NFS_THISCALL(void* self);;
}  // namespace nfs::sweep05

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep05 {
}  // namespace nfs::sweep05



namespace nfs::audio {

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

inline void* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

inline void** VtableOf(void* object) {
    return *static_cast<void***>(object);
}

// Slot 7 of the table of the object at 0x009117F4: the object is
// dereferenced to reach the table, so it goes in ecx. One stack word, and it
// answers the room the body then fills.
using TakeRoomFn = void* NFS_THISCALL(void*, unsigned);

// The nineteen bodies between 0x00494730 and 0x004A8880 that 0x004A9D10
// picks between -- thiscall, nothing on the stack, bare `ret`; what any of
// them leaves in eax the caller does not read.
using StartFn = void* NFS_THISCALL (void*);

}  // namespace

// 0x004A9D10. Slot 26 of vtable_00895528, so thiscall; one stack word,
// `ret 0x4`. The object it is called on is never read -- the body takes its
// own from 0x009117F4.
//
// The table at 0x004A9F44 holds twenty-five entries. Four of them fill the
// room out in place, nineteen hand it to a body of their own, and entries 22
// and 23 -- like anything past twenty-four -- leave it as it came.
void* NFS_THISCALL Make_4a9d10([[maybe_unused]] void* self, unsigned kind) {
    void* const pool = ::nfs::anim::CurrentAnimationChannelManager();
    void* const built =
        reinterpret_cast<TakeRoomFn*>(VtableOf(pool)[7])(pool, kind);

    // Every entry that does anything opens by answering the empty room as it
    // stands; the three that do nothing never look.
    if (built == nullptr) { return built; }

    switch (kind) {
    case 0:
        At<unsigned>(built, 0x4) = 0;
        At<unsigned>(built, 0xc) = 0;
        At<unsigned>(built, 0x8) = 0;
        At<unsigned>(built, 0x0) = NFS_AT(rdata_008959E8);
        *static_cast<unsigned char*>(Byte(built, 0x10)) = 1;
        break;
    case 1:
        ::nfs::CodeAt<StartFn>(0x0049a240u)(built);
        break;
    case 2:
        ::nfs::Named<::nfs::sweep05::Construct_49c890Fn>(&::nfs::sweep05::Construct_49c890)(built);
        break;
    case 3:
        At<unsigned>(built, 0x4) = 0;
        At<unsigned>(built, 0x0) = NFS_AT(animationKind03Dispatch);
        At<unsigned>(built, 0x8) = 3;
        break;
    case 4:
        At<unsigned>(built, 0x4) = 0;
        At<unsigned>(built, 0x0) = NFS_AT(rdata_00895908, 0x50);
        At<unsigned>(built, 0x8) = 4;
        break;
    case 5:
        At<unsigned>(built, 0x4) = 0;
        At<unsigned>(built, 0x0) = NFS_AT(animationKind05Dispatch);
        At<unsigned>(built, 0x8) = 5;
        break;
    case 6:
        ::nfs::Named<::nfs::sweep05::Construct_499900Fn>(&::nfs::sweep05::Construct_499900)(built);
        break;
    case 7:
        ::nfs::Named<::nfs::sweep05::Construct_49cb60Fn>(&::nfs::sweep05::Construct_49cb60)(built);
        break;
    case 8:
        ::nfs::Named<::nfs::sweep05::Construct_49a4d0Fn>(&::nfs::sweep05::Construct_49a4d0)(built);
        break;
    case 9:
        ::nfs::Named<::nfs::sweep05::Construct_49c230Fn>(&::nfs::sweep05::Construct_49c230)(built);
        break;
    case 10:
        anim::QuantisedTrackChannel::InitializeWords(
            static_cast<anim::QuantisedTrackChannel*>(built));
        break;
    case 11:
        anim::QuantisedTrackChannel::InitializeFourWords(
            static_cast<anim::QuantisedTrackChannel*>(built));
        break;
    case 12:
        ::nfs::CodeAt<StartFn>(0x004a8850u)(built);
        break;
    case 13:
        ::nfs::CodeAt<StartFn>(0x004a8880u)(built);
        break;
    case 14:
        ::nfs::Named<::nfs::sweep05::Construct_49a320Fn>(&::nfs::sweep05::Construct_49a320)(built);
        break;
    case 15:
        ::nfs::anim::ChildChannelGroup::Construct(built);
        break;
    case 16:
        ::nfs::Named<::nfs::sweep05::Construct_49ce10Fn>(&::nfs::sweep05::Construct_49ce10)(built);
        break;
    case 17:
        ::nfs::CodeAt<StartFn>(0x00496b00u)(built);
        break;
    case 18:
        ::nfs::Named<::nfs::sweep05::Construct_497080Fn>(&::nfs::sweep05::Construct_497080)(built);
        break;
    case 19:
        ::nfs::CodeAt<StartFn>(0x004977a0u)(built);
        break;
    case 20:
        ::nfs::CodeAt<StartFn>(0x00495cf0u)(built);
        break;
    case 21:
        ::nfs::CodeAt<StartFn>(0x00495050u)(built);
        break;
    case 24:
        ::nfs::CodeAt<StartFn>(0x00494730u)(built);
        break;
    default:
        break;
    }
    return built;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004a9d10, nfs::audio::Make_4a9d10);
NFS_DIAGNOSTIC_CODE(0x004a9d10, nfs::audio::Make_4a9d10);
