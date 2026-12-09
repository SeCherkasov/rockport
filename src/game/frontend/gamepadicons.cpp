#include "game/file/archives/resource_file.h"
#include "game/frontend/gamepadicons.h"
#include "game/frontend/gamepad_icon_mapping.h"
#include "game/frontend/legacy/fengine.h"
#include "game/input/controller.h"
#include "core/config.h"
#include "core/log.h"
#include "core/original.h"
#include "core/paths.h"
#include <array>
#include <cstddef>
#include <cstdio>

namespace nfs::file {
void* Create_65fd30(const char*, unsigned, unsigned, unsigned, unsigned);
unsigned NFS_THISCALL BeginLoad_6616f0(void*, unsigned, unsigned);

}
namespace nfs::render { void* GetTextureInfo_503400(unsigned, int, int); }
namespace nfs::frontend {
unsigned char NFS_THISCALL VisitRowsUntilRefused_5b1560(void*, void*);
namespace {
// ComVars.ixx FEObject/FEImage, confirmed by SetImage_55b8c0 (0x0055B8C0).
struct Image {
    unsigned char nodeAndNames[0x18];
    unsigned type;
    unsigned flags;
    unsigned short renderContext, resourceIndex;
    unsigned handle;
};
static_assert(offsetof(Image, type) == 0x18);
static_assert(offsetof(Image, flags) == 0x1c);
static_assert(offsetof(Image, handle) == 0x24);

struct Visitor { void** vtable; unsigned style; };
unsigned char NFS_THISCALL Visit(void* context, void* object) {
    auto& image = *static_cast<Image*>(object);
    if (image.type != 1) return 1;
    const unsigned desired = GamepadIconKey(image.handle, static_cast<Visitor*>(context)->style);
    if (image.handle != desired) {
        image.handle = desired;
        image.flags |= 0x2400000u;
    }
    return 1;
}
bool ResourceReady() {
    static bool attempted = false, missing = false, ready = false;
    if (!attempted) {
        attempted = true;
        char path[4096];
        ::nfs::PathNextToModule("assets/ROCKPORT_GAMEPAD.TPK", path, sizeof(path));
        if (auto* check = std::fopen(path, "rb")) {
            std::fclose(check);
            // ResourceFile owns this process-lifetime texture pack, as in Controller.ixx.
            void* file = ::nfs::file::Create_65fd30(path, 0, 0, 0, 0);
            ::nfs::file::BeginLoad_6616f0(file, 0, 0);
            ::nfs::file::ResourceLoading::Service();
        } else {
            missing = true;
            ::nfs::LogWarn("Gamepad icon resource missing: %s", path);
        }
    }
    if (!missing && !ready) {
        ready = ::nfs::render::GetTextureInfo_503400(GamepadIconHashes[4][1], 0, 0) != nullptr &&
                ::nfs::render::GetTextureInfo_503400(GamepadIconHashes[4][2], 0, 0) != nullptr &&
                ::nfs::render::GetTextureInfo_503400(GamepadIconHashes[4][3], 0, 0) != nullptr;
        if (ready) ::nfs::LogInfo("Gamepad icon textures ready: Xbox, PlayStation, Switch");
    }
    return ready;
}
}

void UpdateGamepadIcons(void* engine) {
    const unsigned setting = ::nfs::GamepadIcons();
    const bool loaded = setting != 3 && ResourceReady();
    void* methods[] = {nullptr, reinterpret_cast<void*>(&Visit)};
    Visitor visitor{methods, loaded && ::nfs::input::controller::LastInputWasPad() ? (setting == 4 ? 3u : setting) : 0u};
    if (visitor.style > 3) visitor.style = 0;
    auto* package = static_cast<FEngine*>(engine)->field_e0;
    while (package) {
        ::nfs::Named<unsigned char NFS_THISCALL(void*, void*)>(
            &VisitRowsUntilRefused_5b1560)(package, &visitor);
        void* next = *reinterpret_cast<void**>(static_cast<unsigned char*>(package) + 4);
        if (next == package) break;
        package = next;
    }
}
}
