#include "game/render/textures/profile_textures.h"
#include "game/render/textures/profile_texture_catalog.h"
#include "game/render/textures/frontend_textures.h"
#include "game/file/archives/resource_file.h"
#include "game/file/archives/chunk_registration.h"
#include "game/file/archives/loaded_texture_header_ring.h"
#include "game/file/archives/texture_pack_header_bindings.h"
#include "game/string/string.h"
#include "core/opaque.h"

#include <array>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <new>
#include <string>
#include <utility>
#include <unordered_set>
#include <vector>

namespace nfs::render {
// Deliberately bypasses the overlay: persistent bindings and resource ownership
// always use the ordinary texture registry and its record-keyed cache.
void* GetTextureInfo_503400(unsigned key, int warn, int unloaded);

namespace {
struct Mapping {
    unsigned replacement;
    void* resident = nullptr;
    bool inPack = false;
    bool permitted = false;
};
struct PackIdentity {
    unsigned key;
    unsigned nameHash;
};
struct SupplementalPack {
    std::string metadataPath, packPath;
    file::ResourceFile* resource;
};
struct AlignedPackDelete {
    void operator()(unsigned char* value) const noexcept {
        ::operator delete[](value,std::align_val_t(128));
    }
};
using AlignedPackBytes=std::unique_ptr<unsigned char[],AlignedPackDelete>;
struct PreparedTextures {
    std::map<unsigned, Mapping> mappings;
    // Published with Ready. Entries refer to stable map nodes, so a lookup
    // always reads the current resident record, including a null record.
    std::array<const std::map<unsigned, Mapping>::value_type*, 1024> readySlots{};
    std::string metadataPath;
    std::string packPath;
    file::ResourceFile* resource = nullptr;
    AlignedPackBytes packBytes;
    std::vector<PackIdentity> identities;
    std::vector<SupplementalPack> supplemental;
    ProfileTextureState state = ProfileTextureState::Empty;
    bool active = false;
    bool releasing = false;
};
PreparedTextures prepared;

std::size_t MappingSlot(unsigned key) {
    return (key ^ (key >> 16)) & (prepared.readySlots.size() - 1);
}

void IndexReadyMappings() {
    auto& slots = prepared.readySlots;
    slots.fill(nullptr);
    if (prepared.mappings.size() > slots.size() / 2) return;
    for (const auto& entry : prepared.mappings) {
        auto slot = MappingSlot(entry.first);
        while (slots[slot]) slot = (slot + 1) & (slots.size() - 1);
        slots[slot] = &entry;
    }
}

void* LookupReadyTexture(unsigned key, void* baseline) {
    const auto& slots = prepared.readySlots;
    if (prepared.mappings.size() > slots.size() / 2) {
        const auto found = prepared.mappings.find(key);
        return found == prepared.mappings.end() ? baseline : found->second.resident;
    }
    auto slot = MappingSlot(key);
    while (const auto* entry = slots[slot]) {
        if (entry->first == key) return entry->second.resident;
        slot = (slot + 1) & (slots.size() - 1);
    }
    return baseline;
}

bool ReadMappings(const char* path,std::map<unsigned,Mapping>& mappings) {
    ProfileTextureCatalog catalog;std::string error;
    if(!catalog.Load(path,error))return false;
    for(const auto& [key,entry]:catalog.Mappings())if(entry.permitted)
        mappings.emplace(key,Mapping{entry.replacement,nullptr,false,true});
    return true;
}

bool Header(std::ifstream& input, std::uint64_t at, unsigned& tag,
            std::uint64_t& end, std::uint64_t limit) {
    if (limit - at < 8) return false;
    unsigned char bytes[8];
    input.seekg(static_cast<std::streamoff>(at));
    input.read(reinterpret_cast<char*>(bytes), sizeof(bytes));
    if (!input) return false;
    auto word = [&](unsigned offset) {
        return unsigned(bytes[offset]) | (unsigned(bytes[offset + 1]) << 8) |
               (unsigned(bytes[offset + 2]) << 16) |
               (unsigned(bytes[offset + 3]) << 24);
    };
    tag = word(0);
    end = at + 8u + word(4);
    return end <= limit;
}

bool PackHeader(std::ifstream& input, std::uint64_t at, std::uint64_t end,
                std::vector<PackIdentity>& identities,
                std::unordered_set<unsigned>& recordKeys) {
    bool described = false;
    unsigned records = 0, names = 0;
    while (at < end) {
        unsigned tag;
        std::uint64_t childEnd;
        if (!Header(input, at, tag, childEnd, end)) return false;
        if (tag == 0x33310001u) {
            if (childEnd - at - 8 < sizeof(file::TexturePackHeader)) return false;
            char name[28];
            input.seekg(static_cast<std::streamoff>(at + 12));
            input.read(name, sizeof(name));
            bool terminated = false;
            for (char c : name) terminated |= c == 0;
            if (!input || !terminated) return false;
            unsigned key;
            input.seekg(static_cast<std::streamoff>(at + 8 + 0x60));
            input.read(reinterpret_cast<char*>(&key), sizeof(key));
            if (!input) return false;
            identities.push_back({key, str::Hash(name)});
            described = true;
        } else if (tag == 0x33310004u) {
            if ((childEnd - at - 8) % 0x7c != 0) return false;
            records += static_cast<unsigned>((childEnd - at - 8) / 0x7c);
            for (std::uint64_t record = at + 8; record < childEnd; record += 0x7c) {
                unsigned key;
                input.seekg(static_cast<std::streamoff>(record + 0x24));
                input.read(reinterpret_cast<char*>(&key), sizeof(key));
                if (!input) return false;
                recordKeys.insert(key);
            }
        } else if (tag == 0x33310005u) {
            if ((childEnd - at - 8) % 0x20 != 0) return false;
            names += static_cast<unsigned>((childEnd - at - 8) / 0x20);
        }
        at = childEnd;
    }
    return described && records != 0 && records == names;
}

// Preflight only the standard TPK envelope, without loading its pixel data or
// changing it. The existing chunk loader handles relocation, registry
// publication and corresponding unpublication.
bool StandardTexturePack(const char* path, std::vector<PackIdentity>& identities,
                         std::unordered_set<unsigned>& recordKeys) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input) return false;
    const auto length = input.tellg();
    if (length < 8 || length > std::numeric_limits<unsigned>::max()) return false;
    const auto size = static_cast<std::uint64_t>(length);
    bool header = false, transfer = false;
    for (std::uint64_t at = 0; at < size;) {
        unsigned tag;
        std::uint64_t end;
        if (!Header(input, at, tag, end, size)) return false;
        if (tag == 0xb3300000u) {
            for (std::uint64_t child = at + 8; child < end;) {
                unsigned childTag;
                std::uint64_t childEnd;
                if (!Header(input, child, childTag, childEnd, end)) return false;
                if (childTag == 0xb3310000u &&
                    !PackHeader(input, child + 8, childEnd, identities, recordKeys))
                    return false;
                header |= childTag == 0xb3310000u;
                transfer |= childTag == 0xb3320000u;
                child = childEnd;
            }
        } else if (tag == 0xb3320000u) {
            transfer = true;
        } else if (tag != 0 && tag != 0xb0300100u) {
            return false;
        }
        at = end;
    }
    return header && transfer;
}

