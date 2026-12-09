#pragma once

#include "game/frontend/packages/native_package.h"
#include <filesystem>
#include <memory>

namespace nfs::render { class TextureArchive; }
namespace nfs::frontend::native {

// Native binding of MinimapNumeric and the installed chopped road artwork.
class NativeMinimap {
public:
    NativeMinimap();
    ~NativeMinimap();
    bool PrepareResources(const std::filesystem::path&,std::string_view event,std::string& error);
    bool BindPrepared(NativePackage&,render::TextureArchive&,void* device,std::string& error,
                      const render::TextureArchive* hudTextures=nullptr);
    bool Bind(NativePackage&, render::TextureArchive&, void* device,
              const std::filesystem::path& root, std::string_view event,
              std::string& error);
    bool Update(const float* position, const float* facing, float speed,
                bool inRace, std::uint8_t mapMode, std::string& error);
    void SetOpponent(unsigned index,const float* position,const float* facing);
    void SetPolice(unsigned index,const float* position,const float* facing);
    void SetScriptedCheckpoint(const float* position,bool visible);
    void SetSafehouse(const float* position);
    void SetFacilityMask(unsigned mask);
    void ClearBreakerIconsWithinSphere(const float* position,float radius);
    void SetGameplayState(bool raceActive,bool pursuitActive,bool cooldown,bool cinematic=false);
    void SetHudOffset(float offset);
    bool Bound() const;
    render::TextureArchive* Textures();
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
