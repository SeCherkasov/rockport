#pragma once
#include "game/attrib/images/native_attribute_image.h"
#include "game/attrib/keys/reference_key.h"
#include <span>
#include <array>
#include <memory>

namespace nfs::attrib {
struct NativeDrivingRecord {
    std::uint32_t owner=0,key=0;
    // Original numeric base layout, including inline Array headers/data.
    // Serialized pointer words remain opaque; use the owner for relocations.
    std::vector<std::uint8_t> bytes;
};
class NativeDrivingAttributes {
public:
    bool Load(const std::filesystem::path& resourceRoot,std::uint32_t vehicleKey,std::string& error);
    bool SelectVehicle(std::uint32_t vehicleKey,std::string& error);
    std::array<unsigned,7> UpgradeLevels() const {return levels_;}
    std::array<unsigned,7> MaximumUpgradeLevels() const;
    unsigned UpgradeMask() const {return mask_;}
    // Seven ordinary levels, optionally followed by the installed Junkman mask.
    bool ApplyUpgradeLevels(std::span<const unsigned>,std::string& error);
    bool ApplyUpgradeLevels(std::span<const unsigned>,std::string& error,std::span<const float> startupShares);
    const NativeDrivingRecord& Record(ReferenceKey) const;
    const NativeAttributeImage& Image() const {return image_?*image_:EmptyImage();}
    const std::filesystem::path& ResourceRoot() const {return root_;}
    // Resolves inherited collection records or fixed class fields, then the
    // indexed Array element. Never converts a DWORD payload to a host pointer.
    std::span<const std::uint8_t> Value(std::uint32_t owner,std::uint32_t collection,
                                      std::uint32_t attribute,unsigned index=0) const;
private:
    static const NativeAttributeImage& EmptyImage() {static const NativeAttributeImage empty;return empty;}
    std::shared_ptr<const NativeAttributeImage> image_;
    std::filesystem::path root_;
    std::array<NativeDrivingRecord,11> records_;
    std::array<NativeDrivingRecord,11> stockRecords_;
    std::array<unsigned,7> levels_{};
    unsigned mask_=0;
    using Values=std::vector<std::vector<std::uint8_t>>;
    std::unordered_map<std::uint64_t,Values> upgradedValues_;
    std::span<const std::uint8_t> RawValue(std::uint32_t,std::uint32_t,std::uint32_t,unsigned) const;
};
}