void* FindPreparedRecord(unsigned key) {
    auto* const head = ::nfs::OpaqueAt<file::TexturePackHeaderStream>(
        NFS_ADDR(file::LoadedTextureHeaderRing()));
    for (auto* pack = head->next; pack != head; pack = pack->next) {
        if (!IsProfileTexturePack(pack)) continue;
        if (void* const record = file::TextureRecordRegistry::FindReady(pack, key))
            return record;
    }
    return nullptr;
}
}  // namespace

bool PrepareProfileTextures(const char* metadataPath, const char* packPath) {
    if (metadataPath == nullptr || packPath == nullptr || prepared.releasing) return false;
    // Failed residency is reported only after all queued owners have loaded.
    // An explicit new request can then re-read corrected files without pumping
    // pending I/O here or retaining the old mapping's borrowed records.
    if (prepared.state == ProfileTextureState::Failed && !prepared.active)
        ReleaseProfileTextures();
    if (prepared.resource != nullptr) {
        return prepared.metadataPath == metadataPath && prepared.packPath == packPath &&
               prepared.state != ProfileTextureState::Failed;
    }
    std::map<unsigned, Mapping> mappings;
    std::vector<PackIdentity> identities;
    std::unordered_set<unsigned> recordKeys;
    if (!ReadMappings(metadataPath, mappings) ||
        !StandardTexturePack(packPath, identities, recordKeys) ||
        file::ResourceLoading::FilePool() == nullptr) return false;
    // Supplied TexWizard metadata spells this new opacity texture with a
    // leading underscore, but its actual TPK record retains the original name:
    // TRNS_GCGRASS_LD_ROUGH_SANDA_01_OPACITY, D97A7DA0 (not 94C5AD1F).
    // Normalize only this witnessed pair, and still require the pack's record.
    for(auto& [key,mapping]:mappings)
        mapping.replacement=ProfileTextureReplacementKey(key,mapping.replacement,
            recordKeys.count(key)!=0,recordKeys.count(mapping.replacement)!=0);
    for (auto& [key, mapping] : mappings)
        mapping.inPack = recordKeys.count(mapping.replacement) != 0;
    auto* const resource = file::ResourceFile::Create(packPath, 1, 0, 0, 0);
    if (resource->size == 0) {
        // No asynchronous read was enqueued; allow normal owner destruction.
        resource->loaded = 1;
        file::ResourceFile::Unload(resource);
        return false;
    }
    // The full TexWizard archive exceeds the legacy resource heap.
    // BindMatchingTransfer aligns absolute block addresses to 128. The TPK's
    // serialized padding assumes the file image itself has this alignment;
    // ordinary new[] can shift every pixel source into that padding.
    // Keep the aligned backing alive through chunk unregistration.
    AlignedPackBytes packBytes{static_cast<unsigned char*>(::operator new[](
        resource->size,std::align_val_t(128),std::nothrow))};
    if (!packBytes) {
        resource->loaded = 1;
        file::ResourceFile::Unload(resource);
        return false;
    }
    resource->data = packBytes.get();
    resource->owns_data = 0;
    prepared.packBytes = std::move(packBytes);
    prepared.mappings = std::move(mappings);
    prepared.metadataPath = metadataPath;
    prepared.packPath = packPath;
    prepared.resource = resource;
    prepared.identities = std::move(identities);
    prepared.state = ProfileTextureState::Loading;
    resource->BeginLoad(nullptr, 0);
    return true;
}

