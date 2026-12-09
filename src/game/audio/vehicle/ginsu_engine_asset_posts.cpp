#include "game/audio/vehicle/carsfx_singleginsueng.h"

#include "core/hook.h"
#include "game/audio/effects/sfx_object.h"

namespace nfs::audio {
namespace {
template <class T>
const volatile T& Read(const void* object, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<const volatile Aliased*>(
        static_cast<const unsigned char*>(object) + offset);
}

struct AssetKeyWords {
    unsigned low;
    unsigned high;
    unsigned hash;
    unsigned name;
};

void* EngineRecord(void* holder) {
    const unsigned offset = Read<unsigned>(holder, 0x34) != 0 ? 0xd0u : 0x48u;
    return Read<void*>(holder, offset + 8u);
}

AssetKeyWords ReadAssetKey(const void* record, unsigned offset) {
    // Capture each raw DWORD in the original order; no float conversion or
    // wide load may merge these reads with a possibly aliased owner field.
    AssetKeyWords key;
    key.low = Read<unsigned>(record, offset);
    key.high = Read<unsigned>(record, offset + 4u);
    key.hash = Read<unsigned>(record, offset + 8u);
    key.name = Read<unsigned>(record, offset + 12u);
    return key;
}
}  // namespace

void* NFS_THISCALL CARSFX_SingleGinsuEng::PostEngineRecordPair(
    CARSFX_SingleGinsuEng* self) {
    auto* const fields = static_cast<volatile CARSFX_SingleGinsuEng*>(self);
    void* const link = fields->field_14;
    void* const owner = Read<void*>(link, 0x34);
    const unsigned state = Read<unsigned>(owner, 0x228);

    unsigned wanted;
    void* holder = fields->field_18;
    if (state == 1u || state == 2u) {
        fields->field_2c = 1u;
        const AssetKeyWords key = ReadAssetKey(EngineRecord(holder), 0x10u);
        SFXObj::PostAsset(self, key.low, key.high, key.hash, key.name,
                          1u, 0u, 0u, 1u);
        holder = fields->field_18;
        wanted = 1u;
    } else {
        const AssetKeyWords key = ReadAssetKey(EngineRecord(holder), 0x10u);
        SFXObj::PostAsset(self, key.low, key.high, key.hash, key.name,
                          1u, 0u, 0xffffffffu, 1u);
        holder = fields->field_18;
        fields->field_2c = 1u;
        wanted = 0xffffffffu;
    }

    // PostAsset can replace the holder or its selected record. The second key
    // comes from the fresh holder and fresh +0x34 selection, not the first key.
    const AssetKeyWords key = ReadAssetKey(EngineRecord(holder), 0x20u);
    return SFXObj::PostAsset(self, key.low, key.high, key.hash, key.name,
                             1u, 5u, wanted, 1u);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004e8930, nfs::audio::CARSFX_SingleGinsuEng::PostEngineRecordPair);
NFS_DIAGNOSTIC_CODE(0x004e8930, nfs::audio::CARSFX_SingleGinsuEng::PostEngineRecordPair);
