#include "game/frontend/screens/native_car_select_screen.h"
#include "game/frontend/screens/native_my_cars_screen.h"
#include "game/attrib/images/native_driving_attributes.h"
#include "game/frontend/screens/native_visual_decal_catalog.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/render/resources/texture_archive.h"
#include <algorithm>
#include <bit>
#include <cstring>
#include <utility>

namespace nfs::frontend::native {
namespace {
unsigned Hash(std::string_view name) { return NativePackageRegistry::NameHash(name); }
void Visible(NativeObject& object, bool visible) {
    object.flags = (object.flags & ~1u) | (visible ? 0u : 1u) | 0x02400000u;
}
void Label(NativePackage& package, unsigned hash, unsigned key, std::u16string value = {}) {
    const auto apply = [&](auto&& self, NativeObject& object) -> void {
        if (object.kind == 2) {
            object.textHash = key; object.text = value;
            object.flags = (object.flags & ~2u) | 0x00400000u;
        }
        for (const auto index : object.children) self(self, package.Objects()[index]);
    };
    if (auto* object = package.FindHash(hash)) apply(apply, *object);
}
void Number(NativePackage& package, unsigned hash, unsigned value) {
    const auto text = std::to_string(value);
    Label(package, hash, 0xffffffffu, {text.begin(), text.end()});
}
}

bool NativeMyCarsScreen::BindPackage(NativePackage& package,
        const NativePlayerCarCatalog& catalog, const render::TextureArchive& textures,
        std::string& error) {
    if (package.Hash() != Hash("MyCarsManager.fng")) {
        error = "custom car browser requires MyCarsManager.fng"; return false;
    }
    for (unsigned i = 1; i <= 10; ++i) {
        const auto* icon = package.FindHash(Hash("CAR_ICON_" + std::to_string(i)));
        if (!icon || icon->kind != 1) {
            error = "MyCarsManager.fng is missing its authored car icons"; return false;
        }
    }
    for (unsigned hash : {0xb271b295u, 0xb05dd708u, 0x6f25a248u, 0xb2037bdcu, 0xc0a32823u})
        if (!package.FindHash(hash)) { error = "MyCarsManager.fng is missing an original widget"; return false; }
    package_ = &package; textures_ = &textures;
    cars_.clear(); events_.clear(); transition_ = {}; selected_ = first_ = 0;
    ready_ = false; leaving_=false; deleteRequested_=false; previewSeconds_ = 0;
    // RebuildCars 7B9740: BothHalves(record, FEPlayerCarDB::CustomCarTag).
    for (const auto& car : catalog.Cars())
        if ((car.flags & 0x000f0000u) && (car.flags & 4u)) cars_.push_back(&car);
    if (cars_.size() < 20 && catalog.HasFreeCustomCarSlot()) cars_.push_back(nullptr);
    for (std::size_t i = 0; i < cars_.size(); ++i)
        if ((cars_[i] && cars_[i]->recordKey==remembered_) || (!cars_[i] && rememberAdd_))selected_=i;
    if (selected_ >= 10) first_ = (selected_ / 5 - 1) * 5;
    PublishSelection(); Publish(); error.clear(); return true;
}

bool NativeMyCarsScreen::BindCustomization(MainMenuScreen& menu,NativePackage& package,unsigned model,
        unsigned category,std::string& error,unsigned physicsKey) {
    std::vector<MainMenuOption> choices;
    unsigned title=0;
    if(package.Name()=="CustomizeMain.fng"){
        if(model!=0x29)choices={{0x6e0ca66cu,0x055dce1au,0x801u},{0x3987d054u,0xbaef8282u,0x802u}};
        choices.push_back({0x3e31ba56u,0xbfa7d7c4u,0x803u});
    } else if(category==0x801u){
        title=0x055dce1au;
        choices={{0x028c24f6u,0x6134c218u,0x101u},
                 {0xbb034ea6u,0x94e73021u,0x102u},
                 {0x0294d2a3u,0xf868eb0bu,0x103u},
                 {0x028f7092u,0x04d4a88du,0x104u},
                 {0x79165861u,0x61e8f83cu,0x105u}};
    } else if(category==0x802u){
        title=0xbaef8282u;
        choices={{0xc15c94e6u,0x9853d9a6u,0x201u},
                 {0x01a29ffau,0x29aa74bau,0x202u},
                 {0x178475e7u,0x6e101aa7u,0x203u},
                 {0x9701bde4u,0x4ce19aa4u,0x204u},
                 {0x06e8e477u,0x05aa9137u,0x205u},
                 {0xbaa23a28u,0x91997ee8u,0x206u}};
        bool supercharged=false;
        if(physicsKey) {
            attrib::NativeDrivingAttributes attributes;
            if(!attributes.Load(std::filesystem::current_path(),physicsKey,error))return false;
            auto levels=attributes.UpgradeLevels();
            if(attributes.MaximumUpgradeLevels()[5]) {
                levels[5]=1;
                if(!attributes.ApplyUpgradeLevels(levels,error))return false;
            }
            const auto& induction=attributes.Record(attrib::ReferenceKey::Induction).bytes;
            const auto number=[&](unsigned at){float value=0;if(at+4<=induction.size())std::memcpy(&value,induction.data()+at,4);return value;};
            // IsInductionOne 7AFAE0 / Classify 672F50 after level-one install.
            supercharged=(number(0x18)>0||number(0)>0)&&number(0xc)>0;
        }
        choices.push_back({supercharged?0x06ef789cu:0x93603dfbu,supercharged?0x05b1255cu:0xbb6812bbu,0x207u});
    } else if(category==0x103u){
        // CustomizeSubScreen::BuildCategory103 (7BC3C0): stock plus ten brands.
        title=0xe032d89eu;
        choices={{0x0f3990b6u,0x60a662f5u,0x701u},
            {0xb0da3de4u,0x56b51a0eu,0x702u},{0xf224a729u,0xf93f2d34u,0x703u},
            {0xf224ab29u,0xf93f3134u,0x704u},{0x0e38de9eu,0x460d1369u,0x705u},
            {0x0ea60b4au,0x467a4015u,0x706u},{0xafc6b9cbu,0x9bb17a11u,0x707u},
            {0x27ebd095u,0xcca3063fu,0x708u},{0x6c2fa9dbu,0xc1bc1a86u,0x709u},
            {0x36c53e8eu,0x213085f9u,0x70au},{0x36c2d130u,0x212e5429u,0x70bu}};
    } else if(category==0x302u){
        // CustomizeSubScreen::BuildCategory302 lists stock and eight vinyl families.
        title=0xda129752u;
        choices={{0x21f3d114u,0x60a662f5u,0x401u},
                 {0xf8148554u,0xd9228fc6u,0x402u},{0x192d84dau,0x1e8d885fu,0x403u},
                 {0xf7352706u,0x1c619fd8u,0x404u},{0x1223cc89u,0x9c1b8935u,0x405u},
                 {0xbc44bbcbu,0x7956f7b0u,0x406u},{0x694ca0cau,0x2d5bff0fu,0x407u},
                 {0x1b3a8dd3u,0x209a9158u,0x408u},{0x1ba508fcu,0xcd057d21u,0x409u}};
    } else if(category==0x305u){
        title=0x955980bcu;
        for(const auto& region:NativeDecalRegions())choices.push_back({region.icon,region.title,region.category});
    } else if(category==0x503u || category==0x504u){
        for(const auto& region:NativeDecalRegions())if(region.category==category)title=region.title;
        for(const auto& location:NativeDecalLocations(category))choices.push_back({location.icon,location.title,location.category});
    } else if(category==0x803u){
        title=0xbfa7d7c4u;
        choices={{0xa3b76154u,0x055da70cu,0x301u},{0x55778e5au,0xbfa52c55u,0x302u}};
        if(model!=0x29)choices.push_back({0xd223f84au,0xe126ff53u,0x303u});
        choices.insert(choices.end(),{{0x3f23165cu,0xd32729a6u,0x304u},{0xda1dae54u,0x955980bcu,0x305u},{0x45a1c644u,0x6857e5acu,0x306u},{0x028f88bcu,0x78980a6bu,0x307u}});
    }
    return menu.BindCatalogue(package,choices,title,error);
}

const NativePlayerCar* NativeMyCarsScreen::SelectedCar() const {
    return ready_ && selected_ < cars_.size() ? cars_[selected_] : nullptr;
}

void NativeMyCarsScreen::Update(float seconds) {
    previewSeconds_ += std::max(seconds, 0.0f);
    // PreviewSelectedRide 7BE490 waits a quarter second after selection.
    if (previewSeconds_ >= 0.25f) ready_ = true;
    Publish();
}

bool NativeMyCarsScreen::CanNavigate(std::uint32_t message) const {
    if(leaving_ || cars_.empty())return false;
    switch(message) {
    case 0x9120409eu:return selected_%5!=0;
    case 0xb5971bf1u:return selected_%5<4 && selected_+1<cars_.size();
    case 0x911c0a4bu:return selected_>=5;
    case 0x72619778u:return selected_+5<cars_.size();
    default:return false;
    }
}

void NativeMyCarsScreen::Select(std::size_t index) {
    if (index >= cars_.size() || index == selected_) return;
    selected_ = index;
    if (selected_ < first_) first_ = selected_ / 5 * 5;
    else if (selected_ >= first_ + 10) first_ = (selected_ / 5 - 1) * 5;
    if(auto* icon=package_->FindHash(Hash("CAR_ICON_"+std::to_string(selected_-first_+1))))
        events_.push_back({0x1b3909aau,icon->guid});
    ready_ = false; previewSeconds_ = 0; PublishSelection(); Publish();
}

void NativeMyCarsScreen::PublishSelection() {
    const auto* car = selected_ < cars_.size() ? cars_[selected_] : nullptr;
    // RefreshBoard 7B9930 and PublishSelection 7B3680 choose the two
    // authored layouts for a saved ride and the final Add New Car slot.
    events_.push_back({car ? 0x06d41cccu : 0x42ea22ddu});
    events_.push_back({car ? 0xa05a328eu : 0x913fa282u});
    Label(*package_, 0xbfa25765u, car ? 0xc9847935u : 0xc2598bd8u);
}

void NativeMyCarsScreen::Publish() {
    if(auto* back=package_->FindHash(0xc0a32823u))Visible(*back,true);
    // The PC footer groups are distinct from the controller legends.
    const auto display=[&](unsigned hash,bool show) {
        package_->SetTreeVisible(hash,show);
    };
    display(0xc0a32823u,true);
    display(0x73dcb662u,true);
    const bool saved=Highlighted()!=nullptr;
    // RefreshBoard 7B9930's 42EA22DD/06D41CCC selects the Add/saved
    // layouts. 4ED1E692 contains the central Add card; 51319794 is the
    // PC Delete control's layout parent, not a controller-only legend.
    for(unsigned hash:{0x4ed1e692u,0x51319794u})
        if(auto* group=package_->FindHash(hash))Visible(*group,true);
    if(auto* group=package_->FindHash(0x4ed1e692u))
        if(group->currentScriptHash==0x0016a259u || group->currentScriptHash==0x033113acu)
            group->SelectScript(0x5079c8f8u);
    if(auto* group=package_->FindHash(0x51319794u)) {
        const unsigned script=saved?0xdc5b7e6eu:0xe54481e5u;
        if(group->currentScriptHash!=script)group->SelectScript(script);
    }
    if(auto* group=package_->FindHash(0x0e19a675u)) {
        const unsigned script=saved?0x0016a259u:0x001ca7c0u;
        if(group->currentScriptHash!=script)group->SelectScript(script);
    }
    // The Showcase parent shares its hash with the performance widgets.
    // Follow this actual button's ancestry instead of FindHash(02DDF58C).
    if(auto* button=package_->FindHash(0x18a4384fu);button && button->parent<package_->Objects().size()) {
        auto& group=package_->Objects()[button->parent];
        const unsigned script=saved?0x001ca7c0u:0x0016a259u;
        if(group.currentScriptHash!=script)group.SelectScript(script);
        Visible(group,saved);
    }
    display(0x18a4384fu,saved);
    display(0x7b055125u,saved);
    display(0x0e19a675u,!saved);
    for(unsigned hash:{0x530bf991u,0x84bcf2b5u,0x1864c91cu})
        display(hash,false);
    for (unsigned i = 0; i < 10; ++i) {
        auto* icon = package_->FindHash(Hash("CAR_ICON_" + std::to_string(i + 1)));
        const bool used = first_ + i < cars_.size();
        Visible(*icon, used);
        if (icon->parent != kNoObject) Visible(package_->Objects()[icon->parent], used);
        if (!used) continue;
        const auto* car = cars_[first_ + i];
        icon->resourceHash = car ? (textures_->Find(car->makerLogo) ? car->makerLogo : Hash("GENERIC_LOGO_128")) : 0x91d3a6bau;
        const auto script=first_ + i == selected_ ? 0x249db7b7u : 0x7ab5521au;
        if(icon->currentScriptHash!=script)icon->SelectScript(script);
    }
    const auto* car = selected_ < cars_.size() ? cars_[selected_] : nullptr;
    rememberAdd_=car==nullptr; if (car) remembered_ = car->recordKey;
    // ArrayScroller::Refresh and GarageCarSelectionScreen::RefreshBoard.
    Label(*package_, 0xb271b295u, car ? car->nameHash : 0x29ae0714u);
    Number(*package_, 0x6f25a248u, cars_.empty() ? 0 : unsigned(selected_ + 1));
    Number(*package_, 0xb2037bdcu, unsigned(cars_.size()));
    if (auto* logo = package_->FindHash(0xb05dd708u)) {
        Visible(*logo, car != nullptr);
        if (car) logo->resourceHash = textures_->Find(car->secondaryLogo) ? car->secondaryLogo : Hash("GENERIC_LOGO_256");
    }
    if (auto* cursor = package_->FindHash(0x06745352u)) {
        Visible(*cursor,!cars_.empty());
        const auto position=Hash("POS"+std::to_string(selected_-first_+1));
        if(cursor->currentScriptHash!=position)cursor->SelectScript(position);
    }
    if (auto* details = package_->FindHash(0x2b3fe027u)) Visible(*details, car != nullptr);
    PublishNativeCarPerformance(*package_,*textures_,car);
}

void NativeMyCarsScreen::BeginLeave() {
    if (!leaving_) { leaving_=true; events_.push_back({0xcb1aa27fu}); }
}

bool NativeMyCarsScreen::HandleMessage(MainMenuEvent event) {
    if (!package_) return false;
    if (leaving_) {
        if (event.message==0xe1fde1d1u) transition_={"MainMenu.fng"};
        return true;
    }
    if (event.message == 0x35f8620bu) { Publish(); return true; }
    if (event.message == 0x911ab364u) { BeginLeave(); return true; }
    if (event.message==0xc519bfbfu && Highlighted()) {transition_={"Showcase.fng"};return true;}
    if (event.message==0xc519bfc4u && Highlighted()) {deleteRequested_=true;return true;}
    const auto guid = ButtonGuid(static_cast<unsigned>(event.first));
    if (guid && (event.message == 0x0c407210u || event.message == 0x7eabca56u)) {
        if (const auto* button = package_->FindGuid(guid); button->hash == 0xc0a32823u) {
            BeginLeave(); return true;
        }
        const unsigned hash=package_->FindGuid(guid)->hash;
        if(hash==0x18a4384fu) {transition_={"Showcase.fng"};return true;}
        if(hash==0x7b055125u) {deleteRequested_=true;return true;}
        if(hash==0x73dcb662u) {transition_={Highlighted()?"CustomizeMain.fng":"Car_Select.fng"};return true;}
        for (unsigned i = 0; i < 10; ++i)
            if (const auto* icon = package_->FindHash(Hash("CAR_ICON_" + std::to_string(i + 1))); icon->guid == guid) {
                Select(first_ + i); return true;
            }
    }
    if (cars_.empty()) return true;
    if(event.message==0x0c407210u && !event.first) {
        transition_={Highlighted()?"CustomizeMain.fng":"Car_Select.fng"};
        return true;
    }
    switch (event.message) {
    case 0x9120409eu: if (selected_ % 5) Select(selected_ - 1); return true;
    case 0xb5971bf1u: if (selected_ % 5 < 4) Select(selected_ + 1); return true;
    case 0x911c0a4bu: if (selected_ >= 5) Select(selected_ - 5); return true;
    case 0x72619778u: Select(selected_ + 5); return true;
    default: return false;
    }
}

std::uint32_t NativeMyCarsScreen::ButtonGuid(std::uint32_t hit) const {
    if (!package_) return 0;
    auto* object = package_->FindGuid(hit);
    while (object) {
        if (object->hash == 0xc0a32823u || object->hash==0x73dcb662u ||
            (Highlighted() && (object->hash==0x18a4384fu || object->hash==0x7b055125u)))return object->guid;
        for (unsigned i = 0; i < 10 && first_ + i < cars_.size(); ++i)
            if (object->hash == Hash("CAR_ICON_" + std::to_string(i + 1))) return object->guid;
        object = object->parent == kNoObject ? nullptr : &package_->Objects()[object->parent];
    }
    return 0;
}

MainMenuTransition NativeMyCarsScreen::TakeTransition() { return std::exchange(transition_, {}); }
}
