#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/controllers/tunnel_sound_detail.h"
#include "game/audio/curves/sound_curves.h"
#include "core/field.h"
#include "core/x87.h"
namespace nfs::math {
void NormalisePlanar(float*, const float*);
void NFS_THISCALL PublishClampedInterpolation(void*);
template<unsigned Offset> long double NFS_THISCALL Length3AtOffset(void*);
}

namespace nfs::audio {
using namespace tunneldetail;
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

long double Wide(float value) {
    return value;
}

// A word copied with `mov`, whatever type the cell is read as elsewhere.
unsigned ReadWord(const void* cell) {
    unsigned word;
    __builtin_memcpy(&word, cell, 4);
    return word;
}

unsigned FloatWord(const volatile float& value) {
    unsigned word;
    __builtin_memcpy(&word, const_cast<const float*>(&value), 4);
    return word;
}

// The drive-by event handed to the sound manager at 0x00911F80. The words
// at +0xC and +0x1C are never written by the original (0x004BE6E6..).
struct DriveByEvent {
    int kind;
    void* source;
    float speed;
    unsigned unset0;
    unsigned place[3];
    unsigned unset1;
    int type;
};
static_assert(sizeof(DriveByEvent) == 0x24, "36-byte drive-by event");

using PostEventFn = void* NFS_THISCALL(void* self, DriveByEvent* event);

// The speed of the body at +0x34 of `owner`, written out as the original
// does in the first half: |(+0x50, +0x54, +0x58)|, x squared first.
long double SourceSpeed(void* owner) {
    unsigned char* const body = At<unsigned char*>(owner, 0x34);
    const long double z = At<float>(body, 0x58);
    const long double y = At<float>(body, 0x54);
    const long double x = At<float>(body, 0x50);
    return ::nfs::SquareRoot(x * x + y * y + z * z);
}

void RegenerateSpeedGain(long double speed) {
    auto& curve = sound_curves::TunnelSpeed();
    curve.input = static_cast<float>(speed);
    ::nfs::math::PublishClampedInterpolation(&curve);
}

// Posts the event to the manager and, when it answers an object, to that.
void PostDriveBy(DriveByEvent* event) {
    void* const manager = NFS_OBJ(bss_00911F80);
    void* const target = Slot<PostEventFn>(manager, 0xc)(manager, event);
    if (target != nullptr) {
        Slot<PostEventFn>(target, 0xc)(target, event);
    }
}

}
// 0x004be4a0: callback-visible state is published before each event.
void TunnelSoundController::UpdateDriveBy(float step) {
    const long double first = Wide(approachCooldown) - step;
    approachEvent = 0u;
    exitEvent = 0u;
    approachCooldown = static_cast<float>(first);
    if (first < NFS_OBJ(sharedFloatZero)) {
        StoreBits(approachCooldown, 0u);
    }
    const long double second = Wide(exitCooldown) - step;
    exitCooldown = static_cast<float>(second);
    if (second < NFS_OBJ(sharedFloatZero)) {
        StoreBits(exitCooldown, 0u);
    }
    driveByKind = 0;

    unsigned char* const car = At<unsigned char*>(base.car, 0x34);
    float heading[2];
    ::nfs::StoreWord(heading, 0x0, ReadWord(car + 0x10));
    heading[1] = At<float>(car, 0x14);
    float unit[2];
    ::nfs::math::NormalisePlanar(unit, heading);
    const long double reach =
        Wide(At<float>(At<void*>(base.car, 0x34), 0xa4)) *
        NFS_OBJ(rdata_0089655C, .field_00);
    volatile float ahead_x = Wide(unit[0]) * reach;
    volatile float ahead_y = Wide(unit[1]) * reach;
    volatile float probe_x = Wide(ahead_x) + At<float>(car, 0x40);
    volatile float probe_y = Wide(ahead_y) + At<float>(car, 0x44);
    unsigned probe[3];
    probe[2] = ReadWord(At<unsigned char*>(base.owner, 0x34) +
                           0x48);
    probe[0] = FloatWord(probe_x);
    probe[1] = FloatWord(probe_y);

    driveByKind = 3;
    void* type = FindTunnel(reinterpret_cast<const float*>(probe), 3);
    if (type == 0) {
        driveByKind = 4;
        type = FindTunnel(reinterpret_cast<const float*>(probe), 4);
        if (type == 0) {
            driveByKind = 5;
            type = FindTunnel(reinterpret_cast<const float*>(probe), 5);
            if (type == 0) {
                driveByKind = 0;
            }
        }
    }

    if (inTunnel == 0u) {
        // 0x004BE610: 0x5 + jp, a cooldown not below 0.01 replays only a
        // different kind.
        if (driveByKind != 0 &&
            (approachCooldown < NFS_OBJ(earlySharedFloat0p01) ||
             approachZone != type)) {
            RegenerateSpeedGain(SourceSpeed(base.car));
            if (sound_curves::TunnelSpeed().value > NFS_OBJ(earlySharedFloat0p01)) {
                approachEvent = 1u;
                approachZone = type;
                approachCooldown = 3.0f;
                StoreBits(eventPosition[0], probe[0]);
                StoreBits(eventPosition[1], probe[1]);
                eventPosition[2] =
                    Wide(At<float>(At<unsigned char*>(
                                              base.car, 0x34),
                                          0x48)) +
                    NFS_OBJ(earlySharedFloatTen, .value);
                RegenerateSpeedGain(SourceSpeed(base.car));
                StoreBits(approachGain, ReadWord(&sound_curves::TunnelSpeed().value));
                DriveByEvent event;
                event.source = base.car;
                event.kind = 4;
                event.speed = SourceSpeed(base.owner);
                event.type = reinterpret_cast<unsigned>(approachZone);
                event.place[1] = LoadBits(eventPosition[1]);
                event.place[2] = LoadBits(eventPosition[2]);
                event.place[0] = LoadBits(eventPosition[0]);
                PostDriveBy(&event);
            }
        }
        if (inTunnel == 0u) {
            return;
        }
    }
    if (driveByKind != 0 || tunnelKind != 3) {
        return;
    }
    // 0x004BE7A6: the same test on the second cooldown.
    if (!(exitCooldown < NFS_OBJ(earlySharedFloat0p01)) &&
        exitZone == type) {
        return;
    }
    RegenerateSpeedGain(SourceSpeed(base.car));
    if (!(sound_curves::TunnelSpeed().value > NFS_OBJ(earlySharedFloat0p01))) {
        return;
    }
    exitEvent = 1u;
    exitCooldown = 3.0f;
    exitZone = type;
    StoreBits(eventPosition[0], probe[0]);
    StoreBits(eventPosition[1], probe[1]);
    eventPosition[2] =
        Wide(At<float>(At<unsigned char*>(base.car, 0x34),
                              0x48)) +
        NFS_OBJ(earlySharedFloatTen, .value);
    RegenerateSpeedGain(::nfs::math::Length3AtOffset<0x50u>(
        At<void*>(base.car, 0x34)));
    StoreBits(exitGain, ReadWord(&sound_curves::TunnelSpeed().value));
    DriveByEvent event;
    event.kind = 5;
    event.source = base.car;
    event.speed = ::nfs::math::Length3AtOffset<0x50u>(
        At<void*>(base.owner, 0x34));
    event.place[1] = LoadBits(eventPosition[1]);
    event.place[2] = LoadBits(eventPosition[2]);
    event.type = 0;
    event.place[0] = LoadBits(eventPosition[0]);
    PostDriveBy(&event);
}

}  // namespace nfs::audio
