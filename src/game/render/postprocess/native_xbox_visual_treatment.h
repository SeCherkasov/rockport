#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include "game/render/postprocess/native_xbox_treatment_producer.h"

namespace nfs::platform::frontend { class Window; }
namespace nfs::platform::render { struct Material; }
namespace nfs::camera { struct CameraFrame; }
namespace nfs::render {
class TextureArchive;
using NativeXboxTreatmentSubject=NativeVisualTreatmentSubject;
struct NativeXboxMotionView {
    const camera::CameraFrame& frame;
    bool nisPermission;
    unsigned moverKind;
    bool outsidePov;
    bool primaryBlendActive=false;
};
// Published by the resident player owner, including frames delegated to NIS.
void PublishNativeXboxTreatmentSubject(void* device,const NativeXboxTreatmentSubject&);
// The car shader consumes the previous completed HDR adaptation, as in the
// original scene-before-treatment ordering. No legacy publication is borrowed.
bool PublishNativeXboxCarTreatment(void* device, platform::render::Material*, bool garage);
bool ReadNativeXboxCarLighting(void* device, unsigned skyCollection, float& specularScale, float (&shadow)[4]);
bool ReadNativeXboxCarShadow(void* device,float (&shadow)[4]);
bool PublishNativeXboxGarageEnvironment(void* device, platform::render::Material*, unsigned skyCollection);
// An isolated Xbox HDR/visual-treatment stage over the native scene. It does
// not publish the complete Xbox material/geometry profile as ready.
class NativeXboxVisualTreatment final {
public:
    NativeXboxVisualTreatment();
    ~NativeXboxVisualTreatment();
    // Called outside the frame; shader/target preparation never occurs in Draw.
    bool Prepare(platform::frontend::Window&, const std::filesystem::path& root,
                 TextureArchive&, std::string& error, bool afterWorldLoad=false, bool cinematic=false);
    bool Render(platform::frontend::Window&, bool garage,
                std::string& error, const NativeXboxMotionView&, bool cinematicDirector=false);
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
