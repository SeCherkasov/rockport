#include "game/frontend/screens/native_main_menu_screen.h"

#include "game/frontend/packages/native_package_registry.h"
#include "game/math/curves/curve_search.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/precision_arithmetic.h"

#include <bit>
#include <cstdio>

namespace nfs::frontend::native {
namespace {
constexpr std::uint32_t kAccept = 0x0c407210u;
constexpr std::uint32_t kFinished = 0xe1fde1d1u;
constexpr std::uint32_t kLeave = 0x587c018bu;
constexpr std::uint32_t kChallengeSeriesKey = 0x9a962438u;

void SetObjectText(NativePackage& package, NativeObject& object, std::uint32_t textHash) {
    if (object.kind == 5) {
        for (const auto child : object.children)
            SetObjectText(package, package.Objects()[child], textHash);
    } else if (object.kind == 2) {
        object.textHash = textHash;
        object.text.clear();
        object.flags &= ~2u;
    }
}
void SetText(NativePackage& package, std::uint32_t objectHash, std::uint32_t textHash) {
    if (auto* object = package.FindHash(objectHash)) SetObjectText(package, *object, textHash);
}
void FloatSlot(NativeObject& object, unsigned offset, float value) {
    if (offset / 4 < object.slots.size())
        object.slots[offset / 4] = std::bit_cast<std::uint32_t>(value);
}
void Hide(NativePackage& package, NativeObject& object, bool hidden) {
    if (!hidden && (object.flags & 0x40u) != 0) return;
    object.flags |= 0x2400000u;
    if (hidden) object.flags |= 1u;
    else object.flags &= ~1u;
    if (object.kind == 5)
        for (const auto child : object.children) Hide(package, package.Objects()[child], hidden);
}
}

bool MainMenuScreen::AppendChoice(MainMenuOption choice, std::string& error) {
    // FillWindow (0x00592BC0) inserts two bookends before the catalogue.
    char name[32];
    std::snprintf(name, sizeof name, "option_%zu", options_.size() + 3);
    auto* image = package_->FindHash(NativePackageRegistry::NameHash(name));
    if (image == nullptr || image->kind != 1) {
        error = "main menu is missing its option image: ";
        error += name;
        return false;
    }
    choice.objectGuid = image->guid;
    image->resourceHash = choice.key;
    options_.push_back(choice);
    return true;
}

void MainMenuScreen::ResetCatalogue(NativePackage& package, MainMenuContext context) {
    if (package_ == &package) {
        for (const auto& item : items_)
            if (auto* image = package.FindGuid(item.guid)) {
                FloatSlot(*image, 0x38, item.width);
                FloatSlot(*image, 0x3c, item.height);
            }
    }
    package_ = &package;
    context_ = context;
    options_.clear();
    items_.clear();
    events_.clear();
    selectionBits_ = 0;
    selected_ = 0;
    pending_ = {};
    transition_ = {};
    inputLive_ = false;
    statisticsVisible_ = false;
    completedAction_ = {};
    externalActions_ = false;
    selectionDirty_ = false;
}

bool MainMenuScreen::BindCatalogue(NativePackage& package,
                                 std::span<const MainMenuOption> options,
                                 std::uint32_t title, std::string& error,
                                 std::size_t initialSelection) {
    ResetCatalogue(package, {});
    error.clear();
    externalActions_ = true;
    if (options.empty()) { error = "icon menu catalogue is empty"; return false; }
    for (const auto option : options)
        if (!AppendChoice(option, error)) return false;
    if (!InitializeScroller(error)) return false;
    // CustomizationModeScreen::PublishCaptions (7A2DE0's refresh).
    if (title != 0) {
        SetText(package, 0x03c458c1u, title);
        SetText(package, 0xb5c74226u, title);
    }
    selected_ = initialSelection < options_.size() ? initialSelection : 0;
    offset_.currentValueWord = offset_.targetValueWord =
        std::bit_cast<unsigned>(-items_[selected_ + 2].position);
    inputLive_ = true;
    Refresh();
    Update(0);
    return true;
}

MainMenuEvent MainMenuScreen::TakeCompletedAction() {
    const auto result = completedAction_;
    completedAction_ = {};
    return result;
}

bool MainMenuScreen::BuildOptions(NativePackage& package, MainMenuContext context,
                                  std::string& error) {
    const auto previousSelection = package_ == &package ? selected_ : 0;
    ResetCatalogue(package, context);
    error.clear();

    // MainMenuScreen::BuildCatalogue's original keys, order and item actions.
    // The callback at 0x005289D0 belongs to the relay item (key 0x9A962438).
    const auto add = [&](MainMenuOption option) { return AppendChoice(option, error); };
    if (!context.restricted &&
        !add({0x03704f3du, 0x5815a2b5u, context.storageEnabled ? 0x100u : 1u})) return false;
    if (!add({kChallengeSeriesKey, 0xcc8cb746u, 2u, 0, true}) ||
        !add({0x4e6fbb02u, 0x54020a7au, 4u}) ||
        !add({0xb0c46023u, 0x1afd5be6u, 0x20u})) return false;
    if (!context.restricted) {
        if (context.networkEnabled &&
            (!add({0xd13a2e66u, 0xd6db74deu, 0x40u}) ||
             !add({0x771849a5u, 0x74fb90a8u, 8u}))) return false;
        if (context.storageEnabled && !add({0x6b303856u, 0xbcb18f38u, 0x80u})) return false;
    }
    if (!add({0x3058fe37u, 0x19a8c0afu, 0x10u})) return false;
    if (!InitializeScroller(error)) return false;
    SetText(package, 0xb71b576du, 0xb24aae58u);
    if (auto* object = package.FindHash(NativePackageRegistry::NameHash("NAME_GROUP")))
        Hide(package, *object, !context.signedIn);
    if (auto* object = package.FindHash(NativePackageRegistry::NameHash("GAME STATS GROUP")))
        Hide(package, *object, !context.signedIn || !context.statisticsAvailable);
    inputLive_ = true;
    selected_ = previousSelection < options_.size() ? previousSelection : 0;
    offset_.currentValueWord = offset_.targetValueWord =
        std::bit_cast<unsigned>(-items_[selected_ + 2].position);
    Refresh();
    Update(0);
    return true;
}

bool MainMenuScreen::InitializeScroller(std::string& error) {
    auto* master = package_->FindHash(NativePackageRegistry::NameHash("OPTION_MASTER"));
    if (master == nullptr || master->slots.size() < 16) {
        error = "main menu is missing OPTION_MASTER geometry";
        return false;
    }
    centre_ = master->FloatAt(0x1c);
    cross_ = master->FloatAt(0x20);
    Hide(*package_, *master, true);
    for (unsigned i = 1; i <= 32; ++i) {
        char name[32];
        std::snprintf(name, sizeof name, "option_%u", i);
        if (auto* image = package_->FindHash(NativePackageRegistry::NameHash(name)))
            Hide(*package_, *image, true);
    }
    float position = 0;
    for (std::size_t i = 0; i < options_.size() + 4; ++i) {
        char name[32];
        std::snprintf(name, sizeof name, "option_%zu", i + 1);
        auto* image = package_->FindHash(NativePackageRegistry::NameHash(name));
        if (image == nullptr || image->slots.size() < 16) {
            // RebuildWindow's trailing bookend allocation may fail when the
            // FNG has fewer placeholder images than the maximum catalogue.
            if (i >= options_.size() + 2) continue;
            error = "main menu is missing scroller geometry: ";
            error += name;
            return false;
        }
        const float width = image->FloatAt(0x38);
        const float height = image->FloatAt(0x3c);
        items_.push_back({image->guid, position, width, height});
        position = static_cast<float>((double(position) - 5.0) + width);
        if (i < 2 || i >= options_.size() + 2) image->resourceHash = 0x43b6310fu;
    }
    const auto first = std::bit_cast<unsigned>(-items_[2].position);
    offset_ = {};
    offset_.currentValueWord = first;
    offset_.targetValueWord = first;
    offset_.valueWord = std::bit_cast<unsigned>(0.2f);
    expansion_ = 0;
    expanding_ = true;
    collapsing_ = false;
    return true;
}

void MainMenuScreen::Update(float seconds) {
    if (package_ == nullptr || items_.empty()) return;
    // IconScroller::Update clears the change flag before advancing its items.
    selectionDirty_ = false;
    // IconScroller::AdvanceItem (0x00587B60). The same 350-unit viewport,
    // trapezoid, cubic edge displacement, centre alignment and colour fade
    // are applied to the real FNG SA slots before the renderer reads them.
    math::WithPrecision([&]<class Real>() {
        using Number = math::Calculation;
        const auto round = [](Number v) { return math::RoundCalculation<Real>(v); };
        const auto store = [](Number v) { return math::StoreCalculation32(v); };
        const float offset = std::bit_cast<float>(unsigned(offset_.currentValueWord));
        for (const auto& item : items_) {
            auto* image = package_->FindGuid(item.guid);
            if (image == nullptr) continue;
            const float target = store(round(round(Number(offset) + item.position) + centre_));
            const float progress = store(math::TrapezoidWindow(target, centre_, 350.0f, item.width));
            const Number remain = round(Number(1) - progress);
            const Number step = round(round(round(remain * remain) * remain) * item.width);
            const float position = store(target < centre_ ? round(step + target) : round(Number(target) - step));
            Hide(*package_, *image, position < centre_ - 175.0f || position > centre_ + 175.0f);
            float mix = progress;
            if (expanding_ || collapsing_)
                mix = store(round(round(Number(expansion_) / 11.0f) * progress));
            const float height = store(round(Number(mix) * item.height));
            const float width = store(round(Number(mix) * item.width));
            FloatSlot(*image, 0x1c, position);
            FloatSlot(*image, 0x20, cross_);
            FloatSlot(*image, 0x38, width);
            FloatSlot(*image, 0x3c, height);
            // Source and target RGB are white, while alpha fades 0 -> 255.
            if (image->slots.size() >= 4) {
                image->slots[0] = image->slots[1] = image->slots[2] = 255;
                image->slots[3] = static_cast<unsigned>(255.0f * mix) & 0xffu;
            }
        }
    });
    if (expanding_) {
        expansion_ += 1;
        if (expansion_ >= 11) { expansion_ = 11; expanding_ = false; }
    } else if (collapsing_) {
        expansion_ -= 1;
        if (expansion_ <= 0) expansion_ = 0;
    }
    math::Advance_6519e0(&offset_, seconds, 0, 0);
}

void MainMenuScreen::Queue(std::uint32_t message, std::uintptr_t first) {
    events_.push_back({message, first});
}

bool MainMenuScreen::Select(std::size_t index) {
    if (!inputLive_ || index >= options_.size() || index == selected_) return false;
    selected_ = index;
    selectionDirty_ = true;
    // IconPanel::SetSelection (573330) attaches the newly selected FE image.
    Queue(0x1b3909aau,options_[index].objectGuid);
    const auto target = std::bit_cast<unsigned>(-items_[index + 2].position);
    offset_.targetValueWord = target;
    if (std::bit_cast<float>(target) != std::bit_cast<float>(unsigned(offset_.currentValueWord)))
        offset_.phase = 2;
    Refresh();
    return true;
}

void MainMenuScreen::Refresh() {
    if (options_.empty()) return;
    const auto& selected = options_[selected_];
    for (std::size_t i = 0; i < options_.size(); ++i)
        if (auto* image = package_->FindGuid(options_[i].objectGuid)) {
            if (i == selected_) image->flags &= ~0x4000000u;
            else image->flags |= 0x4000000u;
        }
    // The two label objects read the item's primary payload. The description
    // reads its secondary payload, which is null for this catalogue.
    SetText(*package_, 0x5e7b09c9u, selected.help);
    SetText(*package_, 0x0dfb7a2eu, selected.help);
    if (selected_ == 0) Queue(0xd7118934u);
    if (selected_ + 1 == options_.size()) Queue(0xb9b17747u);
    if (auto* object = package_->FindHash(0x9c7d33ffu))
        object->SelectScript(0x0016a259u);
}

void MainMenuScreen::ApplyAction(MainMenuOption& option, MainMenuEvent event) {
    if (event.message != kAccept) return;
    if (option.key == kChallengeSeriesKey) {
        // Challenge_React (0x005289D0) asks the profile owner before writing
        // the mode bit; its second accept is relayed back through the menu.
        if (!context_.signedIn && context_.storageEnabled) {
            transition_ = {"ChallengeSeries.fng", 0x10063u, true};
            return;
        }
        option.relayPress = false;
    }
    selectionBits_ |= option.selectionBits;
}

void MainMenuScreen::ReturnDestination() {
    if (pending_.message != kAccept) return;
    if ((selectionBits_ & (1u | 0x100u | 4u | 0x10u)) != 0)
        transition_ = {"MainMenu_Sub.fng"};
    else if ((selectionBits_ & 0x80u) != 0)
        transition_ = {"MC_ProfileManager.fng"};
    else if ((selectionBits_ & 2u) != 0)
        transition_ = {"ChallengeSeries.fng"};
    else if ((selectionBits_ & 0x40u) != 0)
        transition_ = {"UI_PC_LAN_ServerSelect.fng"};
    else if ((selectionBits_ & 8u) != 0)
        Queue(0xd05fc3a3u);
    else if ((selectionBits_ & 0x20u) != 0)
        transition_ = {"MyCarsManager.fng"};
}

bool MainMenuScreen::HandleMessage(MainMenuEvent event) {
    if (package_ == nullptr || options_.empty()) return false;
    switch (event.message) {
    case 0x9120409eu: // IconScrollerMenu is horizontal, non-wrapping.
        return selected_ > 0 && Select(selected_ - 1);
    case 0xb5971bf1u:
        return Select(selected_ + 1);
    case 0x911c0a4bu: // Vertical navigation is ignored by this scroller.
    case 0x72619778u:
        return false;
    case 0xc98356bau: // Mouse selection arrives with the real FE image guid.
        for (std::size_t i = 0; i < options_.size(); ++i)
            if (options_[i].objectGuid == event.first) return Select(i);
        return false;
    case kAccept: {
        if (!inputLive_) return false;
        auto& selected = options_[selected_];
        if (selected.disabled) return false;
        if (event.first != 0 && event.first != selected.objectGuid) return false;
        event.first = selected.objectGuid;
        if (selected.relayPress) {
            ApplyAction(selected, event);
            if (transition_.profileRequired) return true;
        }
        pending_ = event;
        inputLive_ = false;
        expanding_ = false;
        collapsing_ = true;
        Queue(kLeave);
        return true;
    }
    case kFinished:
        if (inputLive_ || pending_.message == 0) return false;
        if (externalActions_) completedAction_ = pending_;
        else {
            ApplyAction(options_[selected_], pending_);
            ReturnDestination();
        }
        pending_ = {};
        return true;
    case 0x911ab364u:
        if (!externalActions_ || !inputLive_) return false;
        // 587D30 remembers Back without queuing Accept's leave message.
        // The caller also sends this input through the authored FNG handlers.
        pending_ = event;
        inputLive_ = false;
        // IconScroller's leave callback (566F90) restarts the collapse from
        // the full extent; FE scripts animate the surrounding chrome.
        expansion_ = 11;
        expanding_ = false;
        collapsing_ = true;
        return true;
    case 0x84378befu:
        // IconScrollerMenu::Notify restores its selection bookkeeping here.
        // The leave script emits this before its later E1FDE1D1 completion;
        // it must preserve both the accepted message and the input gate.
        Refresh();
        return true;
    case 0xc519bfc4u:
        if (!context_.signedIn || !context_.statisticsAvailable) return false;
        statisticsVisible_ = !statisticsVisible_;
        Queue(NativePackageRegistry::NameHash(
            statisticsVisible_ ? "GAMESTATS_APPEAR" : "GAMESTATS_LEAVE"));
        return true;
    case 0x34dc1bcfu:
        transition_ = {"MainMenu.fng"};
        return true;
    default:
        return false;
    }
}

MainMenuTransition MainMenuScreen::TakeTransition() {
    const auto result = transition_;
    transition_ = {};
    return result;
}

} // namespace nfs::frontend::native
