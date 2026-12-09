#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/car/render/draw_vehicle_model_interface.h"

#include "core/hook.h"
#include "game/car/render/draw_vehicle_resources.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>
#include <cstdint>

namespace nfs::car {
namespace {

using OwnerWord = unsigned NFS_THISCALL(void*);
using OwnerPointer = void* NFS_THISCALL(void*);
using OwnerFill = void NFS_THISCALL(void*, void*);

using VisibilityQuery = unsigned char NFS_THISCALL(void*);
using ModelAction = void NFS_THISCALL(void*);

struct __attribute__((may_alias)) ModelVisibilityTable {
    void* unk_00[0x84 / sizeof(void*)];
    ModelAction* hide;
    VisibilityQuery* isVisible;
};
static_assert(offsetof(ModelVisibilityTable, hide) == 0x84);
static_assert(offsetof(ModelVisibilityTable, isVisible) == 0x88);

constexpr int kModelToVisibility = static_cast<int>(offsetof(DrawVehicleResources, visibility))
                                  - static_cast<int>(offsetof(DrawVehicleResources, model));
static_assert(kModelToVisibility == -0xc);

// Only the owner slots selected by this interface are described here.
struct __attribute__((may_alias)) ModelOwnerTable {
    void* unk_00[17];
    OwnerPointer* attributes;
    void* unk_48[7];
    OwnerFill* transform;
    OwnerFill* linearVelocity;
    OwnerFill* angularVelocity;
    OwnerWord* worldId;
    OwnerPointer* eventSequencer;
};
static_assert(offsetof(ModelOwnerTable, attributes) == 0x44);
static_assert(offsetof(ModelOwnerTable, transform) == 0x64);
static_assert(offsetof(ModelOwnerTable, linearVelocity) == 0x68);
static_assert(offsetof(ModelOwnerTable, angularVelocity) == 0x6c);
static_assert(offsetof(ModelOwnerTable, worldId) == 0x70);
static_assert(offsetof(ModelOwnerTable, eventSequencer) == 0x74);

typedef unsigned Word __attribute__((may_alias));

}  // namespace

DrawVehicle::ModelInterface* NFS_THISCALL
DrawVehicle::ModelInterface::FromNode(void* node) {
    const unsigned address = reinterpret_cast<unsigned>(node);
    return address == 0x4cu ? nullptr :
        reinterpret_cast<ModelInterface*>(address + 8u);
}

DrawVehicle::ModelInterface* NFS_THISCALL
DrawVehicle::ModelInterface::FromAlternateNode(void* node) {
    return FromNode(node);
}

// Preserve the original return address, incoming output cell, and raw
// provider result: this interface delegates by a physical tail jump.
__attribute__((naked)) void NFS_THISCALL
DrawVehicle::ModelInterface::ReadLinearVelocity(ModelInterface*, void*) {
    asm volatile(
        "mov %c[owner](%%ecx),%%ecx\n\t"
        "mov (%%ecx),%%eax\n\t"
        "jmp *%c[slot](%%eax)"
        :: [owner] "i"(static_cast<int>(offsetof(DrawVehicle, modelOwner)) - 0x54),
           [slot] "i"(offsetof(ModelOwnerTable, linearVelocity)));
}

// Preserve the original return address, incoming output cell, and raw
// provider result: this interface delegates by a physical tail jump.
__attribute__((naked)) void NFS_THISCALL
DrawVehicle::ModelInterface::ReadAngularVelocity(ModelInterface*, void*) {
    asm volatile(
        "mov %c[owner](%%ecx),%%ecx\n\t"
        "mov (%%ecx),%%eax\n\t"
        "jmp *%c[slot](%%eax)"
        :: [owner] "i"(static_cast<int>(offsetof(DrawVehicle, modelOwner)) - 0x54),
           [slot] "i"(offsetof(ModelOwnerTable, angularVelocity)));
}

// Preserve the original return address, incoming output cell, and raw
// provider result: this interface delegates by a physical tail jump.
__attribute__((naked)) void NFS_THISCALL
DrawVehicle::ModelInterface::ReadTransform(ModelInterface*, void*) {
    asm volatile(
        "mov %c[owner](%%ecx),%%ecx\n\t"
        "mov (%%ecx),%%eax\n\t"
        "jmp *%c[slot](%%eax)"
        :: [owner] "i"(static_cast<int>(offsetof(DrawVehicle, modelOwner)) - 0x54),
           [slot] "i"(offsetof(ModelOwnerTable, transform)));
}

void* NFS_THISCALL DrawVehicle::ModelInterface::WritePartName(
    ModelInterface*, void* output) {
    // Native loads the incoming output word before the live name word.
    asm volatile("" : "+r"(output) :: "memory");
    const unsigned name = *reinterpret_cast<volatile Word*>(NFS_AT(sharedNullGameKey));
    *static_cast<volatile Word*>(output) = name;
    return output;
}

// Preserve the original return address, incoming output cell, and raw
// provider result: this interface delegates by a physical tail jump.
__attribute__((naked)) unsigned NFS_THISCALL
DrawVehicle::ModelInterface::WorldId(ModelInterface*) {
    asm volatile(
        "mov %c[owner](%%ecx),%%ecx\n\t"
        "mov (%%ecx),%%eax\n\t"
        "jmp *%c[slot](%%eax)"
        :: [owner] "i"(static_cast<int>(offsetof(DrawVehicle, modelOwner)) - 0x54),
           [slot] "i"(offsetof(ModelOwnerTable, worldId)));
}

// Preserve the original return address, incoming output cell, and raw
// provider result: this interface delegates by a physical tail jump.
__attribute__((naked)) void* NFS_THISCALL
DrawVehicle::ModelInterface::Attributes(ModelInterface*) {
    asm volatile(
        "mov %c[owner](%%ecx),%%ecx\n\t"
        "mov (%%ecx),%%eax\n\t"
        "jmp *%c[slot](%%eax)"
        :: [owner] "i"(static_cast<int>(offsetof(DrawVehicle, modelOwner)) - 0x54),
           [slot] "i"(offsetof(ModelOwnerTable, attributes)));
}

unsigned NFS_THISCALL DrawVehicle::ModelInterface::SetCausality(
    ModelInterface* model, unsigned source, unsigned timeBits) {
    constexpr auto faceOffset = offsetof(DrawVehicleResources, model);
    static_assert(offsetof(DrawVehicleResources, causality) - faceOffset == 0x28);
    static_assert(offsetof(DrawVehicleResources, causalityTimeBits) - faceOffset == 0x2c);
    auto& resources = *reinterpret_cast<DrawVehicleResources*>(
        reinterpret_cast<unsigned char*>(model) - faceOffset);
    asm volatile("" : "+r"(source), "+r"(timeBits) : : "memory");
    resources.causality = source;
    resources.causalityTimeBits = timeBits;
    return source;
}

void* NFS_THISCALL DrawVehicle::ModelInterface::GetSimable(const ModelInterface* model) {
    static_assert(offsetof(DrawVehicle, field_54) ==
                  offsetof(DrawVehicle, modelOwner) + 0x20);
    const auto address = reinterpret_cast<std::uintptr_t>(model) -
                         offsetof(DrawVehicle, field_54);
    return reinterpret_cast<const DrawVehicle*>(address)->modelOwner;
}

DrawVehicle::ModelInterface* NFS_THISCALL
DrawVehicle::ModelInterface::RootModel(ModelInterface* model) {
    return reinterpret_cast<unsigned>(model) == 0x54u ? nullptr : model;
}

// Preserve the original return address, incoming output cell, and raw
// provider result: this interface delegates by a physical tail jump.
__attribute__((naked)) void* NFS_THISCALL
DrawVehicle::ModelInterface::EventSequencer(ModelInterface*) {
    asm volatile(
        "mov %c[owner](%%ecx),%%ecx\n\t"
        "mov (%%ecx),%%eax\n\t"
        "jmp *%c[slot](%%eax)"
        :: [owner] "i"(static_cast<int>(offsetof(DrawVehicle, modelOwner)) - 0x54),
           [slot] "i"(offsetof(ModelOwnerTable, eventSequencer)));
}

void NFS_THISCALL DrawVehicle::ModelInterface::ResetRelatedModels(ModelInterface*) {
    // Keep the caller's return address and the selected model's raw result.
    asm volatile("movl (%%ecx),%%eax\n\tjmp *0x64(%%eax)" ::: "memory");
}

int NFS_THISCALL DrawVehicle::ModelInterface::IsLinkedModelHidden(ModelInterface* model) {
    auto* const owner = reinterpret_cast<DrawVehicleResources*>(
        reinterpret_cast<unsigned char*>(model) - offsetof(DrawVehicleResources, model));
    void* const linked = owner->visibility;
    auto* const table = *static_cast<ModelVisibilityTable**>(linked);
    return table->isVisible(linked) == 0 ? 1 : 0;
}

void NFS_THISCALL DrawVehicle::ModelInterface::HideLinkedModel(ModelInterface*) {
    // The visibility provider returns directly to the original caller.
    asm volatile("movl %c[linked](%%ecx),%%ecx\n\tmovl (%%ecx),%%eax\n\tjmp *%c[hide](%%eax)"
        :: [linked] "i"(kModelToVisibility), [hide] "i"(offsetof(ModelVisibilityTable, hide))
        : "memory");
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00693900, nfs::car::DrawVehicle::ModelInterface::SetCausality);
NFS_DIAGNOSTIC_CODE(0x00693900, nfs::car::DrawVehicle::ModelInterface::SetCausality);
NFS_BIND_CODE(0x00693930, nfs::car::DrawVehicle::ModelInterface::ResetRelatedModels);
NFS_DIAGNOSTIC_CODE(0x00693930, nfs::car::DrawVehicle::ModelInterface::ResetRelatedModels);
NFS_BIND_CODE(0x00693960, nfs::car::DrawVehicle::ModelInterface::IsLinkedModelHidden);
NFS_DIAGNOSTIC_CODE(0x00693960, nfs::car::DrawVehicle::ModelInterface::IsLinkedModelHidden);
NFS_BIND_CODE(0x00693980, nfs::car::DrawVehicle::ModelInterface::HideLinkedModel);
NFS_DIAGNOSTIC_CODE(0x00693980, nfs::car::DrawVehicle::ModelInterface::HideLinkedModel);
NFS_BIND_CODE(0x006b8f20, nfs::car::DrawVehicle::ModelInterface::FromNode);
NFS_DIAGNOSTIC_CODE(0x006b8f20, nfs::car::DrawVehicle::ModelInterface::FromNode);
NFS_BIND_CODE(0x006b8f30, nfs::car::DrawVehicle::ModelInterface::FromAlternateNode);
NFS_DIAGNOSTIC_CODE(0x006b8f30, nfs::car::DrawVehicle::ModelInterface::FromAlternateNode);
NFS_BIND_CODE(0x006b8f50, nfs::car::DrawVehicle::ModelInterface::ReadLinearVelocity);
NFS_DIAGNOSTIC_CODE(0x006b8f50, nfs::car::DrawVehicle::ModelInterface::ReadLinearVelocity);
NFS_BIND_CODE(0x006b8f60, nfs::car::DrawVehicle::ModelInterface::ReadAngularVelocity);
NFS_DIAGNOSTIC_CODE(0x006b8f60, nfs::car::DrawVehicle::ModelInterface::ReadAngularVelocity);
NFS_BIND_CODE(0x006b8f70, nfs::car::DrawVehicle::ModelInterface::ReadTransform);
NFS_DIAGNOSTIC_CODE(0x006b8f70, nfs::car::DrawVehicle::ModelInterface::ReadTransform);
NFS_BIND_CODE(0x006b8f80, nfs::car::DrawVehicle::ModelInterface::WritePartName);
NFS_DIAGNOSTIC_CODE(0x006b8f80, nfs::car::DrawVehicle::ModelInterface::WritePartName);
NFS_BIND_CODE(0x006b8f90, nfs::car::DrawVehicle::ModelInterface::WorldId);
NFS_DIAGNOSTIC_CODE(0x006b8f90, nfs::car::DrawVehicle::ModelInterface::WorldId);
NFS_BIND_CODE(0x006b8fb0, nfs::car::DrawVehicle::ModelInterface::Attributes);
NFS_DIAGNOSTIC_CODE(0x006b8fb0, nfs::car::DrawVehicle::ModelInterface::Attributes);
NFS_BIND_CODE(0x006b8fc0, nfs::car::DrawVehicle::ModelInterface::GetSimable);
NFS_DIAGNOSTIC_CODE(0x006b8fc0, nfs::car::DrawVehicle::ModelInterface::GetSimable);
NFS_BIND_CODE(0x006b8fd0, nfs::car::DrawVehicle::ModelInterface::RootModel);
NFS_DIAGNOSTIC_CODE(0x006b8fd0, nfs::car::DrawVehicle::ModelInterface::RootModel);
NFS_BIND_CODE(0x006b9000, nfs::car::DrawVehicle::ModelInterface::EventSequencer);
NFS_DIAGNOSTIC_CODE(0x006b9000, nfs::car::DrawVehicle::ModelInterface::EventSequencer);
