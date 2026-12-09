#include "game/world/original_data/hot_position_script_token.h"
#include "game/script/speedscript.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::file {
int Exists(const char* path);
}  // namespace nfs::file


// ReadHotPositionScript, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace
// 0x007363C0 (ReadHotPositionScript in the reference map). Cdecl (path,
// positions, count), answers how many were read. The 0x20-byte records
// are cleared first (one DWORD+BYTE fill); with no such file nothing more
// happens. Otherwise a SpeedScript (0x0026C bytes, 0x00465AF0) reads the
// command at 0x008B4750 once per record: a vector -- x and y through the
// FPU, z as a word, as the original moves them -- into +0x00, a skipped
// string, a short into +0x10, and +0x14 zero unless another string and a
// float follow. The EH frame only unwinds the script.
using HotExistsFn = int(const char* path);

int ReadHotPositionScript_7363c0(const char* path, void* positions,
                                 int count) {
    ::nfs::FillBlock(positions, 0u, static_cast<unsigned>(count) << 5);
    int read = 0;
    if (::nfs::Named<HotExistsFn>(&::nfs::file::Exists)(path) == 0)
        return read;
    alignas(16) unsigned char script[0x26c];
    ::nfs::script::SpeedScript::Construct(script, path, 1);
    unsigned char* record = static_cast<unsigned char*>(positions);
    if (count > 0) {
        do {
            if (::nfs::script::SpeedScript::FindNextCommand(
                    script, reinterpret_cast<const char*>(NFS_AT(hotPositionScriptToken))) ==
                nullptr)
                break;
            unsigned char* const entry = record;
            ++read;
            record += 0x20;
            float scratch[3];
            const float* const where =
                ::nfs::script::SpeedScript::ReadVector3Argument(script, scratch);
            At<float>(entry, 0x0) = where[0];
            At<float>(entry, 0x4) = where[1];
            At<unsigned>(entry, 0x8) =
                *reinterpret_cast<const unsigned*>(where + 2);
            ::nfs::script::SpeedScript::ReadArgument(script);
            At<short>(entry, 0x10) = ::nfs::script::SpeedScript::ReadShortArgument(script);
            ::nfs::StoreWord<unsigned>(entry, 0x14, 0);
            if (::nfs::script::SpeedScript::HasNextArgument(script)) {
                ::nfs::script::SpeedScript::ReadArgument(script);
                At<float>(entry, 0x14) = static_cast<float>(
                    ::nfs::script::SpeedScript::ReadFloatArgument(script));
            }
        } while (read < count);
    }
    ::nfs::script::SpeedScript::ReleaseBuffers(script);
    return read;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007363c0, nfs::world::ReadHotPositionScript_7363c0);
NFS_DIAGNOSTIC_CODE(0x007363c0, nfs::world::ReadHotPositionScript_7363c0);
