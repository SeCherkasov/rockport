#pragma once
#include "game/attrib/images/native_attribute_access.h"
#include "game/render/lighting/native_sky_phase.h"
#include "game/attrib/render/environment_numeric.h"
#include "game/render/lighting/xbox360_environment_format.h"
#include "game/world/weather/weather_field.h"
#include <array>
#include <filesystem>
#include <span>
#include <string>
#include <vector>
namespace nfs::platform::render {struct Material;}
namespace nfs::render {
class TextureArchive;
class NativeRaceEnvironment final {
public:
    bool Load(const std::filesystem::path&,std::string& error,
              std::span<const unsigned char> weatherParameters={});
    NativeSkyPhase SkyPhase() const {return {phase_,travel_};}
    void SetSkyPhase(NativeSkyPhase value) {phase_=value.phase;travel_=value.travel;Advance(0,0);}
    void Advance(float frameSeconds,float worldSeconds,bool weatherActive=true);
    void SetWeatherPosition(const float position[3]) {weatherPosition_={position[0],position[1]};}
    void SetRainChance(float chance) {rainOverride_=chance<.01f?-1.f:0.f;}
    void SetXboxProfile(bool);
    void Publish(platform::render::Material*,const float inverseWorld[16],TextureArchive&,bool sky,
                 unsigned solidKey=0,unsigned diffuseKey=0,bool consoleMaterial=false) const;
    // BlendSkyStates output +0x40 is the legacy sky owner's +0x60.
    float CarSpecularScale() const {return sky_.result[16];}
    void PublishVehicle(platform::render::Material*,const float world[16]) const;
    bool UsesParallax(unsigned normalKey) const;
    void PublishTree(platform::render::Material*) const;
    unsigned EnvironmentColourMask(bool dynamicEnvironment,unsigned diffuseKey) const;
    const float* SunDirection() const {return direction_.data();}
    const float* SunPosition() const {return sunPosition_.data();}
    float SkyOpacity() const {return sky_.key;}
    unsigned SkyModel() const {return skyModel_;}
    float RoadWetness() const {return roadWetness_;}
    bool IsEnvironmentModel(unsigned key) const;
    float RainIntensityAt(const float sceneryPosition[3]) const;
    unsigned AmbienceBankAt(const float sceneryPosition[3]) const;
    bool WindDegreesAt(const float sceneryPosition[3],float& degrees) const;
private:
    void PublishLighting(platform::render::Material*,const float inverseWorld[16],unsigned solidKey,unsigned diffuseKey) const;
    static const float* Block(void*,const void*,unsigned);
    static const float* Value(void*,const void*,unsigned,unsigned);
    struct XboxSky {
        const attrib::NativeAttributeImage::Collection* collection=nullptr;
        std::array<float,25> block{};
        xbox360_environment::PresetRecord<31> preset{};
    };
    bool LoadXboxSky(std::string& error);
    bool LoadWeather(std::span<const unsigned char>,std::string& error);
    void AdvanceWeather(float seconds);
    struct WeatherLayer {
        world::WeatherCellLayer layer{};
        std::vector<unsigned char> cells,byteNodes;
        std::vector<unsigned short> wordNodes;
    };
    std::array<WeatherLayer,4> weatherLayers_;
    std::array<float,2> weatherPosition_{};
    float weatherBlend_=0,weatherTarget_=0,rainLevel_=0,roadWetness_=0;
    float rainOverride_=0;
    bool weatherLayersReady_=false;
    std::vector<XboxSky> xboxSky_;
    std::vector<xbox360_environment::AmbientScale> ambientScales_;
    std::vector<unsigned> environmentBloomTextures_,parallaxNormals_;
    attrib::NativeAttributeAccess attributes_;
    attrib::BlendedSkyState sky_{};
    attrib::FogConstants fog_{};
    std::array<float,4> fogSunColour_{};
    unsigned fogValueWord_=0x3f800000u;
    std::array<unsigned,3> skyTextures_{};
    unsigned skyModel_=0;
    std::vector<unsigned> environmentModels_;
    std::array<float,4> direction_{};
    std::array<float,4> sunPosition_{};
    float phase_=0.45f,scroll_=0;
    std::array<float,4> treeParameters_{};
    int travel_=-1;
    bool treatment_=true;
    bool xbox_=false;
};
}
