#include "game/sim/interface_index_storage.h"
#include "game/ai/pursuit/aivehiclehelicopter.h"
#include "game/world/roads/wroadnav.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
using Word = unsigned __attribute__((may_alias));
using ObjectReply = void* NFS_THISCALL(void*);
using FillReference = void NFS_THISCALL(void*, unsigned*);
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
ObjectReply* ObjectSlot(void* object, unsigned offset) {
    return reinterpret_cast<ObjectReply*>((*static_cast<void***>(object))[offset / 4]);
}
void* CurrentRoadProjectionSession() {
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) == 0u)
        return Opaque(static_cast<void*>(nullptr));
    return *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
}
}

struct AIVehicleHelicopter::RoadProjection {
    world::WRoadNav* navigator;
    unsigned reference[3];
};

// This entry belongs to IPursuitAI at +758. Preserve its original S4 until
// all reference callbacks finish; only then is the destination pointer held.
void NFS_THISCALL AIVehicleHelicopter::RestrictPointToRoadNet(void*, void*) {
    asm volatile("leal 4(%%esp),%%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        :: [run] "i" (&ExecuteRoadProjection) : "eax", "ecx", "edx", "memory", "cc");
}

__attribute__((noipa, force_align_arg_pointer))
void AIVehicleHelicopter::ExecuteRoadProjection(void* pursuitPart,
                                               const volatile unsigned* destinationCell) {
    auto* owner = reinterpret_cast<AIVehicleHelicopter*>(
        static_cast<unsigned char*>(pursuitPart) - 0x758);
    RoadProjection projection;
    owner->PrepareRoadProjection(projection);
    owner->ReadRoadProjectionReference(projection);
    owner->ProjectRoadDestination(projection, destinationCell);
}

void AIVehicleHelicopter::PrepareRoadProjection(RoadProjection& projection) {
    projection.navigator = static_cast<world::WRoadNav*>(ObjectSlot(this, 0x48)(this));
    // Native42AEEB/42AEEE publish both words before touching the session.
    static_cast<volatile world::WRoadNav*>(projection.navigator)->navigationMode = 1;
    static_cast<volatile world::WRoadNav*>(projection.navigator)->laneType = 1;
}

void AIVehicleHelicopter::ReadRoadProjectionReference(RoadProjection& projection) {
    void* session = CurrentRoadProjectionSession();
    // The native zero-session branch still dereferences it here.
    void* const owner = ObjectSlot(session, 4)(session);
    void* const track = ObjectSlot(owner, 0x54)(owner);
    auto* const table = *static_cast<void***>(track);
    reinterpret_cast<FillReference*>(table[0x34 / 4])(track, projection.reference);
}

void AIVehicleHelicopter::ProjectRoadDestination(RoadProjection& projection,
                                                const volatile unsigned* destinationCell) {
    // Original42AF21 reads S4 after the fill callback. The selected pointer,
    // rather than its physical incoming cell, survives InitializeAt's callbacks.
    void* destination = reinterpret_cast<void*>(*destinationCell);
    asm volatile("" : "+r"(destination) : : "memory");
    auto* const navigator = projection.navigator;
    world::WRoadNav::InitializeAtPoint(navigator,
        reinterpret_cast<unsigned>(destination),
        reinterpret_cast<unsigned>(projection.reference), 0, 0);
    if (static_cast<const volatile world::WRoadNav*>(navigator)->field_50 == 0) return;
    const auto* const position = reinterpret_cast<const volatile Word*>(&navigator->position[0]);
    StoreWord(destination, 0, position[0]);
    // The X store can alias the navigator. Native42AF45 reloads Z afterwards.
    asm volatile("" : : : "memory");
    StoreWord(destination, 8, position[2]);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x0042aed0, nfs::ai::AIVehicleHelicopter::RestrictPointToRoadNet);
NFS_DIAGNOSTIC_CODE(0x0042aed0, nfs::ai::AIVehicleHelicopter::RestrictPointToRoadNet);
