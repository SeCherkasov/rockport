#include "game/attrib/formations/pursuitformation.h"
#include "core/hook.h"
#include "game/memory/pools/fast_memory.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {

void PursuitFormation::Destroy() {
    field_0 = NFS_AT(rdata_00892B68);
    const unsigned first = field_14;
    if (first != 0) {
        // The native SAR/SHL pair clears the low five bits of capacity - first.
        const unsigned bytes = (field_1c - first) & ~31u;
        memory::FastMem::Global().Free(reinterpret_cast<void*>(first), bytes, nullptr);
    }
    field_14 = 0;
    field_18 = 0;
    field_1c = 0;
}

void NFS_THISCALL PursuitFormation::DestroyEntry(PursuitFormation* self) {
    self->Destroy();
}

enum class FormationShape { Base, BoxIn, RollingBlock, Follow, StaggerFollow, Pit, Herd };

namespace {

template <FormationShape Shape>
PursuitFormation* __attribute__((noipa, force_align_arg_pointer)) DeleteFormationStorage(
    PursuitFormation* self, const volatile unsigned char* flags) {
    self->Destroy();
    if ((*flags & 1u) != 0 && self != nullptr) {
        // Box-in and rolling-block allocate two words beyond the common prefix.
        constexpr unsigned bytes = Shape == FormationShape::BoxIn ||
                                   Shape == FormationShape::RollingBlock
            ? sizeof(PursuitFormation) + 2 * sizeof(unsigned)
            : sizeof(PursuitFormation);
        memory::FastMem::Global().Free(self, bytes, nullptr);
    }
    return self;
}

}  // namespace

// Preserve the actual caller flags cell across formation cleanup.
template <FormationShape Shape>
PursuitFormation* NFS_THISCALL __attribute__((naked, noipa)) DeleteFormation(
    PursuitFormation*, unsigned) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "leal 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4"
        :: "i"(&DeleteFormationStorage<Shape>) : "memory");
}

PursuitFormation* NFS_THISCALL PursuitFormation::Delete(PursuitFormation*, unsigned) {
    asm volatile("jmp %P0" :: "i"(&DeleteFormation<FormationShape::Base>) : "memory");
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00438190, nfs::attrib::PursuitFormation::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x00438190, nfs::attrib::PursuitFormation::DestroyEntry);
NFS_BIND_CODE(0x0043c230, nfs::attrib::PursuitFormation::Delete);
NFS_DIAGNOSTIC_CODE(0x0043c230, nfs::attrib::PursuitFormation::Delete);
NFS_BIND_CODE(0x0043f4e0, nfs::attrib::DeleteFormation<nfs::attrib::FormationShape::BoxIn>);
NFS_DIAGNOSTIC_CODE(0x0043f4e0, nfs::attrib::DeleteFormation<nfs::attrib::FormationShape::BoxIn>);
NFS_BIND_CODE(0x0043f730, nfs::attrib::DeleteFormation<nfs::attrib::FormationShape::RollingBlock>);
NFS_DIAGNOSTIC_CODE(0x0043f730, nfs::attrib::DeleteFormation<nfs::attrib::FormationShape::RollingBlock>);
NFS_BIND_CODE(0x0043fac0, nfs::attrib::DeleteFormation<nfs::attrib::FormationShape::Follow>);
NFS_DIAGNOSTIC_CODE(0x0043fac0, nfs::attrib::DeleteFormation<nfs::attrib::FormationShape::Follow>);
NFS_BIND_CODE(0x0043fe50, nfs::attrib::DeleteFormation<nfs::attrib::FormationShape::StaggerFollow>);
NFS_DIAGNOSTIC_CODE(0x0043fe50, nfs::attrib::DeleteFormation<nfs::attrib::FormationShape::StaggerFollow>);
NFS_BIND_CODE(0x00440010, nfs::attrib::DeleteFormation<nfs::attrib::FormationShape::Pit>);
NFS_DIAGNOSTIC_CODE(0x00440010, nfs::attrib::DeleteFormation<nfs::attrib::FormationShape::Pit>);
NFS_BIND_CODE(0x00440220, nfs::attrib::DeleteFormation<nfs::attrib::FormationShape::Herd>);
NFS_DIAGNOSTIC_CODE(0x00440220, nfs::attrib::DeleteFormation<nfs::attrib::FormationShape::Herd>);
