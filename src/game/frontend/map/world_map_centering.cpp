#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/sim/interface_index_storage.h"
#include "game/input/bindings/cursor_state.h"
#include "game/frontend/legacy/minimap.h"
#include "game/frontend/map/world_map_screen.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void* NFS_THISCALL PairOut_6515d0(void*, void*);
template<unsigned StoreA, unsigned RefA, unsigned StoreB, unsigned RefB>
void NFS_THISCALL PublishPairFrom(void*, const float*);
}
namespace nfs::frontend {
namespace {
template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(base)) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
volatile WorldMapScreen* View(WorldMapScreen* screen) { return screen; }
using PlayerCar = void* NFS_THISCALL(void*);

struct PlayerTarget {
    float position[2]; // The same pair is filled, projected, clamped and published.
    float heading[2];
};
struct RecentreFrame {
    float zoom;
    float centre[2];
    float span[2];
    float pair[2]; // Native's first and third getter share these physical cells.
};
static_assert(offsetof(RecentreFrame, centre)==4);
static_assert(offsetof(RecentreFrame, span)==12);
static_assert(offsetof(RecentreFrame, pair)==20);

const float& One() { return NFS_OBJ(sharedUnitAndBaseInterface, .unity); }
const float& Half() { return NFS_OBJ(sharedGeneralHalf); }

int ProjectPlayerTarget(WorldMapScreen* screen, float* point) {
    unsigned record;
    int level;
    // Native51FB82..51FBBC: each coordinate is narrowed independently.
    asm volatile("flds %[x]\n\tmovl %[track], %[record]\n\t"
                 "fsubs 0xac(%[record])\n\tfdivs 0xb4(%[record])\n\tfstps %[x]\n\t"
                 "flds 0xb0(%[record])\n\tfsubs %[y]\n\tfdivs 0xb4(%[record])\n\t"
                 "movl %[zoomCell], %[level]\n\tfadds %[one]\n\tfstps %[y]"
        : [x] "+m"(point[0]), [y] "+m"(point[1]),
          [record] "=&r"(record), [level] "=&r"(level)
        : [track] "m"(View(screen)->trackInfo),
          [zoomCell] "m"(View(screen)->zoomLevel), [one] "m"(One())
        : "st", "memory");
    return level;
}

unsigned char* ClampPlayerTarget(WorldMapScreen* screen, float* point, const float* zoom) {
    float upper;
    unsigned char* streamer;
    // Keep the lower half-extent wide and the upper bound F32. Native's
    // AH41/AH05 tests also determine what happens for unordered comparisons.
    asm volatile(
        "flds %[zoom]\n\tfdivrs %[one]\n\tfmuls %[half]\n\t"
        "flds %[one]\n\tfsub %%st(1), %%st\n\tfsts %[upper]\n\t"
        "flds %[x]\n\tfcomp %%st(2)\n\tfnstsw %%ax\n\ttestb $0x41, %%ah\n\t"
        "jne 1f\n\tflds %[x]\n\tjmp 2f\n1:\tfld %%st(1)\n2:\t"
        "flds %[upper]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\ttestb $5, %%ah\n\t"
        "jp 3f\n\tfstp %%st\n\tflds %[upper]\n3:\tfstps %[x]\n\tfstps %[upper]\n\t"
        "flds %[y]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\ttestb $0x41, %%ah\n\t"
        "jne 4f\n\tfstp %%st\n\tflds %[y]\n4:\t"
        "flds %[upper]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\ttestb $5, %%ah\n\t"
        "jp 5f\n\tfstp %%st\n\tflds %[upper]\n5:\t"
        "movl %[streamerCell], %[streamer]\n\tfstps %[y]"
        : [x] "+m"(point[0]), [y] "+m"(point[1]), [upper] "=m"(upper),
          [streamer] "=&r"(streamer)
        : [zoom] "m"(*zoom), [streamerCell] "m"(View(screen)->streamer),
          [one] "m"(One()), [half] "m"(Half())
        : "eax", "cc", "st", "st(1)", "st(2)", "memory");
    return streamer;
}

void ReadRecentreSpan(RecentreFrame& frame) {
    const int x = static_cast<int>(0u - static_cast<unsigned>(input::CursorState::Global().deltaX));
    const int y = static_cast<int>(0u - static_cast<unsigned>(input::CursorState::Global().deltaY));
    asm volatile("fildl %[x]\n\tfstps %[spanX]\n\tfildl %[y]\n\tfstps %[spanY]"
        : [spanX] "=m"(frame.span[0]), [spanY] "=m"(frame.span[1])
        : [x] "m"(x), [y] "m"(y) : "st", "memory");
}

int ScaleRecentreSpan(WorldMapScreen* screen, RecentreFrame& frame) {
    int level;
    // Do not cancel the two reciprocals: the intermediate stays wide, then
    // zoom and both spans each pass through their native F32 cells.
    const float& zero = NFS_OBJ(sharedFloatZero);
    asm volatile(
        "flds %[zero]\n\tflds %[pair]\n\tfucompp\n\tflds %[one]\n\t"
        "fnstsw %%ax\n\ttestb $0x44, %%ah\n\tjnp 1f\n\tfdivs %[pair]\n1:\t"
        "flds %[one]\n\tmovl %[zoomCell], %[level]\n\tfdiv %%st(1), %%st\n\tfstps %[zoom]\n\tfstp %%st\n\t"
        "flds %[zoom]\n\tfadd %%st, %%st\n\tflds %[spanX]\n\t"
        "fmul %%st(1), %%st\n\tfstps %[spanX]\n\tfmuls %[spanY]\n\tfstps %[spanY]"
        : [zoom] "=m"(frame.zoom), [spanX] "+m"(frame.span[0]),
          [spanY] "+m"(frame.span[1]), [level] "=&r"(level)
        : [pair] "m"(frame.pair[0]), [zero] "m"(zero), [one] "m"(One()),
          [zoomCell] "m"(View(screen)->zoomLevel)
        : "eax", "cc", "st", "st(1)", "memory");
    return level;
}

bool HasRecentreSpan(const RecentreFrame& frame) {
    unsigned active;
    const float& zero = NFS_OBJ(sharedFloatZero);
    asm volatile(
        "flds %[zero]\n\tflds %[x]\n\tfucompp\n\tfnstsw %%ax\n\t"
        "testb $0x44, %%ah\n\tjp 1f\n\t"
        "flds %[zero]\n\tflds %[y]\n\tfucompp\n\tfnstsw %%ax\n\t"
        "testb $0x44, %%ah\n\tjp 1f\n\txorl %%eax, %%eax\n\tjmp 2f\n"
        "1:\tmovl $1, %%eax\n2:"
        : "=&a"(active)
        : [zero] "m"(zero), [x] "m"(frame.span[0]), [y] "m"(frame.span[1])
        : "cc", "st", "st(1)", "memory");
    return active != 0;
}

void ShiftAndClampRecentre(WorldMapScreen* screen, RecentreFrame& frame) {
    // Native511C5C..511D06: X's quotient stays wide, Y's is first narrowed;
    // upper is F32 while its negated, wide predecessor is the lower bound.
    asm volatile(
        "flds %[x]\n\tfsubs %[half]\n\tflds %[y]\n\tfsubs %[half]\n\t"
        "flds %[spanX]\n\tfdivs %[width]\n\tflds %[spanY]\n\tfdivs %[height]\n\t"
        "fstps %[spanY]\n\tfxch %%st(2)\n\tfadd %%st(2), %%st\n\t"
        "fstps %[x]\n\tfstp %%st(1)\n\tfadds %[spanY]\n\tfstps %[y]\n\t"
        "flds %[zoom]\n\tfmuls %[half]\n\tfsubrs %[half]\n\tfsts %[zoom]\n\tfchs\n\t"
        "fld %%st\n\tflds %[x]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\tjne 1f\n\tfstp %%st\n\tflds %[x]\n1:\t"
        "flds %[zoom]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\ttestb $5, %%ah\n\t"
        "jp 2f\n\tfstp %%st\n\tflds %[zoom]\n2:\tfstps %[x]\n\t"
        "flds %[y]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\ttestb $0x41, %%ah\n\t"
        "jne 3f\n\tfstp %%st\n\tflds %[y]\n3:\t"
        "flds %[zoom]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\ttestb $5, %%ah\n\t"
        "jp 4f\n\tfstp %%st\n\tflds %[zoom]\n4:\tfstps %[y]"
        : [x] "+m"(frame.centre[0]), [y] "+m"(frame.centre[1]),
          [spanY] "+m"(frame.span[1]), [zoom] "+m"(frame.zoom)
        : [spanX] "m"(frame.span[0]), [width] "m"(View(screen)->width),
          [height] "m"(View(screen)->height), [half] "m"(Half())
        : "eax", "cc", "st", "st(1)", "st(2)", "st(3)", "memory");
}

UITrackMapStreamer* MixRecentreTarget(WorldMapScreen* screen, RecentreFrame& frame) {
    UITrackMapStreamer* streamer;
    // The first midpoint is stored before adding half; the second stays wide.
    asm volatile(
        "flds %[currentX]\n\tfsubs %[half]\n\tmovl %[streamerCell], %[streamer]\n\t"
        "fstps %[currentX]\n\t"
        "flds %[currentY]\n\tfsubs %[half]\n\tfstps %[currentY]\n\t"
        "flds %[currentX]\n\tfadds %[x]\n\tflds %[currentY]\n\tfadds %[y]\n\t"
        "fxch %%st(1)\n\tfmuls %[half]\n\tfstps %[x]\n\tfmuls %[half]\n\t"
        "flds %[x]\n\tfadds %[half]\n\tfstps %[x]\n\tfadds %[half]\n\tfstps %[y]"
        : [x] "+m"(frame.centre[0]), [y] "+m"(frame.centre[1]),
          [currentX] "+m"(frame.pair[0]), [currentY] "+m"(frame.pair[1]),
          [streamer] "=&r"(streamer)
        : [half] "m"(Half()), [streamerCell] "m"(View(screen)->streamer)
        : "st", "st(1)", "memory");
    return streamer;
}
} // namespace

