#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace nfs::frontend::native {

inline constexpr std::size_t kNoObject = static_cast<std::size_t>(-1);

struct NativeRecord {
    std::uint16_t tag = 0;
    std::vector<std::uint8_t> bytes;
};

struct NativeTrackKey {
    std::int32_t time = 0;
    std::vector<std::uint32_t> words;
};

struct NativeTrack {
    std::uint8_t kind = 0, size = 0, interpolation = 0, flags = 0;
    std::int8_t output = 0;
    std::uint32_t duration = 0;
    NativeTrackKey base;
    std::vector<NativeTrackKey> keys;
};

struct NativeScriptEvent {
    std::uint32_t message = 0, kind = 0, position = 0;
};

struct NativeScriptSignal {
    std::uint32_t objectGuid = 0, scriptHash = 0, message = 0, kind = 0;
};

struct NativeScript {
    std::string name;
    std::uint32_t hash = 0, length = 0, flags = 0, nextHash = 0;
    std::vector<NativeTrack> tracks;
    std::vector<NativeRecord> records;
    std::vector<NativeScriptEvent> events;
};

// Runtime links use indices and native containers; no serialized DWORD is
// treated as a pointer. Slots retain the FNG's exact binary32/integer words.
struct NativeObject {
    std::uint32_t kind = 0, guid = 0, hash = 0, flags = 0;
    std::uint16_t resource = 0xffff;
    std::uint32_t resourceHash = 0, parentGuid = 0, imageFlags = 0;
    std::string name, label;
    std::u16string text;
    std::uint32_t textHash = 0xffffffffu, justification = 0;
    std::uint32_t fontHash = 0, lineAdvance = 0, width = 0;
    std::size_t parent = kNoObject;
    std::vector<std::size_t> children;
    std::vector<std::uint32_t> slots;
    std::vector<NativeRecord> records, messages;
    std::vector<NativeScript> scripts;
    std::uint32_t currentScriptHash = 0;
    std::int32_t scriptTime = 0;
    std::vector<NativeScriptSignal> pendingEvents;
    std::string animationError;

    float FloatAt(std::size_t byteOffset, float fallback = 0) const;
    std::uint32_t WordAt(std::size_t byteOffset, std::uint32_t fallback = 0) const;
    bool SelectScript(std::uint32_t scriptHash, std::int32_t time = 0);
    void Advance(std::int32_t elapsedMilliseconds);
};

struct NativeLibraryReference {
    std::uint32_t guid = 0, packageHash = 0, objectGuid = 0;
};

class NativePackage {
public:
    void SetTreeVisible(std::uint32_t hash,bool visible) {
        const auto apply=[&](auto&& self,NativeObject& object)->void {
            object.flags=(object.flags&~1u)|(visible?0u:1u)|0x02400000u;
            for(auto child:object.children)self(self,Objects()[child]);
        };
        for(auto& object:Objects())if(object.hash==hash)apply(apply,object);
    }
    static bool ReadLibraries(std::span<const std::uint8_t> bytes,
                              std::vector<std::string>& names, std::string& error);
    // Library packages must already be loaded, as in PackageReader::Build.
    bool Read(std::span<const std::uint8_t> bytes, std::string& error,
              std::span<const NativePackage* const> libraries = {});
    std::string_view Name() const { return name_; }
    std::uint32_t Hash() const { return hash_; }
    std::span<NativeObject> Objects() { return objects_; }
    std::span<const NativeObject> Objects() const { return objects_; }
    std::span<const std::size_t> Roots() const { return roots_; }
    std::span<const std::string> Libraries() const { return libraries_; }
    NativeObject* FindGuid(std::uint32_t guid);
    const NativeObject* FindGuid(std::uint32_t guid) const;
    NativeObject* FindHash(std::uint32_t hash);
    const NativeObject* FindHash(std::uint32_t hash) const;
    // FEString::Clone/FEPackage::AdoptObject for transient text leaves.
    // Recycled slots keep every existing object index stable.
    std::uint32_t CloneLeaf(std::uint32_t sourceGuid,std::uint32_t recycledGuid=0) {
        const auto* source=FindGuid(sourceGuid);
        if(!source||source->kind!=2||!source->children.empty())return 0;
        NativeObject copy=*source;
        std::uint32_t guid=1;
        for(const auto& object:objects_) {
            if(object.guid==0xffffffffu)return 0;
            if(object.guid>=guid)guid=object.guid+1;
        }
        copy.guid=guid;copy.parent=kNoObject;copy.parentGuid=0;
        copy.currentScriptHash=0;copy.scriptTime=0;copy.pendingEvents.clear();
        copy.flags=(copy.flags&~1u)|0x02400000u;
        if(recycledGuid)for(std::size_t i=0;i<objects_.size();++i)
            if(objects_[i].guid==recycledGuid&&(objects_[i].flags&1u)&&objects_[i].children.empty()) {
                objects_[i]=std::move(copy);roots_.push_back(i);return guid;
            }
        objects_.push_back(std::move(copy));roots_.push_back(objects_.size()-1);return guid;
    }
    bool RetireLeaf(std::uint32_t guid) {
        for(std::size_t i=0;i<objects_.size();++i)if(objects_[i].guid==guid) {
            auto& object=objects_[i];
            if(object.kind!=2||!object.children.empty()||object.parent!=kNoObject)return false;
            object.flags|=0x02400001u;object.currentScriptHash=0;
            object.scripts.clear();object.messages.clear();object.pendingEvents.clear();
            for(auto it=roots_.begin();it!=roots_.end();)if(*it==i)it=roots_.erase(it);else ++it;
            return true;
        }
        return false;
    }
    void Advance(std::int32_t elapsedMilliseconds);
    std::span<const NativeRecord> Messages() const { return messages_; }
    std::span<const NativeScriptSignal> PendingEvents() const { return events_; }
    void ClearEvents() { events_.clear(); }
    std::vector<NativeScriptSignal> TakeScriptEvents();

private:
    std::string name_;
    std::uint32_t hash_ = 0;
    std::vector<NativeObject> objects_;
    std::vector<std::size_t> roots_;
    std::vector<std::string> libraries_;
    std::vector<NativeScriptSignal> events_;
    std::vector<NativeRecord> messages_;
};

}  // namespace nfs::frontend::native
