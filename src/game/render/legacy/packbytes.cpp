#include <string.h>
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006BEB80. Four bytes gathered into a word in the order 3, 0, 1, 2.
unsigned PackBytes_6beb80(const unsigned char* bytes) {
    return (static_cast<unsigned>(bytes[3]) << 24) |
           (static_cast<unsigned>(bytes[0]) << 16) |
           (static_cast<unsigned>(bytes[1]) << 8) |
           static_cast<unsigned>(bytes[2]);
}

// 0x006C10E0. Defaults. The gaps are the original's: +0x0C, +0x24..0x2C and
// +0x3C are not written.
void* NFS_THISCALL ConstructDefaults_6c10e0(void* self) {
    At<unsigned>(self, 0x0) = 0u;
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x8) = 0u;
    At<unsigned>(self, 0x10) = 0x80808080u;
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned>(self, 0x18) = 0u;
    At<unsigned>(self, 0x1c) = 0x3f800000u;
    At<unsigned>(self, 0x20) = 0x3f800000u;
    At<unsigned>(self, 0x30) = 0x3f800000u;
    At<unsigned>(self, 0x34) = 0u;
    At<unsigned>(self, 0x38) = 0u;
    At<unsigned>(self, 0x40) = 0u;
    At<unsigned>(self, 0x44) = 0u;
    At<unsigned>(self, 0x48) = 0x3f800000u;
    return self;
}

// 0x006C13F0. The mode at 0x009017F4 folded onto three values: two and three
// both answer two, one answers one, everything else nought.
unsigned Mode_6c13f0() {
    const unsigned mode = NFS_OBJ(data_009017F4);
    if (mode == 3u || mode == 2u) {
        return 2u;
    }
    return mode == 1u ? 1u : 0u;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006beb80, nfs::render::PackBytes_6beb80);
NFS_DIAGNOSTIC_CODE(0x006beb80, nfs::render::PackBytes_6beb80);
NFS_BIND_CODE(0x006c10e0, nfs::render::ConstructDefaults_6c10e0);
NFS_DIAGNOSTIC_CODE(0x006c10e0, nfs::render::ConstructDefaults_6c10e0);
NFS_BIND_CODE(0x006c13f0, nfs::render::Mode_6c13f0);
NFS_DIAGNOSTIC_CODE(0x006c13f0, nfs::render::Mode_6c13f0);
