#if defined(__i386__)
#include "game/render/lighting/scene_light.h"
#include "game/render/lighting/lighting_legacy_publication.h"
#include "core/hook.h"
namespace nfs::render {
void SceneLight::Apply(LightShaderState& owner) {auto services=lighting_legacy::Services();Apply(owner,services);}
void SetLight_6c6450(void* owner) {SceneLight::Apply(*static_cast<LightShaderState*>(owner));}
}
NFS_BIND_CODE(0x006c6450,nfs::render::SetLight_6c6450);
NFS_DIAGNOSTIC_CODE(0x006c6450,nfs::render::SetLight_6c6450);
#endif
