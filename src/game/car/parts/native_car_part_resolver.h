#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace nfs::frontend::native {
struct NativePlayerCarRide;
// Native resource owner for ResolveSlotTypes (7399F0), NewGetCarPart
// (747C40) and GetPartIndex (747BB0), with no address-space publication.
class NativeCarPartResolver final {
public:
    bool Load(const std::filesystem::path& resourceRoot, std::string& error);
    int Resolve(std::string_view modelName, unsigned slot, std::uint32_t key) const;
    std::vector<int> Available(std::string_view modelName, unsigned slot) const;
    unsigned ModelIndex(std::string_view modelName) const;
    unsigned RenderKind(std::string_view modelName) const;
    std::pair<int,int> WheelDiameterRange(std::string_view modelName) const;
    bool UsesCompositeSkin(std::string_view modelName) const;
    unsigned AttachmentLevel(int partIndex) const;
    bool Contains(int partIndex) const;
    unsigned Category(int partIndex) const;
    std::string_view PartName(int partIndex) const;
    // GetAttribute/74D130: preserve the serialized short index lists.
    std::uint32_t TaggedValue(int partIndex, std::uint32_t tag) const;
    bool HasTaggedValue(int partIndex, std::uint32_t tag) const;
    std::string_view TaggedText(int partIndex, std::uint32_t tag) const;
    // CarPartNameResolver::ForPart/751540 and FromDescriptor/7397D0.
    std::uint32_t ModelKey(int partIndex, unsigned row, unsigned column) const;
    // FEPlayerCarDB5910E0 -> Fill56F2B0 -> SetPart756E90's body-owned slots.
    // Resolve a runtime copy; saved customization indices remain untouched.
    bool RebuildBodyDependentParts(std::string_view model,std::span<std::int16_t> parts,
                                   std::string& error) const;
    // CreateVehicle5E8E60's mode2 ride when the racer has no preset.
    bool MakeRandomRaceRide(const NativePlayerCarRide& stockRide,bool collectorsEdition,
                            NativePlayerCarRide& output,std::string& error) const;
private:
    void BuildBodyDependents(unsigned model,std::string_view modelName,int body,std::span<std::int16_t> parts) const;
    int Next(std::string_view model,unsigned slot,int cursor=-1,int level=-1,std::uint32_t key=0) const;
    struct Exclusion {unsigned model,slot;std::uint32_t key;};
    std::vector<Exclusion> exclusions_;
    std::vector<std::pair<unsigned,std::string>> dependentParts_,defaultColours_;
    std::uint32_t excludedVinylBrand_=0,excludedRacePaintBrand_=0;
    struct Model { std::uint32_t name, type, index, paint, renderKind; bool compositeSkin; int minimumWheelDiameter,maximumWheelDiameter; std::string partPrefix; };
    struct Override { std::uint32_t model, slot, first, second; };
    struct Part {
        std::uint32_t key;
        std::uint8_t kind, type, seedKind, attachmentLevel, category;
        std::uint16_t tags, descriptor, name;
    };
    struct TagTable {
        std::vector<std::uint16_t> lists;
        std::vector<std::pair<std::uint32_t,std::uint32_t>> values;
        std::vector<std::uint8_t> strings;
        std::vector<std::uint8_t> descriptors;
        std::vector<std::uint32_t> modelTypes;
    };
    std::vector<Model> models_;
    std::vector<Override> overrides_;
    std::vector<std::uint32_t> defaults_, types_;
    std::vector<std::vector<Part>> tables_;
    std::vector<TagTable> tags_;
};
}
