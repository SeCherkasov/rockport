#include "game/car/suspension/chassis.h"
#include "game/car/suspension/suspensionracer.h"
#include "game/car/suspension/suspensiontraffic.h"
#include "game/car/suspension/suspensionsimple.h"
#include "game/car/suspension/suspensiontrailer.h"
#include "game/car/suspension/suspensionspline.h"
#include "core/hook.h"
#include "game/stl/algorithms/sortedmap.h"
#include "core/original_data/shared/objects.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
unsigned MessageIdentifier(const void* message) {
    return *static_cast<const volatile Word*>(message);
}
unsigned EventIdentifier(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
}  // namespace

// Each lookup observes the current owner and its current registry. A reply
// is published by the caller before another lookup can replace that owner.
void* Chassis::ResolveBehaviorInterface(unsigned selector) {
    void* currentOwner = behaviorOwner;
    void* registry = *reinterpret_cast<Pointer volatile*>(
        static_cast<unsigned char*>(currentOwner) + 4);
    return stl::SortedFindValue8(registry, selector);
}

void Chassis::RefreshBehaviorBindings(const void* message) {
    const unsigned id = MessageIdentifier(message);
    if (id == EventIdentifier(NFS_AT_INT(bss_0092C5A0))) {
        boundInterface60 = ResolveBehaviorInterface(CodeAddress(0x404010));
        boundInterface5C = ResolveBehaviorInterface(CodeAddress(0x404020));
        boundInterface64 = ResolveBehaviorInterface(CodeAddress(0x68a830));
        boundInterface68 = ResolveBehaviorInterface(CodeAddress(0x604250));
    } else if (id == EventIdentifier(NFS_AT_INT(bss_009261B8))) {
        boundInterface58 = ResolveBehaviorInterface(CodeAddress(0x403f90));
    } else if (id == EventIdentifier(NFS_AT_INT(bss_0092C5E0))) {
        boundInterface54 = ResolveBehaviorInterface(CodeAddress(0x4039c0));
    } else if (id == EventIdentifier(NFS_AT_INT(bss_0092C618))) {
        boundInterface6C = ResolveBehaviorInterface(CodeAddress(0x68cc70));
    }
}

void NFS_THISCALL Chassis::RefreshBehaviorBindingsEntry(void* self, const void* message) {
    static_cast<Chassis*>(self)->RefreshBehaviorBindings(message);
}

void SuspensionRacer::RefreshBehaviorBindings(const void* message) {
    auto& chassis = *reinterpret_cast<Chassis*>(this);
    chassis.RefreshBehaviorBindings(message);
    const unsigned id = MessageIdentifier(message);
    if (id == EventIdentifier(NFS_AT_INT(bss_0092C5E0))) {
        boundInterfaceEC = chassis.ResolveBehaviorInterface(CodeAddress(0x4039c0));
        boundInterfaceE8 = chassis.ResolveBehaviorInterface(CodeAddress(0x4039f0));
    } else if (id == EventIdentifier(NFS_AT_INT(bss_0092C5A0))) {
        boundInterfaceF0 = chassis.ResolveBehaviorInterface(CodeAddress(0x404010));
    } else if (id == EventIdentifier(NFS_AT_INT(bss_0092C5F0))) {
        boundInterfaceF4 = chassis.ResolveBehaviorInterface(CodeAddress(0x403770));
    }
}

void NFS_THISCALL SuspensionRacer::RefreshBehaviorBindingsEntry(void* self, const void* message) {
    static_cast<SuspensionRacer*>(self)->RefreshBehaviorBindings(message);
}

void SuspensionTraffic::RefreshBehaviorBindings(const void* message) {
    auto& chassis = *reinterpret_cast<Chassis*>(this);
    chassis.RefreshBehaviorBindings(message);
    const unsigned id = MessageIdentifier(message);
    if (id == EventIdentifier(NFS_AT_INT(bss_009261B8))) {
        boundInterfaceE8 = chassis.ResolveBehaviorInterface(CodeAddress(0x403f90));
    } else if (id == EventIdentifier(NFS_AT_INT(bss_0092C5E0))) {
        boundInterfaceE4 = chassis.ResolveBehaviorInterface(CodeAddress(0x4039c0));
        boundInterfaceE0 = chassis.ResolveBehaviorInterface(CodeAddress(0x4039f0));
    } else if (id == EventIdentifier(NFS_AT_INT(bss_0092C5A0))) {
        boundInterfaceEC = chassis.ResolveBehaviorInterface(CodeAddress(0x404010));
    }
}

void NFS_THISCALL SuspensionTraffic::RefreshBehaviorBindingsEntry(void* self, const void* message) {
    static_cast<SuspensionTraffic*>(self)->RefreshBehaviorBindings(message);
}

