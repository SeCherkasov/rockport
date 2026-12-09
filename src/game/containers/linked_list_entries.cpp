#include "game/render/geometry/render_pools.h"
#include "game/file/archives/archive_resource_storage.h"
#include "game/world/vehicles/vehicle_emitter_effect.h"
#include "core/original_data/location.h"
#include "game/render/original_data/objects.h"
#include "game/containers/linked_list.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/streaming/carloader.h"
#include "game/world/streaming/car_loader_pools.h"
#include "game/file/original_data/objects.h"
#include "game/memory/pools/objpool.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include "game/world/roads/path_finder_publication.h"

namespace nfs::car { void NFS_THISCALL FreeVerts_696b10(void*); }
namespace nfs::render {
void NFS_THISCALL Destroy_507e90(void*);
void NFS_THISCALL Destroy_5094c0(void*);
}
namespace nfs::world {
}
namespace nfs::stl {
namespace {
using NodeDtorFn = containers::RingLinks::Destructor;
template <class T>
T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
void NFS_THISCALL ReleaseCarSolidPackName(void* node) {
    world::CarSolidPack::ReleaseName(static_cast<world::CarSolidPack*>(node));
}
void NFS_THISCALL ReleaseCarTexturePackName(void* node) {
    world::CarTexturePack::ReleaseName(static_cast<world::CarTexturePack*>(node));
}
}  // namespace

void* NFS_THISCALL ListLinkTail(void* self, unsigned value) {
    return static_cast<containers::RingLinks*>(self)->AppendValue(value);
}

template <auto Pool>
void NFS_THISCALL ClearPooledList(void* self) {
    static_cast<containers::RingLinks*>(self)->ClearPooled(
        reinterpret_cast<memory::ObjPool**>(Pool.Address()));
}

template <unsigned Back>
void NFS_THISCALL ClearList(void* self) {
    static_cast<containers::RingLinks*>(self)->ClearDeleting(Back);
}

template <unsigned Size>
void NFS_THISCALL ClearNodes(void* self) {
    static_cast<containers::NodeList*>(self)->ClearDetached(Size);
}

void NFS_THISCALL ClearDestroying_6b0b00(void* self) {
    static_cast<containers::RingLinks*>(self)->ClearDestroying(
        ::nfs::Named<NodeDtorFn>(&::nfs::car::FreeVerts_696b10), 0x18u);
}
void NFS_THISCALL ClearDestroying_754510(void* self) {
    static_cast<containers::RingLinks*>(self)->ClearDestroying(
        ::nfs::world::DropVehicleEmitter, 0x60u);
}

namespace {
void DrainPooled(void* self, NodeDtorFn* destroy, unsigned poolSlot) {
    // The ring owns detachment; each owner destroys its own node. The pool
    // slot is borrowed again only after that callback returns.
    static_cast<containers::RingLinks*>(self)->DrainPooled(
        destroy, reinterpret_cast<memory::ObjPool**>(poolSlot));
}
}  // namespace

// Keep the native thiscall entries used by cleanup records and callers.
void NFS_THISCALL Drain_5081b0(void* self) {
    DrainPooled(self, &render::Destroy_507e90, ::nfs::render::kEmitterPool.Address());
}
void NFS_THISCALL Drain_50a600(void* self) {
    DrainPooled(self, &render::Destroy_5094c0, ::nfs::render::kEmitterGroupPool.Address());
}
void NFS_THISCALL Drain_74c720(void* self) {
    DrainPooled(self, &ReleaseCarSolidPackName, world::kCarSolidPackPool.Address());
}
void NFS_THISCALL Drain_74c760(void* self) {
    DrainPooled(self, &ReleaseCarTexturePackName, world::kCarTexturePackPool.Address());
}

containers::RingLinks* NFS_THISCALL ClearPooledRingFromOwner(void* owner) {
    auto* const ring = reinterpret_cast<containers::RingLinks*>(static_cast<char*>(owner) + 0x18);
    ClearPooledList<::nfs::file::kStreamingPackPool>(ring);
    return ring;
}

void* NFS_THISCALL AppendToEmbeddedRing(void* owner, unsigned value) {
    return ListLinkTail(static_cast<char*>(owner) + 0x28, value);
}

containers::RingLinks* NFS_THISCALL ClearEmbeddedDeletingRing(void* owner) {
    auto* const ring = reinterpret_cast<containers::RingLinks*>(static_cast<char*>(owner) + 0x58);
    ClearList<0x18u>(ring);
    return ring;
}


}  // namespace nfs::stl

