#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
void NFS_THISCALL AddEntry_4f9f90(void* self, unsigned first, unsigned second, unsigned third, unsigned fourth);
}  // namespace nfs::render



namespace nfs::stl {

void NFS_THISCALL ListClear_4ea770(void* self);

}  // namespace nfs::stl

namespace nfs::sweep26 {

namespace {

unsigned char* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

}  // namespace

// 0x004FA050. Clear the list at +0x1C and put four entries back. The three
// numbers of each entry are float bit patterns pushed as words -- 6270.0,
// 933.0, 17.0 and so on -- and they go across as words here for the same
// reason: what 0x004F9F90 makes of them is its business.
void NFS_THISCALL Reset_4fa050(void* self) {
    using EntryFn =
        void NFS_THISCALL(void*, unsigned, unsigned, unsigned, unsigned);

    ::nfs::stl::ListClear_4ea770(Field(self, 0x1c));
    ::nfs::Named<EntryFn>(&::nfs::render::AddEntry_4f9f90)(self, 0x4593f000u, 0x44694000u,
                                    0x41880000u, 4u);
    ::nfs::Named<EntryFn>(&::nfs::render::AddEntry_4f9f90)(self, 0x45557000u, 0x44800000u,
                                    0x42980000u, 4u);
    ::nfs::Named<EntryFn>(&::nfs::render::AddEntry_4f9f90)(self, 0x455de000u, 0x44a9e000u,
                                    0x42b80000u, 4u);
    ::nfs::Named<EntryFn>(&::nfs::render::AddEntry_4f9f90)(self, 0x455fe000u, 0x4486e000u,
                                    0x42aa0000u, 4u);
}

}  // namespace nfs::sweep26

NFS_BIND_CODE(0x004fa050, nfs::sweep26::Reset_4fa050);
NFS_DIAGNOSTIC_CODE(0x004fa050, nfs::sweep26::Reset_4fa050);
