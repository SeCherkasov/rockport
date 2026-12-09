#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/car/parts/car_part_texture_names.h"
#include "game/car/original_data/car_resource_slots.h"
#include "game/car/damage/vehiclepartdamagebehaviour.h"
#include "game/car/damage/damage_zone_catalog.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/car/damage/vehiclepartdamagezone.h"
#include "game/car/damage/vehicledamagepart.h"
#include "game/memory/pools/slotpool.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world { int NFS_THISCALL Rebuild_755800(void*); }

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
unsigned Address(const volatile void* pointer) { return reinterpret_cast<unsigned>(pointer); }
void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
unsigned Read(unsigned at) { return *reinterpret_cast<const volatile Word*>(at); }
void Write(unsigned at, unsigned word) { *reinterpret_cast<volatile Word*>(at) = word; }
void WriteHalf(unsigned at, unsigned short word) {
    *reinterpret_cast<volatile Half*>(at) = word;
}
unsigned char ReadByte(unsigned at) {
    return *reinterpret_cast<const volatile unsigned char*>(at);
}
void WriteByte(unsigned at, unsigned char byte) {
    *reinterpret_cast<volatile unsigned char*>(at) = byte;
}
memory::SlotPool* PartPool() {
    return reinterpret_cast<memory::SlotPool*>(Read(NFS_AT(vehicleDamagePartPool)));
}
memory::SlotPool* ZonePool() {
    return reinterpret_cast<memory::SlotPool*>(Read(NFS_AT(vehicleDamageZonePoolStorage)));
}
// The base table is also used by the derived damage owner's cleanup.
struct PartDamageBaseDispatch { unsigned table; };

__attribute__((naked, noipa))
void NFS_THISCALL RestorePartDamageBase(PartDamageBaseDispatch*) {
    asm volatile("movl $%c[table],(%%ecx)\n\tret"
                 : : [table] "i"(NFS_AT(rdata_008B483C)) : "memory");
}

__attribute__((naked, noipa))
PartDamageBaseDispatch* NFS_THISCALL DeletePartDamageBase(PartDamageBaseDispatch*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(rdata_008B483C), &memory::runtime::ReleaseUnspecified);
}

void RestoreBase(unsigned self) {
    Write(self, NFS_AT(rdata_008B483C));
}
using KeyOf = unsigned NFS_THISCALL(void*);
}  // namespace

struct VehiclePartDamageBehaviour::Construction {
    VehiclePartDamageBehaviour* self;
    volatile unsigned* source;
    volatile unsigned* partAllocation;
    volatile unsigned* cleanupSelf;
    volatile int credit;

    static void Build(void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        auto* const self = state.self;
        void* const initialOwner = Pointer(*state.source);
        state.credit = 0;
        self->primaryTable = NFS_AT(vehiclePartDamageDispatch);
        self->owner = initialOwner;
        self->zoneCount = 0;
        self->field_c0 = 0;
        self->field_c4 = 0;
        unsigned cell = Address(&self->firstPartRecord);
        for (unsigned index = 0; index != 23; ++index, cell += 4) {
            void* const block = PartPool()->Allocate();
            *state.partAllocation = Address(block);
            state.credit = 1;
            void* part = nullptr;
            if (block != nullptr) {
                // The initial owner member is held, but the original S4 is
                // read afresh after Allocate for every part construction.
                void* const owner = Pointer(*state.source);
                part = VehicleDamagePart::ConstructEntry(
                    static_cast<VehicleDamagePart*>(block), owner, index);
            }
            Write(cell, Address(part));
            state.credit = 0;
        }
        for (unsigned index = 0; index != 10; ++index) {
            void* const block = ZonePool()->Allocate();
            // Native S4 changes ownership here: it is also the zone unwind
            // action's allocation source, even for the null-allocation path.
            *state.source = Address(block);
            state.credit = 2;
            VehiclePartDamageZone* zone = nullptr;
            if (block != nullptr) {
                zone = VehiclePartDamageZone::ConstructEntry(
                    static_cast<VehiclePartDamageZone*>(block), index,
                    DamageZoneCatalog::PartMappings());
            }
            const unsigned slot = self->zoneCount;
            Write(Address(&self->firstZone) + slot * 4u, Address(zone));
            const unsigned count = self->zoneCount + 1u;
            state.credit = 0;
            self->zoneCount = count;
        }
        state.credit = -1;
    }
    static void Release(void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        const int credit = state.credit;
        if (credit == 1) {
            state.credit = 0;
            memory::ObjPool::ReleasePublishedStorage<0x00736bb0u>(
                Pointer(*state.partAllocation));
        } else if (credit == 2) {
            state.credit = 0;
            memory::ObjPool::ReleasePublishedStorage<0x00736c90u>(Pointer(*state.source));
        }
        if (credit >= 0) {
            state.credit = -1;
            RestoreBase(*state.cleanupSelf);
        }
    }
};