namespace nfs::sweep25 {
using CompareFn = containers::RingLinks::Compare;
void* NFS_THISCALL InsertSorted(void* self, CompareFn* compare, void* node) {
    return static_cast<containers::RingLinks*>(self)->InsertSorted(compare, node);
}
void NFS_STDCALL LinkAtTail(void* head, void* node) {
    static_cast<containers::RingLinks*>(head)->LinkAtTail(node);
}
void NFS_STDCALL LinkAtHead(void* head, void* node) {
    static_cast<containers::RingLinks*>(head)->LinkAtHead(node);
}
}  // namespace nfs::sweep25

namespace nfs::containers {
namespace {

// LobbyCore still passes this address to the array constructor.
// Keep the original ECX input, full EAX reply and native stack shape.
__attribute__((naked, noipa)) RingLinks* NFS_THISCALL InitializeSentinelElementEntry(RingLinks*) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl %%ecx,%%esi\n\tcall %P[reset]\n\t"
        "movl %%esi,%%eax\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        :
        : [reset] "i"(&RingLinks::InitializeSentinel)
        : "memory");
}

}  // namespace
}  // namespace nfs::containers

// Exact native aliases of the two ordered self-link stores.
NFS_BIND_CODE(0x004029a0, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x004029a0, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x0044dee0, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x0044dee0, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x0044e0e0, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x0044e0e0, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x0044e5b0, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x0044e5b0, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x0044eaa0, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x0044eaa0, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x0044eae0, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x0044eae0, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x004c78c0, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x004c78c0, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x00507f90, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x00507f90, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x00594a50, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x00594a50, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x00594c60, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x00594c60, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x005999b0, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x005999b0, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x005d8ee0, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x005d8ee0, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x0065e4d0, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x0065e4d0, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x00683550, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x00683550, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x0072d560, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x0072d560, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x0073eec0, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x0073eec0, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x0075a5a0, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x0075a5a0, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x0075c7e0, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x0075c7e0, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x007be910, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x007be910, nfs::containers::RingLinks::InitializeSentinel);

// Native array callback kept for the address-based lobby constructor.
NFS_BIND_CODE(0x0078b650, nfs::containers::InitializeSentinelElementEntry);
NFS_DIAGNOSTIC_CODE(0x0078b650, nfs::containers::InitializeSentinelElementEntry);

