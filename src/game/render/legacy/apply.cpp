#if defined(__i386__)
#include "game/render/lighting/scene_light.h"
#include "game/render/lighting/lighting_legacy_publication.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/render/original_data/objects.h"
namespace nfs::render {
namespace {
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
}
void Apply_6c6300(void* owner) {
    auto output=lighting_legacy::Services();
    PublishAmbientLight(*static_cast<LightShaderState*>(owner),NFS_OBJ(data_009018C4),output);
}
}
NFS_BIND_CODE(0x006c6300,nfs::render::Apply_6c6300);
NFS_DIAGNOSTIC_CODE(0x006c6300,nfs::render::Apply_6c6300);
#endif
