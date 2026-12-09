#include "game/car/original_data/car_resource_slots.h"
#include "game/car/damage/vehicledamagepart.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/garage/carpart_catalogue.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
void Write(unsigned address, unsigned value) { *reinterpret_cast<volatile Word*>(address) = value; }
void WriteHalf(unsigned address, unsigned short value) {
    *reinterpret_cast<volatile Half*>(address) = value;
}
void WriteByte(unsigned address, unsigned char value) {
    *reinterpret_cast<volatile unsigned char*>(address) = value;
}
}  // namespace

VehicleDamagePart* VehicleDamagePart::ConstructIncoming(
        VehicleDamagePart* subject, const volatile unsigned* homes) {
    auto* const self = Opaque(subject);
    const unsigned address = Address(self);
    const unsigned slot = homes[1];
    Write(address + 4, slot);
    WriteHalf(address, 0);
    WriteByte(address + 0x60, 1);
    WriteByte(address + 0x61, 0);
    Write(address + 0x10, 0);
    Write(address + 0x14, 0);
    Write(address + 0x18, 0);
    Write(address + 0x20, 0x3f800000u);
    Write(address + 0x34, 0x3f800000u);
    Write(address + 0x48, 0x3f800000u);
    Write(address + 0x5c, 0x3f800000u);
    // The owner home is read between the diagonal and remaining matrix stores.
    const unsigned owner = homes[0];
    Write(address + 0x24, 0);
    Write(address + 0x28, 0);
    Write(address + 0x2c, 0);
    Write(address + 0x30, 0);
    Write(address + 0x38, 0);
    Write(address + 0x3c, 0);
    Write(address + 0x40, 0);
    Write(address + 0x44, 0);
    Write(address + 0x4c, 0);
    Write(address + 0x50, 0);
    Write(address + 0x54, 0);
    Write(address + 0x58, 0);
    if (owner == 0) return self;
    const unsigned table = Read(owner + 0x84u);
    if (table == 0) return self;
    const unsigned index = Read(address + 4);
    const unsigned entry = Read(table + index * 4u + 0x48u);
    Write(address + 8, entry);
    if (entry != 0) {
        const unsigned model = Read(table);
        void* const cursor = frontend::CarPartDatabase_NewGetCarPart(
            reinterpret_cast<void*>(NFS_AT(carPartTableCatalog)), __builtin_bit_cast(int, model),
            __builtin_bit_cast(int, index), 0, reinterpret_cast<void*>(entry), -1);
        Write(address + 12, Address(cursor));
    }
    return self;
}

VehicleDamagePart* NFS_THISCALL VehicleDamagePart::ConstructEntry(
        VehicleDamagePart*, void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [body] "i"(&ConstructIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0074c540, nfs::car::VehicleDamagePart::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x0074c540, nfs::car::VehicleDamagePart::ConstructEntry);
