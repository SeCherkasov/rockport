#include "core/original_data/shared/camera_support_tables.h"
#include "game/sim/interface_list_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/map/world_map_detail.h"
#include "game/frontend/packages/package_manager.h"

namespace nfs::math { int TableAngle(float, float); }
namespace nfs::frontend {
void* NFS_THISCALL Construct_52f500(void*, unsigned, void*, const unsigned*,
                                   const unsigned*, unsigned, unsigned);
void* NFS_THISCALL FindByName_5b5b70(void*, const char*);
void* NFS_THISCALL FindByName_5b7580(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
namespace {
using VectorMethod = const unsigned* NFS_THISCALL(void*);
typedef unsigned Word __attribute__((may_alias));

// The loop holds its cursor while the source vector's base/count are fresh.
unsigned RoadBlockEnd() {
    const unsigned base = *reinterpret_cast<volatile unsigned*>(
        NFS_AT(roadBlockRegistry, 4));
    const unsigned count = *reinterpret_cast<volatile unsigned*>(
        NFS_AT(roadBlockRegistry, 12));
    return base + count * 4u;
}

// TableAngle takes two physical F32 words. Push the published bits directly;
// a C++ float reload/spill would introduce an extra x87 exception boundary.
unsigned __attribute__((noipa, force_align_arg_pointer,
                         optimize("no-omit-frame-pointer")))
RoadBlockAngle(const unsigned* words) {
    volatile unsigned frameAnchor = 0;
    asm volatile("" : : "m"(frameAnchor) : "memory");
    unsigned reply;
    asm volatile("pushl 4(%%esi)\n\tpushl (%%esi)\n\t"
                 "call %P[angle]\n\taddl $8, %%esp"
                 : "=a"(reply)
                 : "S"(words), [angle] "i"(&math::TableAngle)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply & 0xffffu;
}
} // namespace

struct WorldMapScreen::RoadBlockMarker {
    unsigned point[2];
    unsigned screen[2];
    unsigned angle[2];
    unsigned directionScratch[2];
    unsigned turn;
    void* object = nullptr;
    void* block = nullptr;
    void* item = nullptr;
    bool armed = false;
};

void WorldMapScreen::ProjectRoadBlock(
    WorldMapScreen* screen, const unsigned* position,
    const unsigned* direction, RoadBlockMarker& marker) {
    const float& one = NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    unsigned along;
    // Native5313BA..531442: retain -position.x wide while publishing its F32
    // point word; scale/across stay wide, along and both screen axes round F32.
    asm volatile(
        "flds %[x]\n\tfchs\n\t"
        "movl (%%esi), %%eax\n\tmovl %%eax, %[directionX]\n\t"
        "flds %[directionX]\n\tfchs\n\tfstps %[angleX]\n\t"
        "movl %[z], %%eax\n\tmovl %%eax, %[pointZ]\n\t"
        "movl 0x13c(%%ebx), %%edi\n\tfsts %[pointX]\n\t"
        "movl 4(%%esi), %%eax\n\tmovl %%eax, %[directionY]\n\t"
        "flds %[one]\n\tfdivs 0xb4(%%edi)\n\t"
        "movl 8(%%esi), %%eax\n\tmovl %%eax, %[angleZ]\n\t"
        "flds %[z]\n\tfsubs 0xac(%%edi)\n\tfmul %%st(1), %%st\n\t"
        "fstps %[along]\n\tflds 0xb0(%%edi)\n\t"
        ".byte 0xde, 0xe2\n\t" // FSUBRP ST(2),ST: map.b0 - wide(-x).
        "fxch %%st(1)\n\tfmul %%st(1), %%st\n\tfadds %[one]\n\t"
        "fstp %%st(1)\n\tflds %[along]\n\t"
        "fmuls 0x14c(%%ebx)\n\tfadds 0x144(%%ebx)\n\tfstps %[u]\n\t"
        "fmuls 0x150(%%ebx)\n\tfadds 0x148(%%ebx)\n\tfstps %[w]"
        : [pointZ] "=m"(marker.point[0]), [pointX] "=m"(marker.point[1]),
          [angleX] "=m"(marker.angle[0]), [angleZ] "=m"(marker.angle[1]),
          [directionX] "=m"(marker.directionScratch[0]),
          [directionY] "=m"(marker.directionScratch[1]),
          [along] "=m"(along), [u] "=m"(marker.screen[0]),
          [w] "=m"(marker.screen[1])
        : [x] "m"(position[0]), [z] "m"(position[2]), [one] "m"(one),
          "S"(direction), "b"(screen)
        : "eax", "edi", "memory", "st", "st(1)", "st(2)");
}

void* WorldMapScreen::FindRoadBlockObject(const char* name, unsigned hash) {
    if (name == nullptr) return nullptr;
    void* const engine = NFS_OBJ(publishedFrontendController);
    const char* end = name;
    while (*reinterpret_cast<const volatile unsigned char*>(end) != 0) ++end;
    if (end == name) return nullptr;
    void* package;
    if (*reinterpret_cast<volatile int*>(NFS_AT(bss_0091D218)) > 0) {
        package = FEPackageManager::Current()->FindPackage(name);
    } else {
        package = FindByName_5b5b70(*static_cast<unsigned char**>(engine) + 0xd8,
                                  name);
        if (package == nullptr)
            package = FindByName_5b7580(*static_cast<void**>(engine), name);
    }
    if (package == nullptr) return nullptr;
    void* const object = FindByMatcher(package, reinterpret_cast<const void*>(hash));
    if (object == nullptr || At<int>(object, 0x18) != 1) return nullptr;
    return object;
}

void WorldMapScreen::ConstructRoadBlock(void* payload) {
    auto& marker = *static_cast<RoadBlockMarker*>(payload);
    marker.block = memory::runtime::Allocate(0x38u);
    marker.armed = true; // Native state0 is published after allocation returns.
    if (marker.block != nullptr)
        marker.item = Construct_52f500(marker.block, 0x20u, marker.object,
                                      marker.screen, marker.point, marker.turn, 0u);
    marker.armed = false; // Before any of the four intrusive-list writes.
}

void WorldMapScreen::ReleaseRoadBlock(void* payload) {
    auto& marker = *static_cast<RoadBlockMarker*>(payload);
    if (!marker.armed) return;
    marker.armed = false;
    // The native action86F610 has three physical words, though the accepted
    // release seam consumes one semantic formal. Retain descriptor+zero too.
    const void* const descriptor = reinterpret_cast<const void*>(
        NFS_AT(rdata_0089D908));
    void* const block = marker.block;
    volatile unsigned frameAnchor = 0;
    asm volatile("" : : "m"(frameAnchor) : "memory");
    asm volatile("pushl $0\n\tpushl %%edi\n\tpushl %%esi\n\t"
                 "call %P[release]\n\taddl $12, %%esp"
                 : : "S"(block), "D"(descriptor),
                     [release] "i"(&::nfs::memory::runtime::Release)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void WorldMapScreen::LinkRoadBlock(void* item) {
    void* const node = item ? static_cast<unsigned char*>(item) + 4 : nullptr;
    void* const last = View(this)->iconTail;
    void* const head = &iconHead;
    *static_cast<void* volatile*>(last) = node;
    View(this)->iconTail = static_cast<unsigned char*>(node);
    // A null item deliberately retains the native unchecked stores/fault.
    *static_cast<void* volatile*>(node) = head;
    *reinterpret_cast<void* volatile*>(static_cast<unsigned char*>(node) + 4) = last;
}

void WorldMapScreen::AddRoadBlocks() {
    unsigned cursor = *reinterpret_cast<volatile unsigned*>(
        NFS_AT(roadBlockRegistry, 4));
    const unsigned initialCount = *reinterpret_cast<volatile unsigned*>(
        NFS_AT(roadBlockRegistry, 12));
    if (cursor == cursor + initialCount * 4u) return;
    unsigned count = 0;
    do {
        void* const object = reinterpret_cast<void*>(
            *reinterpret_cast<volatile Word*>(cursor));
        const unsigned* const position = Slot<VectorMethod>(object, 0x38)(object);
        // All three words are held before the second virtual call.
        const unsigned heldPosition[3] = {
            *reinterpret_cast<const volatile Word*>(position),
            *reinterpret_cast<const volatile Word*>(position + 1),
            *reinterpret_cast<const volatile Word*>(position + 2)};
        const unsigned* const direction = Slot<VectorMethod>(object, 0x3c)(object);
        RoadBlockMarker marker;
        ProjectRoadBlock(this, heldPosition, direction, marker);
        const int angle = static_cast<int>(RoadBlockAngle(marker.angle));
        const char* const name = Package(this); // Held before formatted-hash callback.
        const float& factor = NFS_OBJ(packedAngleDegreesPerUnit);
        asm volatile("fildl %[angle]\n\tfmuls %[factor]\n\tfstps %[turn]"
                     : [turn] "=m"(marker.turn)
                     : [angle] "m"(angle), [factor] "m"(factor) : "st");
        const unsigned hash = str::HashFormatted(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089D938)), count);
        marker.object = FindRoadBlockObject(name, hash);
        ++count;
        platform::RunWithRuntimeCleanup(ConstructRoadBlock, ReleaseRoadBlock, &marker);
        LinkRoadBlock(marker.item);
        cursor += 4u;
    } while (cursor != RoadBlockEnd());
    if (static_cast<int>(count) > 0)
        WorldMap_AddMapItemOption(this, 0x411f1f86u, 0x20u);
}
} // namespace nfs::frontend

namespace nfs::frontend::world_map_roadblock_entries {
void NFS_THISCALL AddRoadBlocks(WorldMapScreen* screen) { screen->AddRoadBlocks(); }
}
NFS_BIND_CODE(0x00531350, nfs::frontend::world_map_roadblock_entries::AddRoadBlocks);
NFS_DIAGNOSTIC_CODE(0x00531350, nfs::frontend::world_map_roadblock_entries::AddRoadBlocks);
