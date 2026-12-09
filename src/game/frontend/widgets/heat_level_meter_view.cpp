#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/frontend/widgets/heat_level_meter.h"
#include "game/frontend/widgets/feobject.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
using Hash = unsigned(const char*, ...);
using Texture = void(void*, unsigned);

template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
}  // namespace

void HeatLevelMeter::Refresh() {
    auto* const fields = static_cast<volatile HeatLevelMeter*>(this);
    const float one = NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    volatile float level = one;
    const long double initialFloor = fields->minimum;
    volatile float floor = initialFloor;
    const long double heat = fields->target;
    long double shown = one;
    if (heat - initialFloor >= one) {
        long double low = initialFloor;
        long double counted = one;
        do {
            low += NFS_OBJ(sharedUnitAndBaseInterface, .unity);
            counted += NFS_OBJ(sharedUnitAndBaseInterface, .unity);
        } while (heat - low >= NFS_OBJ(sharedUnitAndBaseInterface, .unity));
        level = counted;
        floor = low;
        if (counted < NFS_OBJ(earlySharedFloatFive)) {
            shown = counted;
        } else {
            shown = NFS_OBJ(earlySharedFloatFive);
            level = NFS_OBJ(earlySharedFloatFive);
        }
    }
    const char* const format = reinterpret_cast<const char*>(NFS_AT(rdata_008B7328));
    const unsigned levelKey = CodeAt<Hash>(0x00573140u)(format, static_cast<double>(shown));
    void* const levelImage = fields->levelImage;
    CodeAt<Texture>(0x00515b90u)(levelImage, levelKey);
    const unsigned overlayKey = CodeAt<Hash>(0x00573140u)(format, static_cast<double>(level));
    void* const overlayImage = fields->overlayImage;
    CodeAt<Texture>(0x00515b90u)(overlayImage, overlayKey);
    const long double previous = fields->previousTarget;
    const long double current = fields->target;
    if (!(current == previous)) {
        void* const image = fields->overlayImage;
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(image), 0x209c24u, 1);
    }
    const long double next = static_cast<long double>(floor) + NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    level = next;
    if (!(next >= floor)) {
        return;
    }
    for (int remaining = 10; remaining >= 0;) {
        --remaining;
        level = static_cast<long double>(level) - NFS_OBJ(earlySharedFloat0p1);
        const long double test = static_cast<long double>(level) + NFS_OBJ(sharedFloat5eMinus4);
        unsigned script;
        if (test >= fields->value) {
            script = 0xccfau;
        } else if (test >= fields->target) {
            script = 0x13ff6cu;
        } else {
            script = 0x63cu;
        }
        // The native eleventh slot is +0x20, immediately before the ten LEDs.
        void* const image = remaining >= 0 ? fields->leds[remaining] : fields->overlayImage;
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(image), script, 1);
        if (!(level >= floor)) {
            break;
        }
    }
}

void NFS_THISCALL HeatLevelMeter::RefreshStorage(HeatLevelMeter* self) {
    self->Refresh();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a5aa0, nfs::frontend::HeatLevelMeter::RefreshStorage);
NFS_DIAGNOSTIC_CODE(0x007a5aa0, nfs::frontend::HeatLevelMeter::RefreshStorage);

namespace nfs::frontend {

void NFS_THISCALL RefreshHeatMeterFromOwner(void* owner) {
    HeatLevelMeter::RefreshStorage(
        reinterpret_cast<HeatLevelMeter*>(static_cast<char*>(owner) + 0x10));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007aa290, nfs::frontend::RefreshHeatMeterFromOwner);
NFS_DIAGNOSTIC_CODE(0x007aa290, nfs::frontend::RefreshHeatMeterFromOwner);
