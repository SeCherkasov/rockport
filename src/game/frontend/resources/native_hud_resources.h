#pragma once
#include "game/frontend/garage/native_gauge_art.h"
#include <filesystem>
#include <memory>
#include <string>
namespace nfs::render {class TextureArchive;}
namespace nfs::frontend::native {
class NativePackage;class NativeMinimap;
// HudResourceManager5A65E0: private CPU reads, owner-thread publication/upload.
class NativeHudResources final {
public:
    struct Request {
        std::filesystem::path root;
        std::string event;
        NativeGaugeLayout gauge;
        bool drag=false,induction=false;
    };
    NativeHudResources();
    ~NativeHudResources();
    bool Begin(Request,std::string& error);
    bool Poll(NativePackage&,render::TextureArchive& shared,void* device,std::string& error);
    void Cancel();
    bool Begun()const;
    bool Ready()const;
    unsigned Generation()const;
    render::TextureArchive& Textures();
    NativeMinimap* Minimap();
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
