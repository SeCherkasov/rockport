#include "game/render/lighting/blended_shader_parameters.h"
#include "platform/render/materials.h"
namespace nfs::render {
void BlendedShaderServices::FloatWord(platform::render::Material* material,void* handle,unsigned word) {
    platform::render::MaterialSetFloatWords(material,static_cast<platform::render::MaterialParameter*>(handle),word);
}
void BlendedShaderServices::Vector(platform::render::Material* material,void* handle,const float* value) {
    platform::render::MaterialSetVector(material,static_cast<platform::render::MaterialParameter*>(handle),value);
}
void BlendedShaderServices::Texture(platform::render::Material* material,void* handle,void* resource) {
    platform::render::MaterialSetTexture(material,static_cast<platform::render::MaterialParameter*>(handle),resource);
}
} // namespace nfs::render
