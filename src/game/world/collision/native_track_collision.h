#pragma once
#include "game/world/collision/world_queries.h"
#include "game/world/collision/collider_queries.h"
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace nfs::render {class NativeTrackArchive;}
namespace nfs::world {
// Native owner for 3B801 CARP/Arti sections. Packed DWORD fields are never
// rewritten to native pointers; query views retain their authored geometry.
class NativeTrackCollision final {
public:
    // WCollider's swept bounds and lists belong to one physical body.
    // Geometry and surface resources remain shared by the track owner.
    class Query final {
    public:
        Query();
        ~Query();
        Query(const Query&)=delete;
        Query& operator=(const Query&)=delete;
    private:
        friend class NativeTrackCollision;
        struct State;
        std::shared_ptr<State> state_;
    };
    NativeTrackCollision();
    ~NativeTrackCollision();
    bool Load(const std::filesystem::path& root,const render::NativeTrackArchive&,std::string& error);
    bool Sync(const render::NativeTrackArchive&,std::string& error);
    // Replaces resident packs while retaining Scene/Query and surface bases.
    bool ReloadResident(const render::NativeTrackArchive&,std::string& error);
    // Replaces only CARP owners; no texture/solid registration. Call between
    // physics steps. Query containers and numeric surface bases survive;
    // every query is cleared before a borrowed instance can be freed.
    bool SetResidentSections(const render::NativeTrackArchive&,std::span<const unsigned> identifiers,std::string& error);
    // Player-view residency before extra CARP sections are retained for AI.
    // Both query sets borrow the same owners; no resource is loaded twice.
    void SetDetailedSections(std::span<const unsigned> identifiers);
    const WorldQueryScene& DetailedScene() const;
    // VisitCellPieces783C77: nonzero ci+18 groups need explicit activation.
    bool SetActiveSceneryGroups(std::span<const unsigned> numbers,std::string& error);
    const WorldQueryScene& Scene() const;
    WCollider& Collider(Query&,unsigned filter=0);
    ColliderRefreshContext& Refresh(Query&);
    const std::vector<const void*>& WorldBoxes() const;
    std::span<const unsigned char> SurfaceBase(const void*) const;
    const void* SurfaceCollection(unsigned key) const;
    unsigned SurfaceCollectionKey(const void*) const;
    unsigned PackCount() const;
    unsigned TriangleCount() const;
    unsigned BarrierCount() const;
private:
    struct State;
    void Bind(Query&);
    std::shared_ptr<State> state_;
};
}
