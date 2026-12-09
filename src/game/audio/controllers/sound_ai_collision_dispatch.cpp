#if defined(__i386__)
#include "game/audio/controllers/sound_ai_collision_detail.h"
#include <bit>

namespace nfs::audio {
using namespace sound_ai_collision_detail;

void NFS_THISCALL SoundAICollisionController::OnCollision(void* listener, void* event) {
    SoundAICollisionController controller(listener);
    controller.DispatchEvent(event);
}

SoundAICollisionController::Parties SoundAICollisionController::ResolveParties(void* event) {
    unsigned char* const at = speech_;
    // 0x0071B9E6..0x0071BA5E: the two keyed nodes of the event.
    int found = 0;
    int able = 0;
    void* mineA = nullptr;
    void* mineB = nullptr;
    void* nodeA = nullptr;
    void* nodeB = nullptr;
    if (At<unsigned>(event, 0x3c) != 0u) {
        unsigned char* const first = Global<unsigned char*>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, field_04)));
        void* const hit = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + Global<unsigned>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C))) * 8u,
            At<unsigned>(event, 0x3c));
        if (hit != nullptr) {
            nodeA = At<void*>(hit, 0x4);
        }
    }
    if (At<unsigned>(event, 0x4c) != 0u) {
        unsigned char* const first = Global<unsigned char*>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, field_04)));
        void* const hit = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + Global<unsigned>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C))) * 8u,
            At<unsigned>(event, 0x4c));
        if (hit != nullptr) {
            nodeB = At<void*>(hit, 0x4);
        }
    }

    // 0x0071BA5E..0x0071BAE4: which of them the AI knows, which answer
    // the interface 0x00404FF0 with slot 1 true.
    if (nodeA != nullptr) {
        mineA = ::nfs::CodeAt<KnownVehicleLookupFn>(0x004cca50u)(
            at + 0x10, At<unsigned>(event, 0x3c));
        if (mineA != nullptr) {
            found = 1;
        }
        void* const face = ::nfs::Named<InterfaceLookupFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(nodeA, 0x4), CodeAddress(0x00404ff0u));
        if (face != nullptr && Slot<PredicateFn>(face, 0x4)(face)) {
            able = 1;
        }
    }
    if (nodeB != nullptr) {
        mineB = ::nfs::CodeAt<KnownVehicleLookupFn>(0x004cca50u)(
            at + 0x10, At<unsigned>(event, 0x4c));
        if (mineB != nullptr) {
            ++found;
        }
        void* const face = ::nfs::Named<InterfaceLookupFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(nodeB, 0x4), CodeAddress(0x00404ff0u));
        if (face != nullptr && Slot<PredicateFn>(face, 0x4)(face)) {
            ++able;
        }
    }
    return {found, able, mineA, mineB, nodeA, nodeB};
}

void SoundAICollisionController::DispatchEvent(void* event) {
    unsigned char* const at = speech_;
    // 0x0071B9AC..0x0071B9E0: nothing below the squared length of +0x20.
    {
        const long double x = At<float>(event, 0x20);
        const long double y = At<float>(event, 0x24);
        const long double z = At<float>(event, 0x28);
        if ((x * x + y * y) + z * z < Global<const float>(NFS_AT(bss_009922C4))) {
            return;
        }
    }

    const Parties parties = ResolveParties(event);
    if (parties.nodeA == nullptr && parties.nodeB == nullptr) return;
    const float share = CollisionSpeedShare(at, event);
    const int kind = static_cast<int>(At<unsigned>(event, 0x1c) << 29) >> 29;
    if (kind == 2) {
        HandleCrash(event, parties);
        return;
    }
    if (kind != 1) return;
    const unsigned short known = static_cast<unsigned short>(parties.found);
    if (known == 2) return;
    if (known == 1) {
        HandleKnownVehicle(event, parties, share);
        return;
    }
    HandlePlayerCollision(event, parties);
}

// Fixed startup table callback. Keep the original packed cell and value.
void InitializeSoundAICollisionMagnitudeSquaredThreshold() {
    NFS_OBJ(bss_009922C4) = std::bit_cast<float>(0x4132cfdfu);
}

}  // namespace nfs::audio

#include "core/hook.h"
NFS_BIND_CODE(0x0071b990, nfs::audio::SoundAICollisionController::OnCollision);
NFS_DIAGNOSTIC_CODE(0x0071b990, nfs::audio::SoundAICollisionController::OnCollision);

NFS_BIND_CODE(0x00889c90, nfs::audio::InitializeSoundAICollisionMagnitudeSquaredThreshold);
NFS_DIAGNOSTIC_CODE(0x00889c90, nfs::audio::InitializeSoundAICollisionMagnitudeSquaredThreshold);

#endif