NFS_BIND_CODE(0x0044c090, nfs::stl::ListLinkTail);
NFS_DIAGNOSTIC_CODE(0x0044c090, nfs::stl::ListLinkTail);
NFS_BIND_CODE(0x0044c100, nfs::stl::ListLinkTail);
NFS_DIAGNOSTIC_CODE(0x0044c100, nfs::stl::ListLinkTail);
NFS_BIND_CODE(0x0044c140, nfs::stl::ListLinkTail);
NFS_DIAGNOSTIC_CODE(0x0044c140, nfs::stl::ListLinkTail);
NFS_BIND_CODE(0x0044c1b0, nfs::stl::ListLinkTail);
NFS_DIAGNOSTIC_CODE(0x0044c1b0, nfs::stl::ListLinkTail);
NFS_BIND_CODE(0x0044c1f0, nfs::stl::ListLinkTail);
NFS_DIAGNOSTIC_CODE(0x0044c1f0, nfs::stl::ListLinkTail);
NFS_BIND_CODE(0x004bfce0, nfs::stl::ListLinkTail);
NFS_DIAGNOSTIC_CODE(0x004bfce0, nfs::stl::ListLinkTail);
NFS_BIND_CODE(0x004ea670, nfs::stl::ListLinkTail);
NFS_DIAGNOSTIC_CODE(0x004ea670, nfs::stl::ListLinkTail);
NFS_BIND_CODE(0x004ea6b0, nfs::stl::ListLinkTail);
NFS_DIAGNOSTIC_CODE(0x004ea6b0, nfs::stl::ListLinkTail);
NFS_BIND_CODE(0x0058af10, nfs::stl::ListLinkTail);
NFS_DIAGNOSTIC_CODE(0x0058af10, nfs::stl::ListLinkTail);
NFS_BIND_CODE(0x0058afb0, nfs::stl::ListLinkTail);
NFS_DIAGNOSTIC_CODE(0x0058afb0, nfs::stl::ListLinkTail);
NFS_BIND_CODE(0x0058b0c0, nfs::stl::ListLinkTail);
NFS_DIAGNOSTIC_CODE(0x0058b0c0, nfs::stl::ListLinkTail);
NFS_BIND_CODE(0x005d8de0, nfs::stl::ListLinkTail);
NFS_DIAGNOSTIC_CODE(0x005d8de0, nfs::stl::ListLinkTail);
NFS_BIND_CODE(0x006d9980, nfs::stl::ListLinkTail);
NFS_DIAGNOSTIC_CODE(0x006d9980, nfs::stl::ListLinkTail);
NFS_BIND_CODE(0x006d99c0, nfs::stl::ListLinkTail);
NFS_DIAGNOSTIC_CODE(0x006d99c0, nfs::stl::ListLinkTail);
NFS_BIND_CODE(0x0072b2f0, nfs::stl::ListLinkTail);
NFS_DIAGNOSTIC_CODE(0x0072b2f0, nfs::stl::ListLinkTail);
NFS_BIND_CODE(0x007b4020, nfs::stl::ListLinkTail);
NFS_DIAGNOSTIC_CODE(0x007b4020, nfs::stl::ListLinkTail);

