#include "game/file/filesystem/data_location.h"
#include "platform/imports.h"
#include "game/file/filesystem/system.h"
#include "game/file/bfile_system.h"
#include "game/frontend/settings/installation_settings.h"
#include "platform/window.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/file/original_data/objects.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world { void PublishSettings_6cb9d0(); }

namespace nfs::file {
namespace {
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
// These existing byte-result entries also supply the upper24 EAX bits used
// by the startup callers. Do not normalize their reply through a char/bool.
unsigned __attribute__((naked, noipa)) SelectDriveReply() {
    asm volatile("jmp %P[select]\n\t"
        :: [select] "i"(&GameDataLocation::SelectDrive) : "memory");
}
unsigned __attribute__((naked, noipa)) ProbeDriveReply(unsigned) {
    asm volatile("jmp %P[probe]\n\t"
        :: [probe] "i"(&GameDataLocation::ProbeDrive) : "memory");
}
unsigned WithLowByte(unsigned reply, unsigned char byte) {
    return (reply & 0xffffff00u) | byte;
}
}

unsigned char GameDataLocation::StreamingInstallFlag() {
    return Global<unsigned char>(NFS_AT(bss_00982C30));
}

__attribute__((naked, noipa)) static unsigned char StreamingInstallFlagEntry() {
    asm volatile("movb %0, %%al\n\tret"
        :: "m"(*reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_00982C30))) : "eax");
}

unsigned GameDataLocation::Initialize() {
    using ErrorModeFunction = unsigned NFS_STDCALL(unsigned);
    Global<ErrorModeFunction*>(NFS_IMPORT_AT(SetErrorMode))(1u);
    Global<unsigned char>(NFS_AT(bss_0093DD0C)) = 0;
    Root()[0] = '\0';
    NFS_OBJ(bss_0093DE10) = 0;
    NFS_OBJ(bss_0093DE14) = 0;
    NFS_OBJ(bss_0093DE18) = 0;
    NFS_OBJ(bss_0093DE1C) = 0;
    frontend::InstallationSettings::Read();
    Global<unsigned char>(NFS_AT(data_008F945C)) =
        static_cast<unsigned char>(Root()[0]);
    world::PublishSettings_6cb9d0();
    FileSystem::Start(nullptr, 0);
    const unsigned reply = SelectDriveReply();
    // 6CBAC4 clears this byte, leaving the adjacent startup flags intact.
    Global<unsigned char>(NFS_AT(bss_00982C30)) = 0;
    if (static_cast<unsigned char>(reply) != 0) {
        SetRoot(SelectedDrive());
    }
    return reply;
}

unsigned GameDataLocation::WaitForMedia() {
    // The import is captured once, before the retry loop, as at6CBB71.
    auto* const messageBox = platform::window::CaptureMessageBox();
    for (;;) {
        unsigned reply;
        if (NFS_OBJ(data_009018BC) != 0) {
            reply = SelectDriveReply();
        } else {
            reply = ProbeDriveReply(Global<unsigned char>(NFS_AT(data_008F945C)));
        }
        const bool found = static_cast<unsigned char>(reply) != 0;
        NFS_OBJ(data_009018BC) = found ? 0u : 1u;
        if (NFS_OBJ(rdata_008A9260) != 0 || found) {
            return WithLowByte(reply, 1);
        }
        reply = static_cast<unsigned>(Exists(
            reinterpret_cast<const char*>(NFS_AT(rdata_008A17C8))));
        if (reply != 0) return WithLowByte(reply, 1);
        reply = static_cast<unsigned>(messageBox(
            nullptr, reinterpret_cast<const char*>(NFS_AT(rdata_008AF66C)),
            reinterpret_cast<const char*>(NFS_AT(rdata_008AF684)), 1u));
        if (reply != 1u) return WithLowByte(reply, 0);
    }
}
}  // namespace nfs::file

NFS_BIND_CODE(0x006cba70, nfs::file::GameDataLocation::Initialize);
NFS_DIAGNOSTIC_CODE(0x006cba70, nfs::file::GameDataLocation::Initialize);
NFS_BIND_CODE(0x006cbb70, nfs::file::GameDataLocation::WaitForMedia);
NFS_DIAGNOSTIC_CODE(0x006cbb70, nfs::file::GameDataLocation::WaitForMedia);

NFS_BIND_CODE(0x006cbb60, nfs::file::StreamingInstallFlagEntry);
NFS_DIAGNOSTIC_CODE(0x006cbb60, nfs::file::StreamingInstallFlagEntry);
