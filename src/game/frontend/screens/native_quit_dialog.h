#pragma once

#include "game/frontend/engine/native_frontend_events.h"
#include "game/frontend/packages/native_package_registry.h"
#include <optional>
#include <utility>

namespace nfs::frontend::native {
class NativeTextResources;

// Main-menu quit confirmation: QuitKey_56c910 -> AnnounceChainHead_5a489c
// -> feDialogScreen. The underlying main-menu owner stays intact.
class NativeQuitDialog {
public:
    bool Open(NativePackageRegistry&, NativeTextResources&, std::string& error);
    bool OpenConfirmation(NativePackageRegistry&, NativeTextResources&, std::uint32_t prompt,
                          std::string& error,std::string_view argument={},bool inGame=false);
    bool OpenTimedVideo(NativePackageRegistry&,NativeTextResources&,bool inGame,std::string& error);
    bool OpenNotice(NativePackageRegistry&,NativeTextResources&,std::uint32_t prompt,
                    std::string& error,bool inGame=false);
    bool OpenTransmission(NativePackageRegistry&,NativeTextResources&,bool manual,std::string& error);
    bool OpenImpound(NativePackageRegistry&,NativeTextResources&,bool pay,bool marker,
                     unsigned quote,std::string& error);
    std::optional<std::uint32_t> TakeAction() { return std::exchange(actionReply_,{}); }
    std::optional<bool> TakeAnswer();
    void Input(MainMenuEvent);
    void Advance(std::int32_t milliseconds);
    void AdvanceSeconds(float seconds);
    bool Active() const { return active_; }
    bool QuitRequested() const { return reply_ == 0xbe34e004u; }
    NativePackage& Package() { return package_; }
    const NativePackage& Package() const { return package_; }
private:
    bool OpenPanel(const NativePackage&,NativeTextResources&,std::uint32_t prompt,
                   std::string& error,std::string_view argument,bool single);
    void Select(std::uint32_t hash);
    void UpdateTimedCaption();
    bool timedVideo_=false;
    unsigned timedOrigin_=0;
    const NativeTextResources* timedText_=nullptr;
    void Notifications();
    void Handle(MainMenuEvent);
    NativePackage package_;
    FrontendEvents events_;
    std::uint32_t reply_ = 0;
    bool active_ = false, accepting_ = false;
    bool single_ = false;
    unsigned rows_=2,defaultRow_=1;
    std::vector<std::uint32_t> actions_;
    std::optional<std::uint32_t> actionReply_;
};

// Rendered descendants inherit the authored button's input identity.
std::uint32_t NativeButtonGuid(const NativePackage&, std::uint32_t hit,
                               std::span<const std::uint32_t> buttonHashes);

} // namespace nfs::frontend::native
