#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/countdown.h"
#include "game/sim/registered_interface.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned HashUpperUnsigned(const char*); }

namespace nfs::frontend {

void Countdown::InitializeBaseAndListener(const char* package, const volatile unsigned& ownerArgument) {
    using Add = void* NFS_THISCALL(void*, unsigned, void*);
    auto* const self = static_cast<volatile Countdown*>(this);
    void* const ring = reinterpret_cast<unsigned char*>(this) + 8;
    self->table = NFS_AT(rdata_008A1E80);
    self->ringNext = ring;
    self->ringPrevious = ring;
    self->packageName = package;
    self->featureLow = 0x400;
    self->featureHigh = 0;
    self->field_20 = 0;
    self->field_24 = 0;
    self->field_28 = 0;
    // Native S4 is read after the preceding prefix stores.
    void* const owner = reinterpret_cast<void*>(ownerArgument);
    void* const listener = reinterpret_cast<unsigned char*>(this) + 0x30;
    self->listenerTable = NFS_AT(sharedUnitAndBaseInterface, 4);
    self->listenerOwner = owner;
    CodeAt<Add>(0x005d7930u)(owner,
        sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::Countdown>(), listener);
    self->listenerTable = NFS_AT(rdata_008A02A0, 0x18c);
    self->table = NFS_AT(rdata_008A2070, 0x10);
    self->listenerTable = NFS_AT(rdata_008A2070);
}

void Countdown::ResolveArt(const char* package) {
    using Hash = unsigned(const char*);
    using Expand = void* NFS_THISCALL(void*, unsigned);
    auto* const self = static_cast<volatile Countdown*>(this);
    self->step = -1;
    self->startTick = 0;
    self->artGroup = CodeAt<Expand>(0x0058bbd0u)(this,
        Named<Hash>(&str::HashUpperUnsigned)(reinterpret_cast<const char*>(NFS_AT(rdata_008A2060))));
    self->digitText = FEPackage::FindCurrentObjectByHash(
        package, Named<Hash>(&str::HashUpperUnsigned)(reinterpret_cast<const char*>(NFS_AT(rdata_008A2058))));
    self->shadowText = FEPackage::FindCurrentObjectByHash(
        package, Named<Hash>(&str::HashUpperUnsigned)(reinterpret_cast<const char*>(NFS_AT(rdata_008A2048))));
}

Countdown* Countdown::InitializeBorrowed(const volatile unsigned* incoming) {
    // Native S8 is held before stores or callbacks; S12 is never read.
    const char* const package = reinterpret_cast<const char*>(incoming[1]);
    InitializeBaseAndListener(package, incoming[0]);
    ResolveArt(package);
    return this;
}
Countdown* Countdown::Initialize(void* owner, const char* package) {
    const volatile unsigned incoming[] = {reinterpret_cast<unsigned>(owner), reinterpret_cast<unsigned>(package)};
    return InitializeBorrowed(incoming);
}
Countdown* __attribute__((noipa, force_align_arg_pointer))
Countdown::InitializeBody(Countdown* self, const volatile unsigned* incoming) {
    return self->InitializeBorrowed(incoming);
}
Countdown* NFS_THISCALL __attribute__((naked, noipa))
Countdown::InitializeStorage(Countdown*, void*, void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 : : "i"(&Countdown::InitializeBody) : "eax", "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059dd30, nfs::frontend::Countdown::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x0059dd30, nfs::frontend::Countdown::InitializeStorage);
