#pragma once

#include "game/ai/pursuit/native_pursuit_policy.h"
#include "game/frontend/engine/native_frontend_events.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/race/session/native_career_milestones.h"
#include <optional>

namespace nfs::frontend::native {
class NativeTextResources;
void SetArrestTicker(NativePackage&, const NativeTextResources&, const ai::NativePursuitSnapshot&);
struct NativePursuitChallengeReward {
    unsigned name=0,ordinal=0,bounty=0;
    float target=0,value=0;
};

// Presentation only: the session commits the outcome once before opening.
class NativePursuitRewards final {
public:
    bool Open(NativePackageRegistry& registry, NativeTextResources& text,
              const ai::NativePursuitSnapshot& pursuit,
              std::span<const race::native::NativeCareerMilestone> awarded,
              std::span<const race::native::NativeCareerMilestone> milestones,
              std::string& error,const NativePursuitChallengeReward* challenge=nullptr,bool epic=false);
    void Input(MainMenuEvent event);
    void Advance(std::int32_t milliseconds);
    bool Active() const { return active_; }
    NativePackage* Package() {
        return active_ ? (summary_ ? &summaryPackage_ : &rewards_) : nullptr;
    }
    unsigned ButtonGuid(unsigned hit) const;

private:
    void Notify();
    void Handle(MainMenuEvent event);
    void Publish(unsigned name, unsigned amount, std::string_view caption, bool milestone);
    void NextTicker();
    void FinishTicker();
    void ShowSummary();
    void SummaryPage();
    void Label(NativePackage& package, unsigned hash, std::string_view text);
    std::string Title(const race::native::NativeCareerMilestone& row) const;
    std::string Value(unsigned name, float value) const;
    std::string ChallengeTitle() const;
    std::string ChallengeValue() const;

    NativePackage rewards_;
    NativePackage summaryPackage_;
    NativeTextResources* text_ = nullptr;
    FrontendEvents events_;
    ai::NativePursuitSnapshot pursuit_;
    std::optional<NativePursuitChallengeReward> challenge_;
    std::vector<race::native::NativeCareerMilestone> awarded_;
    std::vector<race::native::NativeCareerMilestone> milestones_;
    int ticker_ = -1;
    float total_ = 0;
    unsigned positionScript_ = 0;
    unsigned page_ = 0;
    unsigned first_ = 0;
    bool active_ = false;
    bool summary_ = false;
    bool initialized_ = false;
    bool finished_ = false;
    bool accepting_ = false;
};
} // namespace nfs::frontend::native