VehiclePartDamageBehaviour* VehiclePartDamageBehaviour::ConstructIncoming(
    VehiclePartDamageBehaviour* self, volatile unsigned& source,
    volatile unsigned& partAllocation, volatile unsigned& cleanupSelf) {
    Construction state{Opaque(self), &source, &partAllocation, &cleanupSelf, -1};
    platform::RunWithRuntimeCleanup(Construction::Build, Construction::Release, &state);
    return self;
}

VehiclePartDamageBehaviour* NFS_THISCALL VehiclePartDamageBehaviour::ConstructEntry(
    VehiclePartDamageBehaviour*, void*) {
    // Native cleanup homes are original ESP-20 (self), ESP-16 (part),
    // and ESP+4 (source, later zone allocation). Reserve them before calling C++.
    asm volatile("lea 4(%%esp),%%eax\n\tlea -16(%%esp),%%edx\n\t"
                 "sub $20,%%esp\n\t.cfi_adjust_cfa_offset 20\n\t"
                 "mov %%ecx,(%%esp)\n\tpush %%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
                 "add $36,%%esp\n\t.cfi_adjust_cfa_offset -36\n\tret $4"
        : : [body] "i"(&VehiclePartDamageBehaviour::ConstructIncoming) : "memory");
}

struct VehiclePartDamageBehaviour::Destruction {
    VehiclePartDamageBehaviour* self;
    volatile unsigned* cleanupSelf;
    volatile int credit;
    unsigned reply;
    static void Run(void* payload) {
        auto& state = *static_cast<Destruction*>(payload);
        auto* const self = state.self;
        self->primaryTable = NFS_AT(vehiclePartDamageDispatch);
        state.credit = 0;
        unsigned cell = Address(&self->firstPartRecord);
        for (unsigned left = 23; left != 0; --left, cell += 4) {
            const unsigned part = Read(cell);
            state.reply = part;
            if (part != 0) {
                Write(part + 8u, 0);
                Write(part + 12u, 0);
                state.reply = Address(memory::ObjPool::ReleaseObjectTo(
                    &PartPool()->objects, Pointer(part)));
                Write(cell, 0);
            }
        }
        unsigned index = 0;
        if (self->zoneCount != 0) {
            cell = Address(&self->firstZone);
            do {
                const unsigned zone = Read(cell);
                if (zone != 0) {
                    VehiclePartDamageZone::DestroyEntry(
                        static_cast<VehiclePartDamageZone*>(Pointer(zone)));
                    memory::ObjPool::ReleaseObjectTo(&ZonePool()->objects, Pointer(zone));
                    Write(cell, 0);
                }
                state.reply = self->zoneCount;
                ++index;
                cell += 4;
            } while (index < state.reply);
        }
        RestoreBase(Address(self));
        state.credit = -1;
    }
    static void Release(void* payload) {
        auto& state = *static_cast<Destruction*>(payload);
        if (state.credit == 0) {
            state.credit = -1;
            RestoreBase(*state.cleanupSelf);
        }
    }
};

unsigned VehiclePartDamageBehaviour::DestroyIncoming(
    VehiclePartDamageBehaviour* self, volatile unsigned& cleanupSelf) {
    Destruction state{Opaque(self), &cleanupSelf, -1, 0};
    platform::RunWithRuntimeCleanup(Destruction::Run, Destruction::Release, &state);
    return state.reply;
}
unsigned VehiclePartDamageBehaviour::Destroy() {
    volatile unsigned cleanupSelf = Address(this);
    return DestroyIncoming(this, cleanupSelf);
}
unsigned NFS_THISCALL VehiclePartDamageBehaviour::DestroyEntry(VehiclePartDamageBehaviour*) {
    asm volatile("sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\t"
                 "mov %%ecx,(%%esp)\n\tpush %%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
                 "add $24,%%esp\n\t.cfi_adjust_cfa_offset -24\n\tret"
        : : [body] "i"(&VehiclePartDamageBehaviour::DestroyIncoming) : "memory");
}
VehiclePartDamageBehaviour* VehiclePartDamageBehaviour::DeleteIncoming(
    VehiclePartDamageBehaviour* self, const volatile unsigned char* flags) {
    DestroyEntry(self);
    if ((*flags & 1u) != 0) memory::runtime::Release(self);
    return self;
}
VehiclePartDamageBehaviour* NFS_THISCALL VehiclePartDamageBehaviour::DeleteEntry(
    VehiclePartDamageBehaviour*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&VehiclePartDamageBehaviour::DeleteIncoming) : "memory");
}