void WorldMapScreen::PanToPlayer() {
    void* const players = *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
    void* const car = Slot<PlayerCar>(players, 4)(players);
    PlayerTarget target;
    ::nfs::frontend::Minimap::ProjectVehicleVectors(target.position, target.heading, car);
    const int level = ProjectPlayerTarget(this, target.position);
    const float* zoom = &One();
    switch (level) {
    case 1: zoom = &NFS_OBJ(earlySharedFloatTwo); break;
    case 2: zoom = &NFS_OBJ(rdata_0089B1F0, .field_00); break;
    case 3: zoom = &NFS_OBJ(earlySharedFloatFive); break;
    default: break;
    }
    unsigned char* const cubic = ClampPlayerTarget(this, target.position, zoom) + 0x74;
    PublishAndSnapPan(cubic, target.position);
}

void WorldMapScreen::PublishAndSnapPan(unsigned char* cubic, const float* desired) {
    math::PublishPairFrom<0x8u, 0x0u, 0x34u, 0x2cu>(cubic, desired);
    const unsigned x = At<unsigned>(cubic, 8);
    const unsigned y = At<unsigned>(cubic, 12);
    At<unsigned>(cubic, 0) = x;
    At<unsigned>(cubic, 4) = y;
    At<unsigned short>(cubic, 0x28) = 0;
    const unsigned velocityX = At<unsigned>(cubic, 0x34);
    const unsigned velocityY = At<unsigned>(cubic, 0x38);
    At<unsigned>(cubic, 0x2c) = velocityX;
    At<unsigned>(cubic, 0x30) = velocityY;
    At<unsigned short>(cubic, 0x54) = 0;
}