bool PrepareSupplementalProfileTextures(const char* metadataPath, const char* packPath) {
    if (!metadataPath || !packPath || !prepared.resource || prepared.releasing) return false;
    for (const auto& pack : prepared.supplemental)
        if (pack.metadataPath == metadataPath && pack.packPath == packPath)
            return prepared.state != ProfileTextureState::Failed;
    if (prepared.active) return false;
    std::map<unsigned,Mapping> mappings;
    std::vector<PackIdentity> identities;
    std::unordered_set<unsigned> keys;
    if (!ReadMappings(metadataPath,mappings) ||
        !StandardTexturePack(packPath,identities,keys)) return false;
    for (const auto& identity : identities)
        for (const auto& existing : prepared.identities)
            if (identity.key == existing.key || identity.nameHash == existing.nameHash) return false;
    for (auto& [key,mapping] : mappings) {
        // Supplemental records must belong to this private pack; a baseline
        // registry hit must never disguise a missing authored replacement.
        if (prepared.mappings.count(key) || !keys.count(mapping.replacement)) return false;
        for (const auto& [oldKey,existing] : prepared.mappings)
            if (existing.replacement == mapping.replacement) return false;
        mapping.inPack=true;
    }
    auto* resource=file::ResourceFile::Create(packPath,1,0,0,0);
    if (!resource->size) {
        resource->loaded=1;
        file::ResourceFile::Unload(resource);
        return false;
    }
    prepared.mappings.merge(mappings);
    prepared.identities.insert(prepared.identities.end(),identities.begin(),identities.end());
    prepared.supplemental.push_back({metadataPath,packPath,resource});
    prepared.state=ProfileTextureState::Loading;
    resource->BeginLoad(nullptr,0);
    return true;
}

