#pragma once
#include "game/frontend/engine/native_frontend_events.h"
#include "game/frontend/widgets/widget_numeric.h"
#include <array>
#include <optional>
#include <filesystem>
#include <utility>
namespace nfs::render {class TextureArchive;}
namespace nfs::frontend::native {
class NativePackageRegistry;class NativeTextResources;struct NativePlayerCarRide;
struct NativePerformanceSettings {
    std::array<std::array<float,7>,3> presets{};
    std::array<bool,7> available{};
    unsigned preset=0;
    std::size_t offset=~std::size_t{};
    bool supercharger=false;
    bool Available()const{for(bool value:available)if(value)return true;return false;}
};
bool ReadNativePerformanceSettings(const std::filesystem::path&,std::span<const std::uint8_t>,
    const NativePlayerCarRide&,NativePerformanceSettings&,std::string&);
bool WriteNativePerformanceSettings(std::span<const std::uint8_t>,const NativePerformanceSettings&,
    std::vector<std::uint8_t>&,std::string&);
class NativePerformanceTuning final:private WidgetPublication {
public:
    bool Open(NativePackageRegistry&,NativeTextResources&,const render::TextureArchive&,
        const NativePerformanceSettings&,std::string&);
    void Input(MainMenuEvent);
    void Advance(std::int32_t);
    NativePackage* Package(){return confirm_?&dialog_:&package_;}
    NativePackage* UnderDialog(){return confirm_?&package_:nullptr;}
    std::uint32_t ButtonGuid(std::uint32_t)const;
    struct Result {bool save=false,resume=false;NativePerformanceSettings settings;};
    std::optional<Result> TakeResult(){return std::exchange(result_,{});}
private:
    NativePackage package_,dialog_;FrontendEvents events_,dialogEvents_;
    NativePerformanceSettings settings_,original_;
    std::array<TuningSlider,7> sliders_{};
    NativeTextResources* text_=nullptr;const render::TextureArchive* textures_=nullptr;
    unsigned selected_=0,helpLine_=0;bool confirm_=false,yes_=false,help_=false;
    std::vector<std::u16string> helpLines_;std::optional<Result> result_;
    std::optional<Result> closingResult_;
    void Close(Result);
    void Publish();void Help();void PublishHelp();void ConfirmDiscard();
    NativeObject* Find(std::string_view);
    void Extent(void*,float*,float*)override;void Origin(void*,float*,float*)override;
    void SetExtent(void*,unsigned,unsigned)override;void Place(void*,unsigned,unsigned)override;
    void ReadScale(void*,float*,float*)override;void WriteScale(void*,unsigned,unsigned)override;
    void Integer(void*,int)override;void Number(void*,double)override;
    void Caption(void*,unsigned)override;void Script(void*,unsigned)override;
};
}
