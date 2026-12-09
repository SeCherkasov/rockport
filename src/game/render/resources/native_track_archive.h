#pragma once
#include "game/file/archives/resource_bundle.h"
#include "game/render/resources/solid_archive.h"
#include "game/render/resources/texture_archive.h"
#include "game/render/resources/native_scenery_groups.h"
#include <array>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace nfs::render {
struct NativeWorldEffectPlacement {
    unsigned section=0;
    std::size_t offset=0;
    unsigned key=0,kind=0;
    bool triggered=false;
    std::array<float,16> transform{};
};
struct NativeTrackMomentMarker {
    unsigned hash=0,identifier=0;
    std::array<float,3> position{};
    unsigned short heading=0;
};
struct NativeTrackPhysicsBounds {
    unsigned key=0;
    std::vector<std::array<unsigned char,0x30>> records;
};
struct NativeTrackSceneryPart {
    unsigned key=0,modelKey=0;
    unsigned short flags=0;
    unsigned char childCount=0,firstChild=0;
};
struct NativeTrackPhysicsPlacement {

    unsigned geometryKey=0,boundsKey=0,collectionKey=0,sceneryRecord=0,flags=0;
    unsigned section=0,leaf=0,partsKey=0;
    std::array<float,4> orientation{},position{};
};
struct NativeTrackInstance {
    std::array<unsigned,4> models{};
    std::array<float,16> transform{};
    std::array<float,3> minimum{},maximum{},centre{};
    float radius=0;
    std::array<unsigned char,128> hiddenCells{};
    unsigned flags=0;
    unsigned section=0;
    unsigned leaf=0;
    unsigned physicsPlacement=~0u;
    unsigned partsKey=0,physicsPart=~0u;
    bool partsExpanded=false;
    bool physicsVisible=true;
};
// Owns serialized section contents without publishing i686 pointer fields.
// Loading follows TrackStreamer 72BD60/72DAC0 and scenery 7311F0/729120.
class NativeTrackArchive final {
public:
    bool Load(const std::filesystem::path& root,const float position[3],std::string& error,
              const std::function<bool()>& loadingFrame = {});
    bool LoadRegion(NativeTrackArchive& previous,const float position[3],std::string& error);
    bool LoadNear(const float position[3],float radius,std::string& error,
                  const std::function<bool()>& loadingFrame = {});
    const SolidModel* Find(unsigned key) const;
    const NativeTrackPhysicsBounds* PhysicsBounds(unsigned key) const;
    std::span<const NativeTrackSceneryPart> SceneryParts(unsigned key) const;
    std::span<const NativeTrackPhysicsPlacement> PhysicsPlacements() const {return physicsPlacements_;}
    std::span<const NativeTrackInstance> Instances() const {return instances_;}
    TextureArchive& Textures() {return textures_;}
    const std::unordered_map<unsigned,std::array<unsigned char,0xa0>>& Materials() const {return materials_;}
    std::span<const unsigned char> WeatherParameters() const {return weatherParameters_;}
    std::span<const unsigned char> TrackPathZones() const {return trackPathZones_;}
    unsigned NeighbourhoodName(const float position[3]) const;
    std::span<const NativeWorldEffectPlacement> WorldEffects() const {return worldEffects_;}
    unsigned LoadedSections() const;
    std::span<const NativeTrackMomentMarker> MomentMarkers() const {return momentMarkers_;}
    std::vector<unsigned> LoadedSectionIdentifiers() const;
    // Directory query only: does not load textures, solids or placements.
    std::vector<unsigned> SectionIdentifiersNear(const float position[3],float radius) const;
    std::vector<unsigned> VisibleSections(const float position[3]) const;
    unsigned SectionAt(const float position[3]) const;
    bool IconSectionResident(unsigned key) const;
    bool UseFineVisibility(const float position[3]) const;
    bool ReadSection(unsigned identifier,std::vector<unsigned char>& bytes,
                     std::size_t& fileOffset,std::string& error) const;
    std::vector<unsigned> SceneryGroupNumbers(std::span<const NativeSceneryGroupRequest>) const;
    bool SetSceneryGroups(std::span<const NativeSceneryGroupRequest>,std::string& error);
    void ApplySceneryGroups(NativeTrackInstance&) const;
private:
    struct Section {
        unsigned identifier=0,file=0,offset=0,plain=0,stored=0;
        float x=0,y=0,radius=0;
        bool loaded=false;
        SolidArchive solids;
        struct MetadataChunk {std::size_t offset;std::vector<unsigned char> bytes;};
        std::vector<MetadataChunk> metadata;
        std::size_t firstTexture=0,textureCount=0;
    };
    enum class PruneResult { Fallback, Ready, Failed };
    PruneResult TryPruneRegion(const float position[3],std::string& error);
    PruneResult PruneToOrder(std::vector<Section*> required,std::string& error);
    bool LoadResources(const std::filesystem::path&,const float*,std::string&,
                       const std::function<bool()>&,NativeTrackArchive* previous);
    bool LoadNear(const float*,float,std::string&,const std::function<bool()>&,NativeTrackArchive* previous);
    bool LoadSection(Section&,std::string&,NativeTrackArchive* previous);
    bool ReadSection(const Section&,std::vector<unsigned char>&,std::string&) const;
    bool Register(std::span<const unsigned char>,std::size_t,Section*,std::string&,bool cacheMetadata=true,bool skipRootTextures=false);
    bool BindPhysicsPlacements(std::string&);
    std::filesystem::path root_;
    std::unordered_map<unsigned,std::filesystem::path> files_;
    std::vector<std::unique_ptr<Section>> sections_;
    std::vector<Section*> loadOrder_;
    std::vector<Section*> instanceOwners_,physicsPlacementOwners_;
    std::vector<SolidArchive> retiredSolids_;
    std::vector<TextureArchive> retiredTextures_;
    std::vector<NativeTrackInstance> instances_;
    std::vector<unsigned> panoramaSections_,fallbackSections_;
    std::unordered_map<unsigned,NativeTrackPhysicsBounds> physicsBounds_;
    std::vector<NativeTrackPhysicsPlacement> physicsPlacements_;
    TextureArchive textures_;
    std::size_t baseTextureCount_=0;
    std::unordered_map<unsigned,const SolidModel*> models_;
    std::unordered_map<unsigned,std::array<unsigned char,0xa0>> materials_;
    std::vector<unsigned char> weatherParameters_;
    std::vector<unsigned char> trackPathZones_;
    std::vector<std::size_t> neighbourhoodOffsets_;
    struct SceneryGroup{unsigned number;std::vector<unsigned short> records;};
    std::unordered_map<unsigned,SceneryGroup> sceneryGroups_;
    struct SceneryRecord{unsigned section,leaf,flags;};
    std::vector<SceneryRecord> sceneryRecords_;
    std::vector<unsigned> sceneryFlags_;
    std::unordered_map<unsigned,unsigned> sceneryRecordIndices_;
    struct Boundary {unsigned key;std::vector<unsigned char> bytes;};
    struct Region {unsigned key;std::size_t ordinal;std::vector<unsigned> identifiers;};
    const Region* RegionAt(const float position[3])const;
    std::vector<Boundary> boundaries_;
    mutable std::vector<Region> regions_;
    unsigned sectionBand_=40;
    std::array<unsigned char,2048> coarseVisibility_{};
    std::unordered_map<unsigned,std::vector<NativeTrackSceneryPart>> sceneryParts_;
    std::vector<NativeTrackMomentMarker> momentMarkers_;
    std::vector<NativeWorldEffectPlacement> worldEffects_;
    file::ResourceBundle directory_;
};
}
