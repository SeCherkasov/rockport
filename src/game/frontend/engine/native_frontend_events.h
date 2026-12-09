#pragma once

#include "game/frontend/screens/native_main_menu_screen.h"
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

namespace nfs::frontend::native {

struct FrontendPackageRequest {
    unsigned kind = 0, mask = 0;
    std::string package;
};

// Native FE message queue: package/object response records select real FNG
// scripts; EV records produced by their timeline notify the screen owner.
class FrontendEvents {
public:
    void Dispatch(NativePackage&, MainMenuEvent);
    // Input reaches the package's attached FE object; ordinary broadcasts
    // still use Dispatch. Attachment changes publish the stock notifications.
    void DispatchInput(NativePackage&, MainMenuEvent);
    void SelectAttached(NativePackage&, std::uint32_t guid);
    std::uint32_t AttachedGuid() const { return attached_; }
    // FEManager::AdvanceScreens (5642C0): FNG positions use 1200 ticks/sec.
    static std::int32_t TimelineStep(float elapsedSeconds);
    void AdvanceSeconds(NativePackage&, float elapsedSeconds);
    void Advance(NativePackage&, std::int32_t elapsedMilliseconds);
    std::vector<MainMenuEvent> TakeNotifications();
    std::vector<FrontendPackageRequest> TakePackageRequests();
    bool InputEnabled() const { return inputEnabled_; }
    void Clear();
private:
    struct Message { MainMenuEvent event; std::uint32_t owner, target; };
    void QueueAttachment(std::uint32_t guid);
    void Drain(NativePackage&);
    void Apply(NativePackage&, NativeObject*, std::span<const NativeRecord>, const Message&);
    std::deque<Message> queue_;
    std::vector<MainMenuEvent> notifications_;
    std::vector<FrontendPackageRequest> requests_;
    std::uint32_t attached_ = 0;
    bool inputEnabled_ = true;
};
} // namespace nfs::frontend::native