NFS_BIND_CODE(0x006a5040, nfs::stl::ClearList<0x70u>);
NFS_DIAGNOSTIC_CODE(0x006a5040, nfs::stl::ClearList<0x70u>);
NFS_BIND_CODE(0x006a5090, nfs::stl::ClearList<0x58u>);
NFS_DIAGNOSTIC_CODE(0x006a5090, nfs::stl::ClearList<0x58u>);
NFS_BIND_CODE(0x006ef710, nfs::stl::ClearList<0x18u>);
NFS_DIAGNOSTIC_CODE(0x006ef710, nfs::stl::ClearList<0x18u>);
NFS_BIND_CODE(0x0074c650, nfs::stl::ClearList<0x10u>);
NFS_DIAGNOSTIC_CODE(0x0074c650, nfs::stl::ClearList<0x10u>);
NFS_BIND_CODE(0x0074c680, nfs::stl::ClearList<0x10u>);
NFS_DIAGNOSTIC_CODE(0x0074c680, nfs::stl::ClearList<0x10u>);
NFS_BIND_CODE(0x0074c7e0, nfs::stl::ClearList<0x10u>);
NFS_DIAGNOSTIC_CODE(0x0074c7e0, nfs::stl::ClearList<0x10u>);
NFS_BIND_CODE(0x00771270, nfs::stl::ClearList<0x10u>);
NFS_DIAGNOSTIC_CODE(0x00771270, nfs::stl::ClearList<0x10u>);
NFS_BIND_CODE(0x007712a0, nfs::stl::ClearList<0x10u>);
NFS_DIAGNOSTIC_CODE(0x007712a0, nfs::stl::ClearList<0x10u>);
NFS_BIND_CODE(0x00674200, nfs::stl::ClearList<0xc8u>);
NFS_DIAGNOSTIC_CODE(0x00674200, nfs::stl::ClearList<0xc8u>);
NFS_BIND_CODE(0x00506340, nfs::stl::ClearPooledList<::nfs::file::kStreamingPackPool>);
NFS_DIAGNOSTIC_CODE(0x00506340, nfs::stl::ClearPooledList<::nfs::file::kStreamingPackPool>);
NFS_BIND_CODE(0x00506440, nfs::stl::ClearPooledList<NFS_COPY_LOCATION(bss_00916060)>);
NFS_DIAGNOSTIC_CODE(0x00506440, nfs::stl::ClearPooledList<NFS_COPY_LOCATION(bss_00916060)>);
NFS_BIND_CODE(0x00506480, nfs::stl::ClearPooledList<NFS_COPY_LOCATION(bss_00916060)>);
NFS_DIAGNOSTIC_CODE(0x00506480, nfs::stl::ClearPooledList<NFS_COPY_LOCATION(bss_00916060)>);
NFS_BIND_CODE(0x00754590, nfs::stl::ClearPooledList<nfs::world::kCarSkinLayerPool>);
NFS_DIAGNOSTIC_CODE(0x00754590, nfs::stl::ClearPooledList<nfs::world::kCarSkinLayerPool>);
NFS_BIND_CODE(0x00754660, nfs::stl::ClearPooledList<nfs::world::kCarRideInfoPool>);
NFS_DIAGNOSTIC_CODE(0x00754660, nfs::stl::ClearPooledList<nfs::world::kCarRideInfoPool>);
NFS_BIND_CODE(0x007711d0, nfs::stl::ClearPooledList<nfs::world::kPathFinderNodePool>);
NFS_DIAGNOSTIC_CODE(0x007711d0, nfs::stl::ClearPooledList<nfs::world::kPathFinderNodePool>);
NFS_BIND_CODE(0x0040d1e0, nfs::stl::ClearNodes<0x44u>);
NFS_DIAGNOSTIC_CODE(0x0040d1e0, nfs::stl::ClearNodes<0x44u>);
NFS_BIND_CODE(0x0040d2a0, nfs::stl::ClearNodes<0x1cu>);
NFS_DIAGNOSTIC_CODE(0x0040d2a0, nfs::stl::ClearNodes<0x1cu>);
NFS_BIND_CODE(0x0040d3c0, nfs::stl::ClearNodes<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0040d3c0, nfs::stl::ClearNodes<0xcu>);
NFS_BIND_CODE(0x0041b050, nfs::stl::ClearNodes<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0041b050, nfs::stl::ClearNodes<0xcu>);
NFS_BIND_CODE(0x0041b0d0, nfs::stl::ClearNodes<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0041b0d0, nfs::stl::ClearNodes<0xcu>);
NFS_BIND_CODE(0x0041c3f0, nfs::stl::ClearNodes<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0041c3f0, nfs::stl::ClearNodes<0xcu>);
NFS_BIND_CODE(0x006b0b00, nfs::stl::ClearDestroying_6b0b00);
NFS_DIAGNOSTIC_CODE(0x006b0b00, nfs::stl::ClearDestroying_6b0b00);
NFS_BIND_CODE(0x006b0b40, nfs::stl::ClearDestroying_6b0b00);
NFS_DIAGNOSTIC_CODE(0x006b0b40, nfs::stl::ClearDestroying_6b0b00);
NFS_BIND_CODE(0x00754510, nfs::stl::ClearDestroying_754510);
NFS_DIAGNOSTIC_CODE(0x00754510, nfs::stl::ClearDestroying_754510);
NFS_BIND_CODE(0x00754550, nfs::stl::ClearDestroying_754510);
NFS_DIAGNOSTIC_CODE(0x00754550, nfs::stl::ClearDestroying_754510);
NFS_BIND_CODE(0x005081b0, nfs::stl::Drain_5081b0);
NFS_DIAGNOSTIC_CODE(0x005081b0, nfs::stl::Drain_5081b0);
NFS_BIND_CODE(0x0050a600, nfs::stl::Drain_50a600);
NFS_DIAGNOSTIC_CODE(0x0050a600, nfs::stl::Drain_50a600);
NFS_BIND_CODE(0x0074c720, nfs::stl::Drain_74c720);
NFS_DIAGNOSTIC_CODE(0x0074c720, nfs::stl::Drain_74c720);
NFS_BIND_CODE(0x0074c760, nfs::stl::Drain_74c760);
NFS_DIAGNOSTIC_CODE(0x0074c760, nfs::stl::Drain_74c760);
NFS_BIND_CODE(0x0044c320, nfs::sweep25::InsertSorted);
NFS_DIAGNOSTIC_CODE(0x0044c320, nfs::sweep25::InsertSorted);
NFS_BIND_CODE(0x0045d430, nfs::sweep25::InsertSorted);
NFS_DIAGNOSTIC_CODE(0x0045d430, nfs::sweep25::InsertSorted);
NFS_BIND_CODE(0x00772350, nfs::sweep25::InsertSorted);
NFS_DIAGNOSTIC_CODE(0x00772350, nfs::sweep25::InsertSorted);
NFS_BIND_CODE(0x0045cb00, nfs::sweep25::LinkAtTail);
NFS_DIAGNOSTIC_CODE(0x0045cb00, nfs::sweep25::LinkAtTail);
NFS_BIND_CODE(0x00462270, nfs::sweep25::LinkAtTail);
NFS_DIAGNOSTIC_CODE(0x00462270, nfs::sweep25::LinkAtTail);
NFS_BIND_CODE(0x0045cb20, nfs::sweep25::LinkAtHead);
NFS_DIAGNOSTIC_CODE(0x0045cb20, nfs::sweep25::LinkAtHead);
NFS_BIND_CODE(0x00462290, nfs::sweep25::LinkAtHead);
NFS_DIAGNOSTIC_CODE(0x00462290, nfs::sweep25::LinkAtHead);