ProfileTextureState ProfileTexturesState() {
    if (prepared.resource == nullptr || prepared.state == ProfileTextureState::Ready ||
        prepared.resource->loaded == 0) return prepared.state;
    if (prepared.resource->data != prepared.packBytes.get()) prepared.packBytes.reset();
    for (const auto& pack : prepared.supplemental)
        if (!pack.resource->loaded) return ProfileTextureState::Loading;
    // Resolve once after chunk publication. Do not cache a partial set or use
    // the default texture to report a missing replacement as ready.
    bool complete = true;
    for (auto& [key, mapping] : prepared.mappings) {
        mapping.resident = mapping.inPack ? FindPreparedRecord(mapping.replacement)
            : GetTextureInfo_503400(mapping.replacement, 0, 0);
        complete &= mapping.resident != nullptr;
    }
    prepared.state = complete ? ProfileTextureState::Ready : ProfileTextureState::Failed;
    if (complete) IndexReadyMappings();
    return prepared.state;
}

std::size_t ProfileTextureMappingCount() { return prepared.mappings.size(); }
std::size_t ProfileTextureResourceBytes() {
    std::size_t bytes=prepared.resource ? prepared.resource->size : 0;
    for (const auto& pack : prepared.supplemental) bytes+=pack.resource->size;
    return bytes;
}
bool ProfileTexturesActive() { return prepared.active; }
bool SetProfileTexturesActive(bool enabled) {
    if (enabled && ProfileTexturesState() != ProfileTextureState::Ready) return false;
    prepared.active = enabled;
    return true;
}

void* ResolveProfileTexture(unsigned baselineKey, void* baselineRecord) {
    if (!prepared.active) return baselineRecord;
    return LookupReadyTexture(baselineKey, baselineRecord);
}

void* ResolvePreparedProfileTexture(unsigned baselineKey, void* baselineRecord) {
    if (prepared.state != ProfileTextureState::Ready) return nullptr;
    return LookupReadyTexture(baselineKey, baselineRecord);
}

void* ResolveProfileTextureRecord(void* baselineRecord) {
    if (!prepared.active || baselineRecord == nullptr) return baselineRecord;
    unsigned key;
    __builtin_memcpy(&key, static_cast<const unsigned char*>(baselineRecord) + 0x24,
                     sizeof(key));
    return ResolveProfileTexture(key, baselineRecord);
}

bool IsProfileTexturePack(const void* pack) {
    if (prepared.identities.empty() || pack == nullptr) return false;
    const auto* const stream = static_cast<const file::TexturePackHeaderStream*>(pack);
    const auto* const header = stream->header;
    if (header == nullptr) return false;
    const unsigned nameHash = stream->nameHash;
    const unsigned key = header->key;
    for (const auto& identity : prepared.identities)
        if (identity.key == key && identity.nameHash == nameHash) return true;
    return false;
}

bool IsProfileTextureRecord(const void* record) {
    if (prepared.identities.empty() || record == nullptr) return false;
    void* owner;
    __builtin_memcpy(&owner, static_cast<const unsigned char*>(record) + 0x68,
                     sizeof(owner));
    return IsProfileTexturePack(owner);
}

void ReleaseProfileTextures() {
    if (prepared.releasing) return;
    prepared.releasing = true;
    prepared.active = false;
    FrontendTextures::ReleaseProfileCubes();
    auto* const resource = prepared.resource;
    prepared.resource = nullptr;
    // Unload may service queued reads and invoke unrelated completion handlers.
    // Detach every raw owner before the first call, not after each destruction.
    auto supplemental = std::move(prepared.supplemental);
    prepared.supplemental.clear();
    prepared.readySlots.fill(nullptr);
    prepared.mappings.clear();
    prepared.metadataPath.clear();
    prepared.packPath.clear();
    prepared.state = ProfileTextureState::Empty;
    if (resource != nullptr) file::ResourceFile::Unload(resource);
    prepared.packBytes.reset();
    for (const auto& pack : supplemental) file::ResourceFile::Unload(pack.resource);
    // Keep private identities through the last unpublication so a reentrant
    // baseline lookup cannot acquire records from a pack being destroyed.
    prepared.identities.clear();
    prepared.releasing = false;
}
}  // namespace nfs::render