void WorldMapScreen::RecentreTrackMap() {
    if (View(this)->unk_173 == 0) return;
    RecentreFrame frame;
    ReadRecentreSpan(frame);
    math::PairOut_6515d0(View(this)->streamer + 0x1c, frame.pair);
    const int heldZoomLevel = ScaleRecentreSpan(this, frame);
    if (heldZoomLevel == 0 || !HasRecentreSpan(frame)) return;
    math::PairOut_6515d0(View(this)->streamer + 0x74, frame.centre);
    ShiftAndClampRecentre(this, frame);
    math::PairOut_6515d0(View(this)->streamer + 0x74, frame.pair);
    auto* const streamer = MixRecentreTarget(this, frame);
    UITrackMapStreamer::CommitPan(streamer, frame.centre);
}
} // namespace nfs::frontend

namespace nfs::frontend::world_map_centering_entries {
void NFS_THISCALL PanToPlayer(WorldMapScreen* self) { self->PanToPlayer(); }
void NFS_THISCALL RecentreTrackMap(WorldMapScreen* self) { self->RecentreTrackMap(); }
}
NFS_BIND_CODE(0x0051FB60, nfs::frontend::world_map_centering_entries::PanToPlayer);
NFS_DIAGNOSTIC_CODE(0x0051FB60, nfs::frontend::world_map_centering_entries::PanToPlayer);
NFS_BIND_CODE(0x00511B80, nfs::frontend::world_map_centering_entries::RecentreTrackMap);
NFS_DIAGNOSTIC_CODE(0x00511B80, nfs::frontend::world_map_centering_entries::RecentreTrackMap);
