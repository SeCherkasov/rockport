#pragma once

namespace nfs::render {

struct __attribute__((may_alias)) SunRecord;
static_assert(sizeof(SunRecord*) == 4);

namespace detail {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SunRecord* currentSunRecord __asm__("currentSunRecord");
#endif
}  // namespace detail

// Selects the track's sun and owns the five published flare-texture slots.
class SunResources final {
public:
    // Returns the final resolved texture, as does the native loading entry.
    static void* LoadTrack();
    static SunRecord*& CurrentRecordSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return detail::currentSunRecord;
#else
        return *reinterpret_cast<SunRecord**>(0x00916054u);
#endif
    }

    static unsigned ClearTextures();
    static constexpr unsigned PositionRecordBytes = 0x110u;

    static void* FlareTexture(unsigned index) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        // The index comes from a track resource record.
        return index < FlareTextureCount ? FlareTextureCell(index) : nullptr;
#else
        return FlareTextureCell(index);
#endif
    }

    static const float* Position() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return position_;
#else
        return reinterpret_cast<const float*>(0x009175a0u);
#endif
    }
    // Physical full reply of the native selection entry, including no-match.
    static unsigned SelectCurrent(unsigned key) __attribute__((naked));

private:
    static constexpr unsigned FlareTextureCount = 5;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static void* volatile flareTextures_[FlareTextureCount];
    static float position_[3];
#endif

    static void* volatile& FlareTextureCell(unsigned index) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return flareTextures_[index];
#else
        return *reinterpret_cast<void* volatile*>(0x00915a18u + index * 4u);
#endif
    }

    static void SetPositionWord(unsigned index, unsigned bits);
    static void ClearPosition();
    static unsigned long long PrepareCurrentSelection(unsigned key, unsigned incomingReply);
    static void SelectTrackSun();
    static void* ResolveAndPublishTexture(unsigned slot, unsigned key);
};

}  // namespace nfs::render