// Constructors for the empty intrusive rings used at startup.
NFS_BIND_CODE(0x00409e50, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x00409e50, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x00447220, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x00447220, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x00447740, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x00447740, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x00447c50, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x00447c50, nfs::containers::RingLinks::InitializeSentinel);
NFS_BIND_CODE(0x00448ea0, nfs::containers::RingLinks::InitializeSentinel);
NFS_DIAGNOSTIC_CODE(0x00448ea0, nfs::containers::RingLinks::InitializeSentinel);

NFS_BIND_CODE(0x00506920, nfs::stl::ClearPooledRingFromOwner);
NFS_DIAGNOSTIC_CODE(0x00506920, nfs::stl::ClearPooledRingFromOwner);
NFS_BIND_CODE(0x005d8e70, nfs::stl::AppendToEmbeddedRing);
NFS_DIAGNOSTIC_CODE(0x005d8e70, nfs::stl::AppendToEmbeddedRing);
NFS_BIND_CODE(0x006f26f0, nfs::stl::ClearEmbeddedDeletingRing);
NFS_DIAGNOSTIC_CODE(0x006f26f0, nfs::stl::ClearEmbeddedDeletingRing);

namespace nfs::containers {
namespace {

template <unsigned Identity>
__attribute__((noipa, no_icf, force_align_arg_pointer))
void NFS_THISCALL DestroyCapturedList(NodeList* list) {
    list->DestroyCapturedStorage();
}

template <unsigned Identity>
__attribute__((noipa, no_icf, force_align_arg_pointer))
void NFS_THISCALL DestroyDetachedList(NodeList* list) {
    list->DestroyDetachedStorage(sizeof(RingValueNode));
}

}  // namespace
}  // namespace nfs::containers

// These four sites remain reachable from native unwind funclets.
NFS_BIND_CODE(0x00430750, nfs::containers::DestroyCapturedList<0x00430750u>);
NFS_DIAGNOSTIC_CODE(0x00430750, nfs::containers::DestroyCapturedList<0x00430750u>);
NFS_BIND_CODE(0x00430960, nfs::containers::DestroyDetachedList<0x00430960u>);
NFS_DIAGNOSTIC_CODE(0x00430960, nfs::containers::DestroyDetachedList<0x00430960u>);
NFS_BIND_CODE(0x00431960, nfs::containers::DestroyCapturedList<0x00431960u>);
NFS_DIAGNOSTIC_CODE(0x00431960, nfs::containers::DestroyCapturedList<0x00431960u>);
NFS_BIND_CODE(0x00433710, nfs::containers::DestroyDetachedList<0x00433710u>);
NFS_DIAGNOSTIC_CODE(0x00433710, nfs::containers::DestroyDetachedList<0x00433710u>);
