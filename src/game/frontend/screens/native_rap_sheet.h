#pragma once

#include "game/frontend/engine/native_frontend_events.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/attrib/images/native_attribute_access.h"

namespace nfs::frontend::native {
// RapSheetLogin 52C670, RapSheetMain 52C790 and its six record pages.
class NativeRapSheet {
public:
    static bool Matches(std::string_view name);
    bool BindPackage(NativePackage&,const NativeTextResources&,
        const NativePlayerCarCatalog&,std::span<const std::uint8_t> profile,
        const std::filesystem::path& root,std::string& error);
    void Input(FrontendEvents&,MainMenuEvent);
    void HandleMessage(MainMenuEvent);
    std::uint32_t ButtonGuid(std::uint32_t hit) const;
    std::span<const MainMenuEvent> PendingEvents() const { return events_; }
    void ClearEvents() { events_.clear(); }
    MainMenuTransition TakeTransition();
private:
    enum class Page { Login,Login2,Main,Summary,Vehicles,Infractions,Cost,Pursuits,Levels,Rankings,Detail };
    void Publish();
    void PublishIdentity();
    void PublishVehicles();
    void PublishRankings();
    void Label(unsigned hash,std::string_view value,unsigned language=0xffffffffu);
    void Label(std::string_view name,std::string_view value);
    void Number(unsigned hash,unsigned value);
    void Format(unsigned hash,unsigned language,std::string_view value);
    void Format(unsigned hash,unsigned language,unsigned value);
    unsigned Statistic(unsigned which,bool lifetime) const;
    unsigned Rank(unsigned which) const;
    unsigned Infraction(unsigned which,bool outstanding) const;
    unsigned InfractionSum(bool outstanding) const;
    unsigned Fine(std::size_t row) const;
    unsigned Counter(unsigned offset) const;
    std::vector<std::size_t> CarRows() const;
    std::string CarName(unsigned key) const;
    void Finish();
    unsigned SelectedHash() const;
    NativePackage* package_=nullptr;
    const NativeTextResources* text_=nullptr;
    const NativePlayerCarCatalog* cars_=nullptr;
    std::span<const std::uint8_t> profile_;
    attrib::NativeAttributeAccess attributes_;
    std::filesystem::path root_;
    std::string alias_,caseFile_;
    std::vector<MainMenuEvent> events_;
    MainMenuTransition transition_{};
    Page page_=Page::Login;
    int endGameStep_=-1;
    unsigned selected_=0,mainSelection_=0,statistic_=0,pursuit_=0,first_=0;
    unsigned pendingHash_=0;
    bool cancel_=false,skip_=false,lifetime_=false,outstanding_=true,closing_=false;
};
}
