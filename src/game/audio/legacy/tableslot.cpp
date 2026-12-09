#include "game/audio/banks/message_bank_record_table.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/audio/original_data/objects.h"

namespace nfs::shape2 {

// fld of a constant; the argument is taken off the stack and never read
template <auto Global>
float NFS_STDCALL ConstFloat(unsigned) {
    return *reinterpret_cast<const float*>(Global.Address());
}

}  // namespace nfs::shape2

namespace {

NFS_BIND_CODE(0x004ab770, nfs::shape2::ConstFloat<NFS_COPY_LOCATION(rdata_00894B60)>);
NFS_DIAGNOSTIC_CODE(0x004ab770, nfs::shape2::ConstFloat<NFS_COPY_LOCATION(rdata_00894B60)>);
NFS_BIND_CODE(0x0083267a, nfs::audio::record_table_detail::ResetState);
NFS_DIAGNOSTIC_CODE(0x0083267a, nfs::audio::record_table_detail::ResetState);
NFS_BIND_CODE(0x00832691, nfs::audio::record_table_detail::ResetState);
NFS_DIAGNOSTIC_CODE(0x00832691, nfs::audio::record_table_detail::ResetState);

}  // namespace
