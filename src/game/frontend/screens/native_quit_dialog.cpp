#include "game/math/precision_arithmetic.h"
#include "game/frontend/screens/native_quit_dialog.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/frontend/garage/native_player_car_catalog.h"

#include <algorithm>
#include <bit>
#include "game/time/published_clock_ticks.h"
#include "game/math/scalar/integer_conversion.h"
#include <cstring>

namespace nfs::frontend::native {
namespace {
constexpr std::uint32_t kFirst = 0xb8a7c6ccu, kSecond = 0xb8a7c6cdu;
constexpr std::uint32_t kButtons[]{kFirst,kSecond,0xb8a7c6ceu};
constexpr std::uint32_t kAccept = 0x0c407210u;

void Text(NativePackage& package, std::uint32_t hash, std::uint32_t language) {
    auto* root = package.FindHash(hash);
    if (!root) return;
    const auto apply = [&](auto&& self, NativeObject& object) -> void {
        if (object.kind == 2) {
            object.textHash = language;
            object.text.clear();
            object.flags = (object.flags & ~2u) | 0x00400000u;
        }
        for (auto child : object.children) self(self, package.Objects()[child]);
    };
    apply(apply, *root);
}
}

std::uint32_t NativeButtonGuid(const NativePackage& package, std::uint32_t hit,
                               std::span<const std::uint32_t> buttonHashes) {
    const auto* object = package.FindGuid(hit);
    for (std::size_t remaining = package.Objects().size(); object && remaining > 0; --remaining) {
        if (std::find(buttonHashes.begin(), buttonHashes.end(), object->hash) != buttonHashes.end())
            return object->guid;
        object = object->parent < package.Objects().size() ? &package.Objects()[object->parent] : nullptr;
    }
    return 0;
}

bool NativeQuitDialog::Open(NativePackageRegistry& registry, NativeTextResources& text, std::string& error) {
    return OpenConfirmation(registry,text,0x075cac3bu,error);
}

std::optional<bool> NativeQuitDialog::TakeAnswer() {
    if (!reply_) return std::nullopt;
    const bool yes=reply_==0xbe34e004u;
    reply_=0;
    return yes;
}

bool NativeQuitDialog::OpenConfirmation(NativePackageRegistry& registry, NativeTextResources& text,
        std::uint32_t prompt, std::string& error,std::string_view argument,bool inGame) {
    // Empty descriptor package in frontend mode 3 normalizes to Dialog.fng.
    const auto* source = registry.Materialize(inGame?"InGameDialog.fng":"Dialog.fng", error);
    const bool single=prompt==0x40fa955du || prompt==0x80e4f27cu || prompt==0x9a772bd6u;
    return source && OpenPanel(*source,text,prompt,error,argument,single);
}

bool NativeQuitDialog::OpenTimedVideo(NativePackageRegistry& registry,NativeTextResources& text,bool inGame,std::string& error) {
    if(!OpenConfirmation(registry,text,0x07770ce7u,error,"10",inGame))return false;
    timedOrigin_=static_cast<unsigned>(copy::publishedWallClockTicks);timedText_=&text;timedVideo_=true;
    return true;
}
void NativeQuitDialog::UpdateTimedCaption() {
    if(!timedVideo_||!active_)return;
    // feDialogScreen57EE60/UpdateTimedCaption measures whole wall seconds
    // from its construction stamp; this clock continues while a race is paused.
    const int delta=std::bit_cast<int>(static_cast<unsigned>(copy::publishedWallClockTicks)-timedOrigin_);
    const int elapsed=math::IntegerConversion::ToInt32(math::Calculation(delta)*.00025f);
    std::string caption=timedText_->LookupExact(0x07770ce7u);
    if(const auto at=caption.find("%d");at!=std::string::npos)caption.replace(at,2,std::to_string(10-elapsed));
    std::vector<unsigned short> wide(caption.size()+1);timedText_->Widen(caption.c_str(),wide);
    if(auto* root=package_.FindHash(0x1e2640fau)){
        const auto publish=[&](auto&& self,NativeObject& object)->void {
            if(object.kind==2){object.text.assign(wide.begin(),std::find(wide.begin(),wide.end(),0));object.textHash=0;object.flags|=0x00400002u;}
            for(auto child:object.children)self(self,package_.Objects()[child]);
        };publish(publish,*root);
    }
    if(elapsed>=10){reply_=0x34dc1bcfu;active_=accepting_=false;timedVideo_=false;}
}
bool NativeQuitDialog::OpenPanel(const NativePackage& source,NativeTextResources& text,
        unsigned prompt,std::string& error,std::string_view argument,bool single) {
    const auto* caption = text.LookupExact(prompt);
    const auto* font = text.FindFont(0x545570c6u);
    if (!caption || !font) { error = "quit dialog caption or fitting font is unavailable"; return false; }
    package_ = source;
    timedVideo_=false;timedText_=nullptr;
    for (const auto hash : {0x1e2640fau, kFirst, kSecond, 0xf9363f30u, 0xfb8b67d1u})
        if (!package_.FindHash(hash)) { error = "Dialog.fng is missing an authored quit widget"; return false; }
    events_.Clear();
    active_ = true;
    accepting_ = false;
    reply_ = 0;
    single_=single;
    rows_=single_?1:2;defaultRow_=single_?0:1;actions_.clear();actionReply_.reset();
    // 0x005A489C: warning kind 3, two rows, Yes / No, default row 1.
    Text(package_, 0x1e2640fau, prompt);
    if(!argument.empty()) {
        std::string formatted=caption;
        for(const std::string_view spec:{"%$d","%s","%d","%u"})
            for(std::size_t at=0;(at=formatted.find(spec,at))!=std::string::npos;at+=argument.size())
                formatted.replace(at,spec.size(),argument);
        std::vector<unsigned short> encoded(formatted.size()+1);
        text.Widen(formatted.c_str(),encoded);
        for(auto& object:package_.Objects())if(object.kind==2&&object.textHash==prompt) {
            object.text.assign(encoded.begin(),std::find(encoded.begin(),encoded.end(),0));
            object.textHash=0;object.flags|=0x00400002u;
        }
    }
    Text(package_, 0xf9363f30u, single_?0x417b2601u:0x70e01038u);
    Text(package_, 0xfb8b67d1u, 0x417b25e4u);
    // RapSheetRaceEventsScreen::ConfirmSelection uses warning kind 1 for
    // the bounty placement prompt, matching the other career departures.
    const bool career=prompt==0xeb694c0cu||prompt==0x77cf03c5u||prompt==0x74317cbcu||prompt==0xa5a8409au||prompt==0xcd195d0bu||prompt==0xbf1dcd38u||prompt==0xb4a40135u||single_;
    Text(package_, 0x42adb44cu, career?0x6fd91524u:0x60249a74u);
    for (auto hash : {0x0d4f4069u, 0xfac88427u})
        if (auto* shape = package_.FindHash(hash)) {
            shape->resourceHash = career?0x6948e2b3u:0x39949433u;
            shape->flags |= 0x02400000u;
        }
    // feDialogScreen::PublishRows retires the third choice for two rows.
    for (auto hash : {0xb8a7c6ceu, 0xfde09072u})
        if (auto* third = package_.FindHash(hash)) third->flags |= 0x02400001u;
    // GarageScreen::ShowNotice / feDialogScreen::PublishRows (one row).
    if(single_)for(auto hash:{kSecond,0xfb8b67d1u})
        if(auto* second=package_.FindHash(hash))second->flags|=0x02400001u;
    events_.Dispatch(package_, {NativePackageRegistry::NameHash("INITIALIZE_SCREEN")});
    // 0x0058F720: fitting uses the localized byte count and prompt font's
    // line-height product, with the original strict 2200 / 4400 thresholds.
    const auto width = math::WithPrecision([&]<class Real> {
        return math::RoundCalculation<Real>(math::Calculation(std::strlen(caption)) * font->font.lineHeight);
    });
    events_.Dispatch(package_, {width < 2200 ? 0x79b0c1c7u : width < 4400 ? 0xa13adcafu : 0x792bc959u});
    Notifications();
    Select(single_?kFirst:kSecond);
    return true;
}

bool NativeQuitDialog::OpenTransmission(NativePackageRegistry& registry,NativeTextResources& text,
        bool manual,std::string& error) {
    // ChallengeSeriesScreen::AskRestartDialog / GarageScreen::AskTransmission:
    // the same kind-three Manual / Auto descriptor, defaulting to the player's
    // current transmission. Cancel is independent of either valid answer.
    if(!OpenConfirmation(registry,text,0x6f5401d1u,error))return false;
    Text(package_,0xf9363f30u,0x317d3005u);
    Text(package_,0xfb8b67d1u,0x8cd532a0u);
    actions_={0x5f5e3886u,0x1a2826e1u};
    defaultRow_=manual?0:1;
    Select(kButtons[defaultRow_]);
    return true;
}

bool NativeQuitDialog::OpenImpound(NativePackageRegistry& registry,NativeTextResources& text,
        bool pay,bool marker,unsigned quote,std::string& error) {
    // PostSlotMessage_7A38A0: marker/pay/cancel, pay/cancel,
    // marker/cancel, or a single unavailable notice. The three-row descriptor
    // defaults to row 1; the two-row descriptor defaults to row 0.
    const unsigned prompt=pay?(marker?0xb715ae8fu:0xcad5722eu):marker?0xed4dd591u:0xe96fa0c5u;
    if(!OpenConfirmation(registry,text,prompt,error,FormatNativeCareerAmount(quote)))return false;
    std::vector<unsigned> labels;
    if(pay&&marker) {
        labels={0xf9c73cc2u,0x4eb9591fu,0x1a294dadu};
        actions_={0xe845bc1cu,0xa0fc39f9u,0x5ee58948u};
    } else if(pay||marker) {
        labels={0x417b2601u,0x1a294dadu};
        actions_={marker?0xe845bc1cu:0xa0fc39f9u,0x5ee58948u};
    } else {
        labels={0x417b2601u};actions_={0x5ee58948u};
    }
    rows_=unsigned(actions_.size());single_=rows_==1;
    defaultRow_=rows_==3?1:0;
    constexpr unsigned captions[]{0xf9363f30u,0xfb8b67d1u,0xfde09072u};
    for(unsigned i=0;i<3;++i) {
        package_.SetTreeVisible(kButtons[i],i<rows_);
        package_.SetTreeVisible(captions[i],i<rows_);
        if(i<rows_)Text(package_,captions[i],labels[i]);
    }
    // PublishPanelShape (58F720): payment choices use the selection panel
    // (kind 3); a single unavailable notice uses the warning panel (kind 1).
    Text(package_,0x42adb44cu,single_?0x6fd91524u:0x60249a74u);
    for(auto hash:{0x0d4f4069u,0xfac88427u})if(auto* shape=package_.FindHash(hash))
        shape->resourceHash=single_?0x6948e2b3u:0x39949433u;
    Select(kButtons[defaultRow_]);
    return true;
}

bool NativeQuitDialog::OpenNotice(NativePackageRegistry& registry,NativeTextResources& text,
        unsigned prompt,std::string& error,bool inGame) {
    // OwnedDialogSession::NormalizePackage selects InGameDialog for mode 6.
    const auto* source=registry.Materialize(inGame?"InGameDialog.fng":"Dialog.fng",error);
    return source && OpenPanel(*source,text,prompt,error,{},true);
}

void NativeQuitDialog::Select(std::uint32_t hash) {
    if (auto* object = package_.FindHash(hash)) events_.SelectAttached(package_, object->guid);
    Notifications();
}

void NativeQuitDialog::Handle(MainMenuEvent event) {
    if (event.message == 0x35f8620bu) {
        // The entry script may reattach a row; restore descriptor's default.
        if (auto* second = package_.FindHash(kButtons[defaultRow_]))
            events_.SelectAttached(package_, second->guid);
    } else if (event.message == kAccept && accepting_) {
        const auto* object = package_.FindGuid(static_cast<std::uint32_t>(event.first));
        if (!object) return;
        const auto selected=std::find(std::begin(kButtons),std::begin(kButtons)+rows_,object->hash);
        if(selected==std::begin(kButtons)+rows_)return;
        if(!actions_.empty())actionReply_=actions_[selected-std::begin(kButtons)];
        else reply_ = !single_&&object->hash == kFirst ? 0xbe34e004u : 0x34dc1bcfu;
        accepting_ = active_ = false;
    }
}

void NativeQuitDialog::Notifications() {
    for (unsigned pass = 0; pass < 32; ++pass) {
        auto batch = events_.TakeNotifications();
        if (batch.empty()) break;
        for (const auto event : batch) Handle(event);
    }
}

void NativeQuitDialog::Input(MainMenuEvent event) {
    if (!active_ || accepting_ || !events_.InputEnabled()) return;
    if (event.message == 0x911ab364u) {
        if(!actions_.empty())actionReply_=0x5ee58948u;
        else reply_ = 0x34dc1bcfu;
        active_ = false;
    } else if (event.message == 0x911c0a4bu || event.message == 0x9120409eu ||
               event.message == 0x72619778u || event.message == 0xb5971bf1u) {
        unsigned selected=rows_-1;
        for(unsigned i=0;i<rows_;++i)if(const auto* row=package_.FindHash(kButtons[i]);
                row&&events_.AttachedGuid()==row->guid)selected=i;
        const bool previous=event.message==0x9120409eu||event.message==0x72619778u;
        if(actions_.empty())selected=(selected+rows_+(previous?-1:1))%rows_;
        else {
            // Dialog.fng's third choice is left of choices zero and one.
            // Left/right stop at the physical ends without replaying focus.
            constexpr unsigned three[]{2,0,1},two[]{0,1};
            const auto order=rows_==3?std::span<const unsigned>(three):
                                     std::span<const unsigned>(two).first(rows_);
            auto at=std::find(order.begin(),order.end(),selected);
            if(at==order.end() || (previous?at==order.begin():at+1==order.end()))return;
            selected=previous?at[-1]:at[1];
        }
        Select(kButtons[selected]);
    } else if (event.message == 0xc98356bau || event.message == kAccept) {
        if (event.first != 0) {
            const auto guid = NativeButtonGuid(package_, static_cast<std::uint32_t>(event.first),
                std::span(kButtons).first(rows_));
            if (!guid) return;
            events_.SelectAttached(package_, guid);
        }
        if (event.message == kAccept) {
            accepting_ = true;
            events_.DispatchInput(package_, {kAccept});
        }
        Notifications();
    }
}

void NativeQuitDialog::Advance(std::int32_t milliseconds) {
    AdvanceSeconds(static_cast<float>(milliseconds)/1000.f);
}
void NativeQuitDialog::AdvanceSeconds(float seconds) {
    if (!active_) return;
    events_.AdvanceSeconds(package_,seconds);
    Notifications();
    UpdateTimedCaption();
}
} // namespace nfs::frontend::native
