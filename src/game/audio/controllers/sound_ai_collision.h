#pragma once
#if defined(__x86_64__)
#include "game/audio/controllers/sound_ai_collision_native.h"
#else

#include "core/original.h"

namespace nfs::audio {

// A borrowed view of SoundAI's collision listener at SoundAI+0x48.
// It never owns the listener, event, registry nodes, cars or speech flows.
class SoundAICollisionController {
public:
    // 0x0071B990: ECX is the listener, one event word, void, RET4.
    static void NFS_THISCALL OnCollision(void* listener, void* event);

private:
    struct Parties {
        int found;
        int able;
        void* mineA;
        void* mineB;
        void* nodeA;
        void* nodeB;
    };
    struct ContactGeometry {
        float pointMine[3];
        float pointOther[3];
        float normal[3];
        float otherAhead[3];
        float otherSize[3];
        float otherMove[3];
        float meAhead[3];
        float meSize[3];
        float meMove[3];
    };
    struct ImpactState {
        unsigned char rammed;
        unsigned char smacked;
        unsigned char lively;
    };

    explicit SoundAICollisionController(void* listener)
        : speech_(static_cast<unsigned char*>(listener)) {}
    void DispatchEvent(void* event);
    Parties ResolveParties(void* event);
    void HandleCrash(void* event, const Parties& parties);
    void HandleKnownVehicle(void* event, const Parties& parties, float share);
    unsigned char HasActiveCollisionFactors(void* other);
    void RestartPursuitForFirstImpact(void* mine);
    unsigned char ObserveRoadblockImpact(void* other, float share);
    unsigned char IsSmackableVehicle(void* other);
    int ClassifyContact(void* event, const Parties& parties, void* me,
                        void* other, ContactGeometry& geometry);
    bool MayReportVehicleImpact(void* mine, const ImpactState& impact);
    void PublishVehicleImpact(void* mine, int how, float share);
    void HandlePlayerCollision(void* event, const Parties& parties);
    void AwardSceneryPoints(void* part);
    void ObserveRoadblockPieces(void* part, float level);
    void ObservePlayerParty(void* role, float level);

    unsigned char* speech_;
};

}  // namespace nfs::audio

#endif
