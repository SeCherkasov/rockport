#include "game/frontend/screens/native_menu_controls.h"
#include "game/frontend/engine/native_frontend_storage_flow.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/text/native_text_resources.h"
#include "platform/native_frontend_window.h"
#include "game/audio/effects/native_frontend_sound.h"
#include <algorithm>
#include <cstring>
#include <utility>

namespace nfs::frontend::native {
namespace {
constexpr unsigned BindingOffset = 0x10 + 0x59f9 + 4 + 0x20 + 0xf0 + 0x84 +
    0x8cc8 + 1 + 0xbd8 + 11 * 4 + 0x36;
constexpr unsigned BindingBytes = input::native::kDrivingActions * 4 * sizeof(input::Binding);
constexpr unsigned PadOption = 0x10 + 0x59f9 + 4 + 0x20 + 0xf0 + 0x84 - 0x24;
constexpr const char* ActionNames[]{
    "GAME_ACTION_GAS", "GAME_ACTION_BRAKE", "GAME_ACTION_STEERLEFT", "GAME_ACTION_STEERRIGHT",
    "GAME_ACTION_HANDBRAKE", "GAME_ACTION_GAMEBREAKER", "GAME_ACTION_NOS", "GAME_ACTION_SHIFTDOWN",
    "GAME_ACTION_SHIFTUP", "GAME_ACTION_RESET", "HUDACTION_ENGAGE_EVENT", "HUDACTION_PAD_DOWN",
    "HUDACTION_PAD_LEFT", "HUDACTION_PAD_RIGHT", "FE_ACTION_B2", "CAM_ACTION_CHANGE",
    "CAM_ACTION_LOOKBACK", "CAM_ACTION_PULLBACK", "HUDACTION_PAUSEREQUEST"};
unsigned Hash(std::string_view name) { return NativePackageRegistry::NameHash(name); }
unsigned RowHash(std::string_view prefix, unsigned row) { return Hash(std::string(prefix) + std::to_string(row)); }
bool Same(const input::Binding& a, const input::Binding& b) {
    return a.kind == b.kind && a.dik == b.dik && a.object == b.object;
}
void Visible(NativeObject& object, bool visible) {
    object.flags = (object.flags & ~1u) | (visible ? 0u : 1u) | 0x02400000u;
}
}
bool NativeMenuControls::Matches(std::string_view name) {
    return Hash(name) == Hash("Options_PC_Controller.fng") || Hash(name) == Hash("Pause_PC_Controller.fng");
}
bool NativeMenuControls::BindPackage(NativePackage& package, const NativeTextResources& text,
        std::span<const std::uint8_t> profile, bool connected, std::string& error) {
    if (!Matches(package.Name())) { error = "Controls requires its authored PC controller package"; return false; }
    for (unsigned row = 1; row <= 8; ++row)
        for (auto prefix : {"KEY_TEXT_", "KEY_BOX_P", "KEY_TEXT_P", "KEY_BOX_S", "KEY_TEXT_S"})
            if (!package.FindHash(RowHash(prefix, row))) { error = "Controls is missing an authored binding widget"; return false; }
    input::native::DrivingInput loaded;
    if (!loaded.Configure(profile)) { error = "truncated controls profile"; return false; }
    std::vector<std::uint8_t> image(BindingOffset + 4 + BindingBytes);
    loaded.WriteProfileBindings(image);
    std::memcpy(bindings_.data(), image.data() + BindingOffset + 4, BindingBytes);
    loaded.Configure();
    loaded.WriteProfileBindings(image);
    std::memcpy(defaults_.data(), image.data() + BindingOffset + 4, BindingBytes);
    padHash_ = input::native::CurrentPadDevice().nameHash;
    initial_ = snapshot_ = bindings_;
    padOption_ = initialPadOption_ = snapshotPadOption_ = profile.empty() ? 1 : profile[PadOption];
    package_ = &package; text_ = &text; connected_ = connected;
    selected_ = column_ = first_ = 0;
    gamepad_ = capturing_ = closing_ = defaultsPrompt_ = deviceSwitchPrompt_ = gamepadOptions_ = false;
    events_.clear(); transition_ = {};
    Publish(); return true;
}
void NativeMenuControls::Label(unsigned hash, std::string_view value, unsigned language) {
    auto* object = package_->FindHash(hash); if (!object) return;
    std::u16string wide;
    if (language == 0xffffffffu) {
        std::vector<unsigned short> encoded(value.size() * 2 + 1);
        text_->Widen(std::string(value).c_str(), encoded);
        wide.assign(encoded.begin(), std::find(encoded.begin(), encoded.end(), 0));
    }
    object->textHash = language; object->text = std::move(wide);
    object->flags = (object->flags & ~2u) | 0x00400000u;
}
void NativeMenuControls::Publish() {
    if (!package_) return;
    const unsigned lower = gamepad_ ? 2 : 0;
    for (unsigned row = 1; row <= 8; ++row) {
        const unsigned action = first_ + row - 1;
        const bool visible = action <= ActionCount(), selected = action == selected_;
        for (auto prefix : {"KEY_TEXT_", "KEY_BOX_P", "KEY_TEXT_P", "KEY_BOX_S", "KEY_TEXT_S"})
            if (auto* object = package_->FindHash(RowHash(prefix, row))) {
                Visible(*object, visible);
                const bool active = selected && (prefix == std::string_view("KEY_TEXT_") ||
                    (column_ == 0 ? prefix == std::string_view("KEY_BOX_P") : prefix == std::string_view("KEY_BOX_S")));
                object->SelectScript(active ? 0x249db7b7u : 0x7ab5521au);
            }
        if (!visible) continue;
        const bool options = action == ActionCount();
        if (options) Label(RowHash("KEY_TEXT_", row), "Gamepad options");
        else Label(RowHash("KEY_TEXT_", row), {}, Hash(ActionNames[action]));
        Label(RowHash("KEY_TEXT_P", row), options ? "Open" : platform::frontend::BindingName(bindings_[action][lower]));
        Label(RowHash("KEY_TEXT_S", row), options ? "" : platform::frontend::BindingName(bindings_[action][lower + 1]));
    }
    // 06745352 owns the authored POS1..POS8 row outline; 1B6788BE owns the
    // independent POS1/POS2 primary/secondary column state.
    if (auto* cursor = package_->FindHash(0x06745352u))
        cursor->SelectScript(RowHash("POS", selected_ - first_ + 1));
    if (auto* cursor = package_->FindHash(0x1b6788beu)) cursor->SelectScript(RowHash("POS", column_ + 1));
    Label(0x4e11cf90u, gamepad_ ? "Gamepad" : "Keyboard");
    std::string option = text_->Lookup(0x3df9961bu);
    if (const auto position = option.find("%s"); position != std::string::npos)
        option.replace(position, 2, text_->Lookup(padOption_ ? 0x417b2604u : 0x70dfe5c2u));
    Label(0x52cc164au, option);
    if (auto* object = package_->FindHash(0xbf476111u)) Visible(*object, connected_);
    if (auto* object = package_->FindHash(0x9ccf9099u)) Visible(*object, gamepad_);
}
void NativeMenuControls::Update(float) {
    if(!package_||closing_||capturing_)return;
    // The PC controller owner publishes its footer after the package entry
    // timeline; INIT keeps these three independent roots hidden.
    for(auto key:{0xc0a32823u,0xd6463100u,0xa34a74d2u})
        if(auto* object=package_->FindHash(key)) {
            if(object->currentScriptHash!=0x5079c8f8u)object->SelectScript(0x5079c8f8u);
            Visible(*object,true);
        }
}
void NativeMenuControls::Select(unsigned action, unsigned column) {
    if (action > ActionCount() || column > 1) return;
    selected_ = action; column_ = column;
    if (selected_ < first_) first_ = selected_;
    else if (selected_ >= first_ + 8) first_ = selected_ - 7;
    Publish();
}
void NativeMenuControls::BeginCapture() {
    if (selected_ == ActionCount()) { gamepadOptions_ = true; return; }
    capturing_ = true;
    Label(0xb2d837b0u, {}, Hash(ActionNames[selected_]));
    Label(0x3bbe5e51u, platform::frontend::BindingName(bindings_[selected_][(gamepad_ ? 2 : 0) + column_]));
    events_.push_back({0xd707ae8du}); events_.push_back({0x13fd3296u});
}
void NativeMenuControls::EndCapture() {
    if (!capturing_) return;
    capturing_ = false; Publish();
    events_.push_back({0x9b2ba546u}); events_.push_back({0x8cb81f09u});
}
NativeMenuControls::CaptureResult NativeMenuControls::Capture(const input::Binding& value) {
    if (!capturing_) return CaptureResult::Ignored;
    if (value.kind == 1 && value.dik == 1) { EndCapture(); return CaptureResult::Cancelled; }
    if ((!gamepad_ && (value.kind != 1 || value.dik == 0 || value.dik >= 256)) ||
        (gamepad_ && (value.kind < 2 || value.kind > 7 || value.deviceIndex != 0 ||
            (value.kind == 2 ? value.object >= 11 : value.kind == 3 ? value.object >= 4 : value.object >= 3))))
        return CaptureResult::Ignored;
    const unsigned lower = gamepad_ ? 2 : 0, upper = lower + 1;
    auto& own = bindings_[selected_];
    // ActionDevice::AssignBinding: promote a secondary into an empty primary,
    // collapse a duplicate within the row, then release it from other actions.
    if (column_ == 1 && own[lower].kind == 0) own[lower] = value;
    else if (column_ == 1 && Same(own[lower], value)) own[upper] = {};
    else if (column_ == 0 && Same(own[upper], value)) { own[lower] = value; own[upper] = {}; }
    else own[lower + column_] = value;
    for (unsigned action = 0; action < bindings_.size(); ++action) if (action != selected_) {
        auto& row = bindings_[action];
        if (Same(row[lower], value)) { row[lower] = row[upper]; row[upper] = {}; }
        else if (Same(row[upper], value)) row[upper] = {};
    }
    EndCapture(); return CaptureResult::Assigned;
}
void NativeMenuControls::ClearBinding() {
    if (selected_ == ActionCount()) return;
    const unsigned lower = gamepad_ ? 2 : 0;
    auto& row = bindings_[selected_];
    // RollTriple 628560 moves secondary to primary when clearing primary.
    if (column_ == 0) { row[lower] = row[lower + 1]; row[lower + 1] = {}; }
    else row[lower + 1] = {};
    Publish();
}
bool NativeMenuControls::ModeDirty() const {
    if (padOption_ != snapshotPadOption_) return true;
    const unsigned lower = gamepad_ ? 2 : 0;
    for (unsigned action = 0; action < ActionCount(); ++action)
        for (unsigned column = lower; column < lower + 2; ++column)
            if (!Same(bindings_[action][column], snapshot_[action][column])) return true;
    return false;
}
void NativeMenuControls::SwitchDevice() {
    if (!connected_) return;
    gamepad_ = !gamepad_; snapshot_ = bindings_; snapshotPadOption_ = padOption_;
    selected_ = column_ = first_ = 0; Publish();
}
void NativeMenuControls::ConfirmDeviceSwitch(bool keepChanges) {
    deviceSwitchPrompt_ = false;
    if (!keepChanges) {
        padOption_ = snapshotPadOption_;
        const unsigned lower = gamepad_ ? 2 : 0;
        for (unsigned action = 0; action < ActionCount(); ++action)
            for (unsigned column = lower; column < lower + 2; ++column)
                bindings_[action][column] = snapshot_[action][column];
    }
    SwitchDevice();
}
void NativeMenuControls::SetGamepadConnected(bool connected) {
    const auto& device = input::native::CurrentPadDevice();
    const bool changed = padHash_ != device.nameHash;
    if (connected_ == connected && !changed) return;
    if (changed) {
        padHash_ = device.nameHash;
        for (unsigned action = 0; action < bindings_.size(); ++action) {
            const auto* pad = input::PadLayout(device.layout, action);
            for (unsigned column = 2; column < 4; ++column)
                bindings_[action][column] = defaults_[action][column] =
                    initial_[action][column] = snapshot_[action][column] = pad[column - 2];
        }
        EndCapture();
    }
    connected_ = connected;
    if (!connected && gamepad_) { EndCapture(); gamepad_ = false; selected_ = column_ = first_ = 0; snapshot_ = bindings_; snapshotPadOption_ = padOption_; }
    Publish();
}
void NativeMenuControls::RestoreDefaults() {
    defaultsPrompt_ = false;
    padOption_ = 1;
    const unsigned lower = gamepad_ ? 2 : 0;
    for (unsigned action = 0; action < bindings_.size(); ++action)
        for (unsigned column = lower; column < lower + 2; ++column)
            bindings_[action][column] = defaults_[action][column];
    Publish();
}
void NativeMenuControls::Close() {
    if (!closing_) { events_.push_back({0x587c018bu}); closing_ = true; }
}
bool NativeMenuControls::HandleMessage(MainMenuEvent event) {
    if (!package_) return false;
    if (capturing_) {
        if (event.message == 0x911ab364u) EndCapture();
        return true;
    }
    switch (event.message) {
    // Non-wrapping scroller: 5A8CB0/5A8C50 choose code seven at an edge.
    case 0x911c0a4bu:
        if(navigationSound_)navigationSound_->Play(selected_?0:7);
        if (selected_) Select(selected_ - 1, column_); return true;
    case 0x72619778u:
        if(navigationSound_)navigationSound_->Play(selected_<ActionCount()?0:7);
        if (selected_ < ActionCount()) Select(selected_ + 1, column_); return true;
    case 0x9120409eu: Select(selected_, 0); return true;
    case 0xb5971bf1u: Select(selected_, 1); return true;
    case 0x5073ef13u: case 0xd9feec59u:
        if (connected_) { if (ModeDirty()) deviceSwitchPrompt_ = true; else SwitchDevice(); } return true;
    case 0xb850b019u: ConfirmDeviceSwitch(true); return true;
    case 0x06dc9631u: ConfirmDeviceSwitch(false); return true;
    case 0xc519bfc4u: defaultsPrompt_ = true; return true;
    case 0xd05fc3a3u: RestoreDefaults(); return true;
    case 0x36d64627u: if (gamepad_) { padOption_ = !padOption_; Publish(); } return true;
    case 0x2dcc19c8u: case 0xc519bfc3u: ClearBinding(); return true;
    case 0x936a6a7fu: case 0x9803f6e2u: BeginCapture(); return true;
    case 0x911ab364u: Close(); return true;
    case 0xe1fde1d1u: transition_ = {"MainMenu.fng"}; return true;
    case 0xc98356bau: case 0x0c407210u:
        if (event.first) {
            const auto guid = ButtonGuid(event.first);
            auto* object = package_->FindGuid(guid);
            if (!object) return false;
            const bool click = event.message == 0x0c407210u;
            if (click && object->hash == 0xc0a32823u) { Close(); return true; }
            if (click && object->hash == 0xd6463100u) { defaultsPrompt_ = true; return true; }
            if (click && object->hash == 0xa34a74d2u) { ClearBinding(); return true; }
            if (click && object->hash == 0x9ccf9099u) return HandleMessage({0x36d64627u});
            if (click && (object->hash == 0xd1cda594u || object->hash == 0x9345e4a7u))
                return HandleMessage({0x5073ef13u});
            for (unsigned row = 1; row <= 8 && first_ + row - 1 <= ActionCount(); ++row)
                for (unsigned column = 0; column < 2; ++column)
                    if (object->hash == RowHash(column ? "KEY_BOX_S" : "KEY_BOX_P", row)) {
                        Select(first_ + row - 1, column); if (click) BeginCapture(); return true;
                    }
        } else if (event.message == 0x0c407210u) { BeginCapture(); return true; }
        return false;
    default: return false;
    }
}
std::uint32_t NativeMenuControls::ButtonGuid(std::uint32_t hit) const {
    if (!package_) return 0;
    auto* object = package_->FindGuid(hit);
    while (object) {
        for (unsigned hash : {0xc0a32823u, 0xd6463100u, 0xa34a74d2u, 0xd1cda594u, 0x9345e4a7u, 0x9ccf9099u})
            if (object->hash == hash) return object->guid;
        for (unsigned row = 1; row <= 8; ++row)
            for (unsigned column = 0; column < 2; ++column) {
                const auto prefix = column ? "KEY_BOX_S" : "KEY_BOX_P";
                if (object->hash == RowHash(prefix, row) || object->hash == RowHash(column ? "KEY_TEXT_S" : "KEY_TEXT_P", row))
                    if (auto* box = package_->FindHash(RowHash(prefix, row))) return box->guid;
            }
        object = object->parent < package_->Objects().size() ? &package_->Objects()[object->parent] : nullptr;
    }
    return 0;
}
bool NativeMenuControls::Dirty() const {
    if (padOption_ != initialPadOption_) return true;
    for (unsigned action = 0; action < bindings_.size(); ++action)
        for (unsigned column = 0; column < 4; ++column)
            if (!Same(bindings_[action][column], initial_[action][column])) return true;
    return false;
}
bool NativeMenuControls::WriteProfile(std::span<std::uint8_t> profile, std::string& error) const {
    if (profile.size() < BindingOffset + 4 + BindingBytes) { error = "cannot write controls to a truncated profile"; return false; }
    const unsigned padHash = input::native::CurrentPadDevice().nameHash;
    if(profile[PadOption]==padOption_ && !std::memcmp(profile.data()+BindingOffset,&padHash,4) &&
        !std::memcmp(profile.data()+BindingOffset+4,bindings_.data(),BindingBytes))return true;
    std::memcpy(profile.data() + BindingOffset, &padHash, 4);
    profile[PadOption] = padOption_;
    std::memcpy(profile.data() + BindingOffset + 4, bindings_.data(), BindingBytes);
    if(profile.size()==NativeProfileImage::SerializedBytes && !NativeProfileImage::Sign(profile)){error="cannot sign controls profile";return false;}
    return true;
}
bool NativeMenuControls::TakeDefaultsPrompt() { return std::exchange(defaultsPrompt_, false); }
bool NativeMenuControls::TakeDeviceSwitchPrompt() { return std::exchange(deviceSwitchPrompt_, false); }
bool NativeMenuControls::TakeGamepadOptionsRequest() { return std::exchange(gamepadOptions_, false); }
MainMenuTransition NativeMenuControls::TakeTransition() { return std::exchange(transition_, {}); }
}
