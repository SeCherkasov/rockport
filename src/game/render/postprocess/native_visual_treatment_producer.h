#pragma once
#include <filesystem>
#include <memory>
#include <optional>
#include <span>
#include <string>
namespace nfs::attrib {struct NativeAttributeAccess;}
namespace nfs::render::xbox360_environment {template<unsigned> struct PresetRecord;}
namespace nfs::render {
enum class NativeVisualTreatmentKind {Dynamic=0,Cinematic=1,Frontend=2};
struct NativeVisualTreatmentPerpetrator {float heat;bool pursued;};
struct NativeVisualTreatmentSubject {
    std::optional<NativeVisualTreatmentPerpetrator> perpetrator;
    std::optional<bool> engineNitrousActive;
    bool recoveringTime=false;
};
struct NativeVisualTreatmentInput {
    NativeVisualTreatmentKind kind;
    int worldTicks,wallTicks;
    float animationSeconds;
    bool cinematicDirector,primaryBlendActive,recoveringTime;
    std::optional<NativeVisualTreatmentPerpetrator> perpetrator;
    std::optional<bool> engineNitrousActive;
};
// The existing device lifecycle owner publishes the live subject independently
// of the requested graphics profile. Publication does not load profile assets.
void PublishNativeVisualTreatmentSubject(void* device,const NativeVisualTreatmentSubject&);
NativeVisualTreatmentSubject ReadNativeVisualTreatmentSubject(void* device);
// Shared 74B8B0/74C000 CPU state. Baseline loading reads only attributes.bin;
// the console adapter applies its separate externally supplied masked records.
class NativeVisualTreatmentProducer final {
public:
    NativeVisualTreatmentProducer();
    ~NativeVisualTreatmentProducer();
    bool LoadBaseline(const attrib::NativeAttributeAccess&,const std::filesystem::path&,std::string&);
    bool Load(const attrib::NativeAttributeAccess&,const std::filesystem::path&,
        std::span<const xbox360_environment::PresetRecord<56>>,
        std::span<const xbox360_environment::PresetRecord<22>>,std::string&);
    bool Update(const NativeVisualTreatmentInput&,std::string&);
    std::span<const float,0x184/4> Channels()const;
private:
    struct State;std::unique_ptr<State> state_;
};
}