unsigned VehiclePartDamageBehaviour::InitializePivots() {
    const unsigned first = Read(Address(this) + 0x70u);
    Write(first + 0x10u, 0x3fdd70a4u);
    Write(first + 0x14u, 0xbf75c28fu);
    Write(first + 0x18u, 0);
    const unsigned second = Read(Address(this) + 0x5cu);
    Write(second + 0x10u, 0xbf90a3d7u);
    Write(second + 0x14u, 0xbf5c28f6u);
    Write(second + 0x18u, 0);
    return second;
}
unsigned NFS_THISCALL VehiclePartDamageBehaviour::InitializePivotsEntry(
    VehiclePartDamageBehaviour* self) {
    return self->InitializePivots();
}
unsigned VehiclePartDamageBehaviour::Reset() {
    unsigned cell = Address(&firstPartRecord);
    for (unsigned left = 23; left != 0; --left, cell += 4) {
        const unsigned part = Read(cell);
        WriteHalf(part, 0);
        WriteByte(part + 0x61u, 0);
        WriteByte(part + 0x60u, 1);
    }
    unsigned count = zoneCount;
    if (count != 0) {
        unsigned index = 0;
        cell = Address(&firstZone);
        do {
            WriteHalf(Read(cell) + 4u, 0);
            SetZoneDamage(index, 0);
            count = zoneCount;
            ++index;
            cell += 4;
        } while (index < count);
    }
    void* const heldOwner = owner;
    if (heldOwner == nullptr) return 0;
    const unsigned holder = Read(Address(heldOwner) + 0x84u);
    if (holder != 0) {
        for (unsigned offset = 0; offset != 0x88u; offset += 4)
            Write(holder + 0x274u + offset, 0x01010101u);
        WriteHalf(holder + 0x2fcu, 0x0101u);
        WriteByte(holder + 0x2feu, 1);
        const unsigned caliper = str::Hash(reinterpret_cast<const char*>(NFS_AT(brakeCaliperPartName)));
        const unsigned pick = Read(holder + 0x300u);
        bool matches = false;
        if (pick != 0 && ReadByte(pick + 4u) == 0x4cu)
            matches = CodeAt<KeyOf>(0x0074d070u)(Pointer(pick)) == caliper;
        if (pick != 0 && (ReadByte(pick + 4u) == 0x42u || matches))
            WriteByte(holder + 0x2b6u, 0);
    }
    return static_cast<unsigned>(world::Rebuild_755800(owner));
}
unsigned NFS_THISCALL VehiclePartDamageBehaviour::ResetEntry(VehiclePartDamageBehaviour* self) {
    return self->Reset();
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0075f0a0, nfs::car::VehiclePartDamageBehaviour::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x0075f0a0, nfs::car::VehiclePartDamageBehaviour::ConstructEntry);
NFS_BIND_CODE(0x0075c8a0, nfs::car::VehiclePartDamageBehaviour::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0075c8a0, nfs::car::VehiclePartDamageBehaviour::DestroyEntry);
NFS_BIND_CODE(0x0075da70, nfs::car::VehiclePartDamageBehaviour::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x0075da70, nfs::car::VehiclePartDamageBehaviour::DeleteEntry);
NFS_BIND_CODE(0x00754410, nfs::car::VehiclePartDamageBehaviour::InitializePivotsEntry);
NFS_DIAGNOSTIC_CODE(0x00754410, nfs::car::VehiclePartDamageBehaviour::InitializePivotsEntry);
NFS_BIND_CODE(0x0075c330, nfs::car::VehiclePartDamageBehaviour::ResetEntry);
NFS_DIAGNOSTIC_CODE(0x0075c330, nfs::car::VehiclePartDamageBehaviour::ResetEntry);
NFS_BIND_CODE(0x00736b70, nfs::car::RestorePartDamageBase);
NFS_DIAGNOSTIC_CODE(0x00736b70, nfs::car::RestorePartDamageBase);
NFS_BIND_CODE(0x00736b80, nfs::car::DeletePartDamageBase);
NFS_DIAGNOSTIC_CODE(0x00736b80, nfs::car::DeletePartDamageBase);
