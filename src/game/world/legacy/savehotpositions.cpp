#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/world/original_data/objects.h"

#include "game/file/legacy/file.h"
#include "game/file/bfile_text_output.h"




// SaveHotPositions, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00736500, 133 bytes. Writes the hot-position script: opens the named
// file (bOpen 0x0065F680 with 6, 1), prints the header 0x008B47A0 with the
// name, then one line 0x008B4760 per 0x20-byte record -- floats +0x0,
// +0x4, +0x8 as doubles, the halfword +0x10, float +0x14 as a double --
// and closes it (0x0065AED0). A count <= 0 prints no lines (`jle` at
// 0x0073652F). Cdecl, bare `ret`.
using SaveScript736500OpenFn = void*(const char* name, int mode, int flags);
using SaveScript736500CloseFn = void(void* file);

void SaveHotPositions_736500(const char* name, const unsigned char* records,
                             int count) {
    void* const file =
        ::nfs::CodeAt<SaveScript736500OpenFn>(0x0065f680u)(name, 6, 1);
    if (file == nullptr) {
        return;
    }
    ::nfs::file::BFileTextOutput::Print(
        static_cast<::nfs::file::BFile*>(file), reinterpret_cast<const char*>(NFS_AT(rdata_008B47A0)), name);
    const unsigned char* record = records;
    for (int left = count; left > 0; --left) {
        void* const at = const_cast<unsigned char*>(record);
        ::nfs::file::BFileTextOutput::Print(
            static_cast<::nfs::file::BFile*>(file), reinterpret_cast<const char*>(NFS_AT(rdata_008B4760)),
            static_cast<double>(At<float>(at, 0x0)),
            static_cast<double>(At<float>(at, 0x4)),
            static_cast<double>(At<float>(at, 0x8)),
            static_cast<unsigned>(At<unsigned short>(at, 0x10)),
            static_cast<double>(At<float>(at, 0x14)));
        record += 0x20;
    }
    ::nfs::CodeAt<SaveScript736500CloseFn>(0x0065aed0u)(file);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00736500, nfs::world::SaveHotPositions_736500);
NFS_DIAGNOSTIC_CODE(0x00736500, nfs::world::SaveHotPositions_736500);