void SuspensionSimple::RefreshBehaviorBindings(const void* message) {
    auto& chassis = *reinterpret_cast<Chassis*>(this);
    chassis.RefreshBehaviorBindings(message);
    const unsigned id = MessageIdentifier(message);
    if (id == EventIdentifier(NFS_AT_INT(bss_009261B8))) {
        boundInterfaceF0 = chassis.ResolveBehaviorInterface(CodeAddress(0x403f90));
    } else if (id == EventIdentifier(NFS_AT_INT(bss_0092C5E0))) {
        boundInterfaceEC = chassis.ResolveBehaviorInterface(CodeAddress(0x4039c0));
        boundInterfaceE8 = chassis.ResolveBehaviorInterface(CodeAddress(0x4039f0));
    } else if (id == EventIdentifier(NFS_AT_INT(bss_0092C5A0))) {
        boundInterfaceF4 = chassis.ResolveBehaviorInterface(CodeAddress(0x404010));
    } else if (id == EventIdentifier(NFS_AT_INT(bss_0092C5F0))) {
        boundInterfaceF8 = chassis.ResolveBehaviorInterface(CodeAddress(0x405240));
    }
}

void NFS_THISCALL SuspensionSimple::RefreshBehaviorBindingsEntry(void* self, const void* message) {
    static_cast<SuspensionSimple*>(self)->RefreshBehaviorBindings(message);
}

void SuspensionTrailer::RefreshBehaviorBindings(const void* message) {
    auto& chassis = *reinterpret_cast<Chassis*>(this);
    chassis.RefreshBehaviorBindings(message);
    const unsigned id = MessageIdentifier(message);
    if (id == EventIdentifier(NFS_AT_INT(bss_0092C5E0))) {
        boundInterfaceD0 = chassis.ResolveBehaviorInterface(CodeAddress(0x622540));
        boundInterfaceD4 = chassis.ResolveBehaviorInterface(CodeAddress(0x4039c0));
        boundInterfaceCC = chassis.ResolveBehaviorInterface(CodeAddress(0x4039f0));
    } else if (id == EventIdentifier(NFS_AT_INT(bss_0092C618))) {
        boundInterfaceD8 = chassis.ResolveBehaviorInterface(CodeAddress(0x405000));
    }
}

void NFS_THISCALL SuspensionTrailer::RefreshBehaviorBindingsEntry(void* self, const void* message) {
    static_cast<SuspensionTrailer*>(self)->RefreshBehaviorBindings(message);
}

void SuspensionSpline::RefreshBehaviorBindings(const void* message) {
    auto& chassis = *reinterpret_cast<Chassis*>(this);
    chassis.RefreshBehaviorBindings(message);
    const unsigned id = MessageIdentifier(message);
    if (id == EventIdentifier(NFS_AT_INT(bss_009261B8))) {
        boundInterfaceDC = chassis.ResolveBehaviorInterface(CodeAddress(0x403f90));
    } else if (id == EventIdentifier(NFS_AT_INT(bss_0092C5E0))) {
        boundInterfaceD8 = chassis.ResolveBehaviorInterface(CodeAddress(0x4039c0));
        boundInterfaceD4 = chassis.ResolveBehaviorInterface(CodeAddress(0x4039f0));
    } else if (id == EventIdentifier(NFS_AT_INT(bss_0092C5A0))) {
        boundInterfaceE0 = chassis.ResolveBehaviorInterface(CodeAddress(0x404020));
    }
}

void NFS_THISCALL SuspensionSpline::RefreshBehaviorBindingsEntry(void* self, const void* message) {
    static_cast<SuspensionSpline*>(self)->RefreshBehaviorBindings(message);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069d410, nfs::car::Chassis::RefreshBehaviorBindingsEntry);
NFS_DIAGNOSTIC_CODE(0x0069d410, nfs::car::Chassis::RefreshBehaviorBindingsEntry);
NFS_BIND_CODE(0x0069e4a0, nfs::car::SuspensionRacer::RefreshBehaviorBindingsEntry);
NFS_DIAGNOSTIC_CODE(0x0069e4a0, nfs::car::SuspensionRacer::RefreshBehaviorBindingsEntry);
NFS_BIND_CODE(0x0069ed90, nfs::car::SuspensionTraffic::RefreshBehaviorBindingsEntry);
NFS_DIAGNOSTIC_CODE(0x0069ed90, nfs::car::SuspensionTraffic::RefreshBehaviorBindingsEntry);
NFS_BIND_CODE(0x0069f900, nfs::car::SuspensionSimple::RefreshBehaviorBindingsEntry);
NFS_DIAGNOSTIC_CODE(0x0069f900, nfs::car::SuspensionSimple::RefreshBehaviorBindingsEntry);
NFS_BIND_CODE(0x0069fe50, nfs::car::SuspensionTrailer::RefreshBehaviorBindingsEntry);
NFS_DIAGNOSTIC_CODE(0x0069fe50, nfs::car::SuspensionTrailer::RefreshBehaviorBindingsEntry);
NFS_BIND_CODE(0x006a0070, nfs::car::SuspensionSpline::RefreshBehaviorBindingsEntry);
NFS_DIAGNOSTIC_CODE(0x006a0070, nfs::car::SuspensionSpline::RefreshBehaviorBindingsEntry);
