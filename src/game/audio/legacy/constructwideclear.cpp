#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/audio/original_data/objects.h"
#include "core/original.h"

namespace nfs::shape6 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A wide object emptied field by field, with gaps where the compiler had
// nothing to clear, and the table written last.
template <auto Vtable>
void* NFS_THISCALL ConstructWideClear(void* self) {
    At<unsigned>(self, 0x04) = 0u;
    At<unsigned>(self, 0x08) = 0u;
    At<unsigned>(self, 0x0c) = 0u;
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned>(self, 0x20) = 0u;
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned>(self, 0x2c) = 0u;
    At<unsigned>(self, 0x30) = 0u;
    At<unsigned>(self, 0x34) = 0u;
    At<unsigned>(self, 0x3c) = 0u;
    At<unsigned>(self, 0x40) = 0u;
    At<unsigned>(self, 0x0) = Vtable.Address();
    return self;
}

}  // namespace nfs::shape6

namespace {

NFS_BIND_CODE(0x004e54c0, nfs::shape6::ConstructWideClear<NFS_COPY_LOCATION(rdata_00898BBC, 0x98)>);
NFS_DIAGNOSTIC_CODE(0x004e54c0, nfs::shape6::ConstructWideClear<NFS_COPY_LOCATION(rdata_00898BBC, 0x98)>);
NFS_BIND_CODE(0x004e5640, nfs::shape6::ConstructWideClear<NFS_COPY_LOCATION(rdata_00898BBC, 0xf0)>);
NFS_DIAGNOSTIC_CODE(0x004e5640, nfs::shape6::ConstructWideClear<NFS_COPY_LOCATION(rdata_00898BBC, 0xf0)>);

}  // namespace
