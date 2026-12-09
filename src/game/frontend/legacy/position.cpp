#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/screens/base_screen.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/manager/resources.h"
#include "game/frontend/flow/boot_flow_manager.h"
#include "game/race/parameters/race_parameters.h"
#include "core/field.h"
#include "platform/runtime_cleanup.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a0f3c.h"
#include "game/frontend/screens/postpursuitinfractionsscreen.h"
#include "game/frontend/screens/pause_menu_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
void NFS_THISCALL StepTimedEntries_54f350(void* self, unsigned key);
void PublishTurn_514e20(void* self, float angle);
}  // namespace nfs::frontend
namespace nfs::memory {
void HeapFree(void* block);
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory
// Create, Destroy, Fit, Notify and others, zFe2.obj.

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

// 0x00570860, 163 bytes. Screen factory: with bit 4 of word +0x12c of the
// object held at 0x91cf90 set, news a 0x14c-byte screen through 0x652ad0
// and constructs it with 0x545250; otherwise the same block goes to
// 0x54fe70. Answers the constructed screen, or null when the allocation
// fails. Cdecl, bare ret; the EH frame only guards the allocation.
void* Create_570860(void* argument) {
    return PauseMenuScreen::Create(argument);
}
// 0x0057BB40, 128 bytes. Turbo gauge needle: when the dirty byte +0x38
// is set it is cleared and the needle +0x48 turned (0x514e20) to
// -(((+0x3C - -20) * 0.025) * 70 + 200) in a race of type 2 (0x5faa20 on
// the record +0x1968 of the object held at 0x91e000, both non-null),
// else to -(((+0x3C - -20) * 0.025) * 90 - 45), rounded once.
// Thiscall, one unused stack word, `ret 0x4`.
void NFS_THISCALL Update_57bb40(void* self, unsigned unused) {
    (void)unused;
    using TurnFn = void(void*, float);
    if (At<unsigned char>(self, 0x38) == 0) {
        return;
    }
    At<unsigned char>(self, 0x38) = 0;
    void* const game = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    bool drag = false;
    if (game != nullptr) {
        void* const record = At<void*>(game, 0x1968);
        if (record != nullptr &&
            static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(record)->RaceType()) == 2) {
            drag = true;
        }
    }
    const long double boost =
        (static_cast<long double>(At<float>(self, 0x3c)) -
         NFS_OBJ(sharedFloatNegative20)) * NFS_OBJ(sharedFloat0p025);
    long double angle;
    if (drag) {
        angle = boost * NFS_OBJ(rdata_0089EF80, .field_00) + NFS_OBJ(sharedNumeric200);
    } else {
        angle = boost * NFS_OBJ(sharedFloat90) - NFS_OBJ(sharedFloat45);
    }
    const float turn = -angle;
    ::nfs::Named<TurnFn>(&::nfs::frontend::PublishTurn_514e20)(At<void*>(self, 0x48), turn);
}
void NFS_THISCALL PostPursuitInfractionsScreen::Destroy(PostPursuitInfractionsScreen* self) {
    Lifetime state{self, nullptr};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseBase, &state);
}
void PostPursuitInfractionsScreen::DestroyStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const fields = static_cast<volatile PostPursuitInfractionsScreen*>(state.owner);
    fields->base.table = NFS_AT(rdata_008A0ECC);
    unsigned key = fields->textureKey;
    state.stage = 0;
    file::StreamPackEntryResidency::ReleaseTextureReferences(&key, 1);
    FrontendResources::WaitForPendingLoads();
    state.stage = -1;
    reinterpret_cast<::nfs::frontend::BaseScreen*>(state.owner)->Destroy();
}
namespace {

inline const char* ImageText(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// 0x0057D970, 104 bytes. Destructor body: table 0x8A0F3C, the block +0x30
// freed to the general heap when present (0x4655f0), 0x571f30 with the
// package +0x10 and 0, then the base destructor 0x572360.
// Thiscall, no stack words, bare ret.
void NFS_THISCALL Destroy_57d970(void* self) {
    auto* const obj = static_cast<::nfs::frontend::Class_008A0F3C*>(self);
    using FreeFn = void(void*);
    using ReleaseFn = void(void*, int);
    obj->field_0 = NFS_AT(rdata_008A0F30, 0xc);
    void* const block = obj->field_30;
    if (block != nullptr) {
        ::nfs::Named<FreeFn>(&::nfs::memory::HeapFree)(block);
    }
    ::nfs::CodeAt<ReleaseFn>(0x00571f30u)(obj->field_10, 0);
    reinterpret_cast<::nfs::frontend::BaseScreen*>(self)->Destroy();
}
// 0x0057DDA0, 241 bytes. Movie screen message handler: the message goes
// to the member +0x30 first (0x54f350). 0x406415E3 and 0xB5AF2461 act only
// with the byte +0x2C set, 0xC3960EB9 always, anything else not at all.
// Acting posts a 0x10-byte sound state event (0x627400, 0x6253d0 with 1,
// 0), sets the sound control state (0x4b9080 with 0, 0xB, "MovieScreen"),
// then either pops one package (0x5258b0 on the object held at 0x91cadc)
// and clears the flag 0x91cf50, or, with the flag clear, moves the boot
// flow on (0x57dbb0 with 0xFF on the object held at 0x91cf48), and posts
// 0xC3960EB9 to the member. Thiscall, four stack words, `ret 0x10`.
void NFS_THISCALL Notify_57dda0(void* self, unsigned message, unsigned b,
                                unsigned c, unsigned d) {
    (void)b;
    (void)c;
    (void)d;
    using PostFn = void NFS_THISCALL(void*, unsigned);
    using AllocateFn = void*(unsigned);
    using StateFn = void* NFS_THISCALL(void*, int, int);
    using PopFn = void NFS_THISCALL(void*, int);
    void* const member = static_cast<unsigned char*>(self) + 0x30;
    ::nfs::Named<PostFn>(&::nfs::frontend::StepTimedEntries_54f350)(member, message);
    if (message == 0x406415e3u || message == 0xb5af2461u) {
        if (At<unsigned char>(self, 0x2c) == 0) {
            return;
        }
    } else if (message != 0xc3960eb9u) {
        return;
    }
    void* const event = ::nfs::Named<AllocateFn>(&::nfs::memory::BumpAllocate)(0x10);
    if (event != nullptr) {
        ::nfs::CodeAt<StateFn>(0x006253d0u)(event, 1, 0);
    }
    ::nfs::audio::SoundChannelFlags::Apply(0, 0xb, ImageText(NFS_AT(rdata_008A0F64)));
    if (Global<unsigned char>(NFS_AT(bss_0091CF50)) != 0) {
        ::nfs::frontend::ScreenPackageStack::PopAs<PopFn>(NFS_OBJ(publishedFrontendController), 1);
        Global<unsigned char>(NFS_AT(bss_0091CF50)) = 0;
    } else {
        BootFlowManager::StepBack(static_cast<BootFlowManager*>(NFS_OBJ(bss_0091CF48)), 0xff);
    }
    ::nfs::Named<PostFn>(&::nfs::frontend::StepTimedEntries_54f350)(member, 0xc3960eb9u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00570860, nfs::frontend::Create_570860);
NFS_DIAGNOSTIC_CODE(0x00570860, nfs::frontend::Create_570860);
NFS_BIND_CODE(0x0057bb40, nfs::frontend::Update_57bb40);
NFS_DIAGNOSTIC_CODE(0x0057bb40, nfs::frontend::Update_57bb40);
NFS_BIND_CODE(0x0057d310, nfs::frontend::PostPursuitInfractionsScreen::Destroy);
NFS_DIAGNOSTIC_CODE(0x0057d310, nfs::frontend::PostPursuitInfractionsScreen::Destroy);
NFS_BIND_CODE(0x0057d970, nfs::frontend::Destroy_57d970);
NFS_DIAGNOSTIC_CODE(0x0057d970, nfs::frontend::Destroy_57d970);
NFS_BIND_CODE(0x0058e920,
            nfs::memory::DeleteOwnedStorage<0x0058e920,
                &nfs::frontend::Destroy_57d970>);
NFS_DIAGNOSTIC_CODE(0x0058e920,
            nfs::memory::DeleteOwnedStorage<0x0058e920,
                &nfs::frontend::Destroy_57d970>);
NFS_BIND_CODE(0x0057dda0, nfs::frontend::Notify_57dda0);
NFS_DIAGNOSTIC_CODE(0x0057dda0, nfs::frontend::Notify_57dda0);
