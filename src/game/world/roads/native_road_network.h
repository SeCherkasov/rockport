#pragma once
#include "game/file/archives/resource_bundle.h"
#include "game/world/roads/road_navigation_bindings.h"
#include "game/world/roads/road_path_search.h"
#include "game/world/roads/road_continuation.h"
#include <array>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace nfs::world {
// Owns the serialized CARP/RNgp image. Native callbacks borrow this owner;
// serialized DWORD addresses are never treated as process pointers.
class NativeRoadNetwork {
public:
    bool Load(const std::filesystem::path& trackBundle, std::string& error);
    bool LoadFromRoot(const std::filesystem::path& resourceRoot,std::string& error);
    RoadNavigationBindings Navigation();
    RoadSearchSource Search();
    std::span<const unsigned char> Nodes() const;
    std::span<const unsigned char> Segments() const;
    std::span<const unsigned char> Roads() const;
    std::span<const unsigned char> TrackChunks() const { return bundle_.Bytes(); }
    unsigned NodeCount() const { return nodesCount_; }
    unsigned SegmentCount() const { return segmentsCount_; }
private:
    file::ResourceBundle bundle_;
    std::size_t nodes_=0,segments_=0,profiles_=0,roads_=0,grid_=0;
    unsigned nodesCount_=0,segmentsCount_=0,profilesCount_=0,roadsCount_=0;
    std::vector<std::size_t> cells_;
    alignas(4) std::array<unsigned char,64> fallback_{};
    RoadContinuationBindings continuation_{};
    static const unsigned char* NodeData(void*);
    static const unsigned char* SegmentData(void*);
    static const unsigned char* ProfileData(void*);
    static const unsigned char* RoadData(void*);
    static const void* GridData(void*);
    static const unsigned char* CellData(void*,const void*,unsigned);
};
}
