#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/message/names/shared_message_keys.h"
#include "game/audio/banks/aems_manager.h"
#include "game/audio/state/audio_resource_names.h"
#include "game/audio/controllers/sound_controller.h"
#include "game/audio/music/pursuit_music_construction.h"
#include "game/audio/music/pursuit_music_control.h"
#include "game/audio/music/sfxobj_pfeatrax.h"
#include "platform/runtime_cleanup.h"
#include "game/message/events/hermes_handler.h"
#include "game/message/queues/audio_subscriptions.h"
#include "game/math/scalar/random.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs { unsigned HashString(const char* text); }
namespace nfs::audio {
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef unsigned short Half __attribute__((may_alias));
volatile Word& WordAt(void* owner, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(static_cast<unsigned char*>(owner) + offset);
}
volatile unsigned char& ByteAt(void* owner, unsigned offset) {
    return *reinterpret_cast<volatile unsigned char*>(static_cast<unsigned char*>(owner) + offset);
}
volatile Half& HalfAt(void* owner, unsigned offset) {
    return *reinterpret_cast<volatile Half*>(static_cast<unsigned char*>(owner) + offset);
}
class Construction {
public:
    explicit Construction(SFXObj_PFEATrax* owner) : owner_(owner) {}
    void InitializeBase() const {
        HalfAt(owner_, 0x1c) = 0;
        WordAt(owner_, 0x18) = 0;
        WordAt(owner_, 0x14) = 0;
        WordAt(owner_, 0x0c) = 0;
        WordAt(owner_, 0x10) = 0;
        WordAt(owner_, 0x04) = 0;
        ByteAt(owner_, 0x08) = 0;
        *reinterpret_cast<volatile Word*>(NFS_AT(bss_009142D8)) = 0;
        *reinterpret_cast<volatile Word*>(NFS_AT(bss_009142DC)) = 0;
        WordAt(owner_, 0x24) = 0;
        WordAt(owner_, 0x110) = 0;
        WordAt(owner_, 0x44) = 0;
        WordAt(owner_, 0x114) = 0x40;
        WordAt(owner_, 0) = NFS_AT(rdata_00899B80);
        WordAt(owner_, 0x154) = 0;
        WordAt(owner_, 0x158) = 0xffff;
        WordAt(owner_, 0x15c) = 0;
        WordAt(owner_, 0x160) = 0xffffffffu;
        WordAt(owner_, 0x164) = 0;
    }
    void RegisterMessages() const {
        WordAt(owner_, 0x168) = 0;
        WordAt(owner_, 0x16c) = RegisterNamed(reinterpret_cast<void*>(&SFXObj_PFEATrax_MessageStartPathfinder), NFS_AT(rdata_008969BC, 4));
        WordAt(owner_, 0x170) = RegisterNamed(reinterpret_cast<void*>(&PursuitMusicControl::RefreshSongs), NFS_AT(rdata_00899B70));
        WordAt(owner_, 0x174) = RegisterNamed(reinterpret_cast<void*>(&PursuitMusicControl::ReceiveEvent), NFS_AT(eventMessageKey));
        WordAt(owner_, 0x178) = RegisterNamed(reinterpret_cast<void*>(&PursuitMusicControl::ReceiveControl), NFS_AT(rdata_00899B68));
        WordAt(owner_, 0x17c) = RegisterNamed(reinterpret_cast<void*>(&PursuitMusicControl::ReceivePartUpdate), reinterpret_cast<unsigned>(::nfs::audio::resource_names::PartUpdate()));
        WordAt(owner_, 0x180) = message::SubscribePerpBusted(
            owner_, reinterpret_cast<void*>(&SFXObj_PFEATrax_MessagePerpBusted), 0x20d60dbfu);
        WordAt(owner_, 0x184) = RegisterNamed(reinterpret_cast<void*>(&PursuitMusicControl::FinishInteractive), NFS_AT(rdata_00896E84));
        WordAt(owner_, 0x188) = RegisterNamed(reinterpret_cast<void*>(&PursuitMusicControl::SwapInteractive), NFS_AT(rdata_00899B60));
    }
    void InitializeTrackState() const {
        WordAt(owner_, 0x150) = 0xffffffffu;
        WordAt(owner_, 0x14c) = 3;
        WordAt(owner_, 0x148) = 3;
        WordAt(owner_, 0x128) = 0;
        WordAt(owner_, 0x12c) = 0xffffffffu;
        WordAt(owner_, 0x11c) = 0xffffffffu;
        WordAt(owner_, 0x120) = 0;
        ByteAt(owner_, 0x138) = 0;
        ByteAt(owner_, 0x139) = 0;
        WordAt(owner_, 0x13c) = 0;
        WordAt(owner_, 0x140) = 0xffffffffu;
        const Word lane = math::RandomBelow(4);
        WordAt(owner_, 0x144) = (lane + 1u) & 3u;
        ByteAt(owner_, 0x118) = 0;
        ByteAt(owner_, 0x119) = 0;
        WordAt(owner_, 0x114) = 0x40;
        WordAt(owner_, 0x168) = 0;
        WordAt(owner_, 0x134) = 0xffffffffu;
        ByteAt(owner_, 0x11a) = 0;
        WordAt(owner_, 0x130) = 0;
    }
private:
    Word RegisterNamed(void* callback, unsigned text) const {
        const Word key = ::nfs::HashString(reinterpret_cast<const char*>(text));
        return message::SubscribePathfinderControl(owner_, callback, key);
    }
    SFXObj_PFEATrax* owner_;
};
struct ConstructionCredit {
    SFXObj_PFEATrax* owner;
    volatile bool armed = false;
};
__attribute__((noipa, force_align_arg_pointer))
void Initialize(void* payload) {
    auto& credit = *static_cast<ConstructionCredit*>(payload);
    const Construction construction(credit.owner);
    construction.InitializeBase();
    // Native state 0 starts before the first hash and remains live through PickLane.
    credit.armed = true;
    construction.RegisterMessages();
    construction.InitializeTrackState();
    credit.armed = false;
}
__attribute__((noipa, force_align_arg_pointer))
void UnwindBase(void* payload) {
    auto& credit = *static_cast<ConstructionCredit*>(payload);
    if (credit.armed) {
        credit.armed = false;
        // Own action 86DB80 loads the held owner into ECX and tails to 4F7810.
        // Keep this existing no-stack boundary; its provider body is unchanged.
        SoundController::DestroyEntry(reinterpret_cast<SoundController*>(credit.owner));
    }
}
// The inverse lifecycle has two independent native cleanup credits. State 0
// covers subscriptions and track teardown; state 1 covers registry removal.
class Destruction {
public:
    explicit Destruction(SFXObj_PFEATrax* owner) : owner_(owner) {}
    Word InstallDerivedAndReadFirst() const {
        WordAt(owner_, 0) = NFS_AT(rdata_00899B80);
        return WordAt(owner_, 0x16c);
    }
    void ReleaseMessages(Word first) const {
        ReleaseSubscription(first);
        ReleaseSubscription(WordAt(owner_, 0x170));
        ReleaseSubscription(WordAt(owner_, 0x174));
        ReleaseSubscription(WordAt(owner_, 0x178));
        ReleaseSubscription(WordAt(owner_, 0x17c));
        ReleaseSubscription(WordAt(owner_, 0x180));
        ReleaseSubscription(WordAt(owner_, 0x184));
        ReleaseSubscription(WordAt(owner_, 0x188));
    }
    void TeardownTrack() const {
        SFXObj_PFEATrax::ShutdownCurrentTrack(owner_);
    }
    void InstallRegistryTable() const {
        WordAt(owner_, 0) = NFS_AT(rdata_008983E8);
    }
    void UnregisterAndFinish() const {
        ::nfs::audio::AemsManager::Global()->pending.RemoveAssetReferences(owner_);
        WordAt(owner_, 0) = NFS_AT(soundObjectBaseDispatch);
    }
private:
    static void ReleaseSubscription(Word subscription) {
        if (subscription != 0) ::nfs::message::Unsubscribe(subscription);
    }
    SFXObj_PFEATrax* owner_;
};
struct DestructionCredit {
    SFXObj_PFEATrax* owner;
    volatile int state = -1;
};
__attribute__((noipa, force_align_arg_pointer))
void DestroyState(void* payload) {
    auto& credit = *static_cast<DestructionCredit*>(payload);
    const Destruction destruction(credit.owner);
    const Word first = destruction.InstallDerivedAndReadFirst();
    // Native samples the first slot before arming state 0.
    credit.state = 0;
    destruction.ReleaseMessages(first);
    destruction.TeardownTrack();
    destruction.InstallRegistryTable();
    credit.state = 1;
    destruction.UnregisterAndFinish();
    credit.state = -1;
}
__attribute__((noipa, force_align_arg_pointer))
void UnwindDestruction(void* payload) {
    auto& credit = *static_cast<DestructionCredit*>(payload);
    const int state = credit.state;
    // Both native unwind rows go to -1 before dispatching their own action.
    credit.state = -1;
    if (state == 0) {
        SoundController::DestroyEntry(reinterpret_cast<SoundController*>(credit.owner));
    } else if (state == 1) {
        SoundController::RestoreBaseDispatchEntry(reinterpret_cast<SoundController*>(credit.owner));
    }
}
static_assert(offsetof(SFXObj_PFEATrax, field_16c) == 0x16c);
static_assert(offsetof(SFXObj_PFEATrax, field_188) == 0x188);
} // namespace
__attribute__((noipa, force_align_arg_pointer))
SFXObj_PFEATrax* NFS_THISCALL PursuitMusicConstruction::Construct(SFXObj_PFEATrax* owner) {
    ConstructionCredit credit{owner};
    platform::RunWithRuntimeCleanup(Initialize, UnwindBase, &credit);
    return owner;
}
__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL PursuitMusicConstruction::Destroy(SFXObj_PFEATrax* owner) {
    DestructionCredit credit{owner};
    platform::RunWithRuntimeCleanup(DestroyState, UnwindDestruction, &credit);
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004f8830, nfs::audio::PursuitMusicConstruction::Construct);
NFS_DIAGNOSTIC_CODE(0x004f8830, nfs::audio::PursuitMusicConstruction::Construct);
NFS_BIND_CODE(0x004f8ac0, nfs::audio::PursuitMusicConstruction::Destroy);
NFS_DIAGNOSTIC_CODE(0x004f8ac0, nfs::audio::PursuitMusicConstruction::Destroy);
