#include "game/time/published_clock_ticks.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/menuzonetrigger.h"

#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
extern "C" unsigned MenuZoneRefreshWord(void* self, unsigned value);
extern "C" unsigned MenuZoneRunningWord(void* node, unsigned key, unsigned value);
extern "C" unsigned MenuZoneStartWord(void* node, unsigned value);
namespace {
constexpr unsigned kSelected = 0x5079c8f8u;
constexpr unsigned kAlternate = 0x0280164fu;
unsigned Clock() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(publishedWorldClockTicks));
}
unsigned ElapsedStatus(unsigned difference, volatile int* elapsed) {
    unsigned short status;
    // This is native S-4. Keep store/FILD/FMUL/FCOMP/status in one window:
    // no binary32 rounding or private spill of the extended intermediate.
    asm volatile("movl %[delta], (%[scratch])\n\tfildl (%[scratch])\n\t"
                 "fmuls %[scale]\n\tfcomps %[limit]\n\tfnstsw %%ax\n\t"
                 : "=a"(status)
                 : [delta] "r"(difference), [scratch] "r"(elapsed),
                   [scale] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedQuarterMillisecond))),
                   [limit] "m"(*reinterpret_cast<const float*>(NFS_AT(rdata_0089F274)))
                 : "memory", "cc", "st");
    return status;
}
}

MenuZoneTrigger::UpdateResult MenuZoneTrigger::FinishPresentation(
    void* heldIcon, unsigned childKey, unsigned value) {
    if (heldIcon != nullptr) {
        value = MenuZoneRunningWord(heldIcon, kSelected, value);
        if ((value & 0xffu) == 0) {
            value = MenuZoneRunningWord(heldIcon, kAlternate, value);
            if ((value & 0xffu) == 0) value = MenuZoneStartWord(heldIcon, value);
        }
    }
    auto* const fields = static_cast<volatile MenuZoneTrigger*>(this);
    void* const child = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(fields->package), childKey);
    value = reinterpret_cast<unsigned>(child);
    if (child == nullptr) return {value, false};
    value = MenuZoneRunningWord(child, kSelected, value);
    if ((value & 0xffu) != 0) return {value, false};
    value = MenuZoneStartWord(child, value);
    return {value, true};
}

MenuZoneTrigger::UpdateResult MenuZoneTrigger::AdvancePresentation(
    unsigned initialWord, volatile int* elapsed) {
    auto* const fields = static_cast<volatile MenuZoneTrigger*>(this);
    if ((initialWord & 0xffu) != 0) {
        fields->pulseRequested = 0;
        const unsigned now = Clock();
        fields->selectionStamp = now;
        void* const heldIcon = fields->alternateIcon;
        const unsigned value = MenuZoneRefreshWord(this, now);
        return FinishPresentation(heldIcon, 0xa206a0b4u, value);
    }
    const unsigned stamp = fields->selectionStamp;
    if (stamp == 0 || stamp == 0x7fffffffu) return {stamp, false};
    const unsigned difference = Clock() - stamp;
    unsigned value = (stamp & 0xffff0000u) | ElapsedStatus(difference, elapsed);
    if ((value & 0x100u) != 0) return {value, false};
    const unsigned active = fields->selectionActive;
    value = (value & 0xffffff00u) | active;
    fields->selectionStamp = 0;
    if (active == 0) return {MenuZoneRefreshWord(this, value), false};
    void* const heldIcon = fields->icon;
    value = MenuZoneRefreshWord(this, value);
    return FinishPresentation(heldIcon, 0x0a729b1bu, value);
}
}  // namespace nfs::frontend
