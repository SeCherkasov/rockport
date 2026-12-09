#include "game/frontend/widgets/fe_toggle_widget.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"
#include "core/hook.h"
#include "core/original.h"


namespace nfs::frontend {

void MarkSubtree(void* node);

}  // namespace nfs::frontend

namespace nfs::shape19 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Four arguments are taken and dropped. The original reads only the fifth, and
// they are declared here for the sake of the `ret 0x14` that takes all five off
// the stack -- a constructor that removed fewer would move its caller's frame.
template <auto Vtable, unsigned Field, unsigned Tag>
void* NFS_THISCALL ConstructThenTag(void* self, unsigned, unsigned, unsigned,
                                    unsigned, unsigned char flag) {
    static_cast<::nfs::frontend::FEToggleWidget*>(self)->Initialize(flag);
    At<unsigned>(self, 0) = Vtable.Address();
    At<unsigned>(self, Field) = Tag;
    return self;
}

// What the field holds is let go; the field itself is left alone. Three spellings
// of the same shape, because the callee is named in two of them and its return
// type differs, and reached by address in the third.
template <unsigned Field, void (*Target)(void*)>
void NFS_THISCALL ReleaseFieldVoid(void* self) {
    Target(At<void*>(self, Field));
}

}  // namespace nfs::shape19

namespace {

NFS_BIND_CODE(0x00523c70, nfs::shape19::ConstructThenTag<NFS_COPY_LOCATION(rdata_0089CAA0, 0x54), 0x1cu, 0xc36b0000u>);
NFS_DIAGNOSTIC_CODE(0x00523c70, nfs::shape19::ConstructThenTag<NFS_COPY_LOCATION(rdata_0089CAA0, 0x54), 0x1cu, 0xc36b0000u>);
NFS_BIND_CODE(0x00523dd0, nfs::shape19::ConstructThenTag<NFS_COPY_LOCATION(rdata_0089CAA0, 0x90), 0x1cu, 0xc36b0000u>);
NFS_DIAGNOSTIC_CODE(0x00523dd0, nfs::shape19::ConstructThenTag<NFS_COPY_LOCATION(rdata_0089CAA0, 0x90), 0x1cu, 0xc36b0000u>);
NFS_BIND_CODE(0x00523ed0, nfs::shape19::ConstructThenTag<NFS_COPY_LOCATION(rdata_0089CAA0, 0xcc), 0x1cu, 0xc36b0000u>);
NFS_DIAGNOSTIC_CODE(0x00523ed0, nfs::shape19::ConstructThenTag<NFS_COPY_LOCATION(rdata_0089CAA0, 0xcc), 0x1cu, 0xc36b0000u>);
NFS_BIND_CODE(0x00523fd0, nfs::shape19::ConstructThenTag<NFS_COPY_LOCATION(rdata_0089CAA0, 0x108), 0x1cu, 0xc36b0000u>);
NFS_DIAGNOSTIC_CODE(0x00523fd0, nfs::shape19::ConstructThenTag<NFS_COPY_LOCATION(rdata_0089CAA0, 0x108), 0x1cu, 0xc36b0000u>);
NFS_BIND_CODE(0x0051f020, nfs::shape19::ReleaseFieldVoid<0xcu, &::nfs::frontend::MarkSubtree>);
NFS_DIAGNOSTIC_CODE(0x0051f020, nfs::shape19::ReleaseFieldVoid<0xcu, &::nfs::frontend::MarkSubtree>);

}  // namespace
