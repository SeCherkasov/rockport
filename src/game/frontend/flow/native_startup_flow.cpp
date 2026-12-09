#include "game/frontend/flow/native_startup_flow.h"

#include "game/frontend/packages/native_package_registry.h"
#include "game/save/storage_file_format.h"
#include "game/frontend/engine/native_frontend_storage_flow.h"
#include <cstring>

#include <algorithm>
#include <array>
#include <fstream>
#include <limits>


namespace nfs::frontend::native {
namespace {
constexpr std::uint32_t kInitialize = 0x35f8620bu;
constexpr std::uint32_t kEnterStorage = 0x461a18eeu;
constexpr std::uint32_t kLeaveStorage = 0x8867412du;
constexpr std::uint32_t kMovieFinished = 0xc3960eb9u;
constexpr std::uint32_t kStart = 0x406415e3u;
constexpr std::uint32_t kButton = 0xb5af2461u;

void MarkSubtree(NativePackage& package, NativeObject& object, bool marked) {
    // nodewalk.cpp: MarkSubtree sets bit zero; ClearSubtree preserves a
    // protected object and its children. Both dirty the same FE flags.
    if (!marked && (object.flags & 0x40u)) return;
    object.flags |= 0x2400000u;
    if (marked) object.flags |= 1u;
    else object.flags &= ~1u;
    if (object.kind != 5) return;
    for (const auto child : object.children) {
        if (child < package.Objects().size())
            MarkSubtree(package, package.Objects()[child], marked);
    }
}
}

bool ReadNativeStartupSettings(const std::filesystem::path& executableDirectory,
                               NativeStartupSettings& settings, std::string& error) {
    settings = {};
    error.clear();
    const auto root = executableDirectory / "saves";
    std::error_code filesystemError;
    const bool exists = std::filesystem::exists(root, filesystemError);
    if (filesystemError) {
        error = "cannot query the save directory: " + filesystemError.message();
        return false;
    }
    if (!exists) {
        // Absence is the genuine first-run, empty directory result. The
        // read-only startup never creates a directory or changes saves.
        settings.storageReadable = true;
        return true;
    }
    std::filesystem::directory_iterator iterator(root, filesystemError), end;
    if (filesystemError) {
        error = "cannot scan the save directory: " + filesystemError.message();
        return false;
    }
    for (; iterator != end; iterator.increment(filesystemError)) {
        if (filesystemError) break;
        const auto& entry = *iterator;
        const auto name = entry.path().filename().string();
        if (name == "backups" || !entry.is_directory(filesystemError)) continue;
        const auto file = entry.path() / entry.path().filename();
        const auto bytes = std::filesystem::file_size(file, filesystemError);
        if (filesystemError) { filesystemError.clear(); continue; }
        if (bytes < sizeof(save::SaveFileHeader) ||
            bytes > static_cast<std::uintmax_t>(std::numeric_limits<std::int32_t>::max())) continue;
        std::ifstream stream(file, std::ios::binary);
        save::SaveFileHeader header{};
        if (!stream.read(reinterpret_cast<char*>(&header), sizeof header) ||
            !save::SaveFileHeaderMatches(header, static_cast<std::int32_t>(bytes))) continue;
        if (header.firstBytes < 0 || header.secondBytes < 0 ||
            std::uint64_t(header.firstBytes) + std::uint64_t(header.secondBytes) +
                sizeof header != bytes) continue;
        settings.profiles.push_back({name, file, bytes});
    }
    if (filesystemError) {
        error = "cannot finish the save-directory scan: " + filesystemError.message();
        return false;
    }
    std::sort(settings.profiles.begin(), settings.profiles.end(),
        [](const auto& left, const auto& right) { return left.name < right.name; });
    settings.storageReadable = true;
    return true;
}

void NativeStartupFlow::Begin(bool widescreen) {
    // BootFlowManager normalizes MW_LS_Splash to the existing widescreen
    // splash in both aspect modes. DiscErrorPC is skipped with data present.
    packages_ = {"MC_Bootup.fng", "LS_EAlogo.fng", "LS_PSA.fng",
                 "MW_LS_AttractFMV.fng", "WS_MW_LS_Splash.fng",
                 "MC_Main.fng", "MainMenu.fng"};
    // The existing port uses the shared widescreen splash in either mode.
    (void)widescreen;
    stage_ = 0;
    typedWritten_=0;
    notices_.clear();
    package_ = nullptr;
    canContinue_ = movieSkippable_ = storagePending_ = storageComplete_ = false;
    events_.clear();
    transition_ = {};
}

std::string_view NativeStartupFlow::CurrentPackage() const {
    return packages_[stage_];
}

void NativeStartupFlow::Queue(std::uint32_t message) {
    events_.push_back({message});
}

void NativeStartupFlow::ConfigureSplash() {
    // SplashScreen::ConfigureWidgets (0x005A30A2): keep the established
    // startup prompt policy and operate on the external FNG's objects.
    for (const auto hash : {0x534cc377u, 0x43d41f73u, 0x8c0bd743u, 0x4b98c4b9u})
        if (auto* object = package_->FindHash(hash))
            MarkSubtree(*package_, *object, true);
    for (const auto hash : {0xc6cc55a4u, 0x13cf446du})
        if (auto* object = package_->FindHash(hash))
            MarkSubtree(*package_, *object, false);
    if (auto* object = package_->FindHash(0xc6cc55a4u)) {
        object->textHash = 0xc4df3ff2u;
        object->text.clear();
    }
    // ShowVersion uses BuildIdentity::WriteVersion (0x0064BAD0, retail 1.3).
    if (auto* version = package_->FindHash(0x69ef31d7u)) {
        version->text = u"1.3";
        version->textHash = 0;
        version->flags |= 0x00400002u;
    }
    Queue(NativePackageRegistry::NameHash("CURRENT_GEN_WIDESCREEN"));
}

bool NativeStartupFlow::BindPackage(NativePackage& package, std::string& error) {
    if (NativePackageRegistry::NameHash(package.Name()) !=
        NativePackageRegistry::NameHash(CurrentPackage())) {
        error = "startup package does not match the boot-flow cursor";
        return false;
    }
    error.clear();
    package_ = &package;
    canContinue_ = movieSkippable_ = storageComplete_ = false;
    storagePending_ = stage_ == 0 || stage_ == 5;
    if (stage_ == 4) {typedWritten_=0;ConfigureSplash();}
    // MemoryCardBootScreen::ResetStorageFlow and the common BaseScreen
    // activation both receive the real initialized message from the frame.
    return true;
}

bool NativeStartupFlow::Advance() {
    if (AtMainMenu()) return false;
    ++stage_;
    events_.clear();
    transition_ = {CurrentPackage()};
    package_ = nullptr;
    canContinue_ = movieSkippable_ = storagePending_ = storageComplete_ = false;
    return true;
}

bool NativeStartupFlow::CompleteStorageScan(bool success) {
    if (!package_ || !storagePending_ || !success) return false;
    storagePending_ = false;
    storageComplete_ = true;
    // A completed scan enters the normal MC completion path. It does not
    // declare a profile loaded or change the profile's serialized contents.
    Queue(kEnterStorage);
    return true;
}

unsigned NativeStartupFlow::Text(std::string_view text) {
    if(stage_!=4 || !package_)return 0;
    struct Code {std::string_view text;unsigned action,message;};
    // Retail PC rows at 652F89: group0, persistent1, enabled1.
    constexpr Code codes[]{{"burgerking",3,0x98257537u},{"castrol",4,0x6521e5c2u}};
    unsigned accepted=0;
    for(unsigned char character:text) {
        typed_[typedWritten_&31u]=character;
        ++typedWritten_;
        for(unsigned row=0;row<std::size(codes);++row) {
            const auto& code=codes[row];
            if(typedWritten_<code.text.size())continue;
            const unsigned start=typedWritten_-unsigned(code.text.size());
            bool matches=true;
            for(unsigned i=0;i<code.text.size();++i)
                if(typed_[(start+i)&31u]!=static_cast<unsigned char>(code.text[i])){matches=false;break;}
            if(!matches)continue;
            const bool wasActive=codeActive_[row];
            codeActive_[row]=true;
            typedWritten_=0;
            ++accepted;
            if(!wasActive)HandleMessage({code.message});
        }
    }
    return accepted;
}
bool NativeStartupFlow::EasterEggActive(unsigned action) const {
    return action==3?codeActive_[0]:action==4?codeActive_[1]:false;
}
std::optional<unsigned> NativeStartupFlow::TakeNotice() {
    if(notices_.empty())return {};
    const unsigned prompt=notices_.front();notices_.erase(notices_.begin());return prompt;
}
bool NativeStartupFlow::ApplyProfileCodes(std::span<std::uint8_t> profile,std::string& error) const {
    if(!EasterEggActive(4)||profile.empty())return true;
    if(profile.size()!=NativeProfileImage::SerializedBytes){error="invalid profile for Castrol bonus award";return false;}
    unsigned flags;std::memcpy(&flags,profile.data()+0x401b,sizeof flags);
    if(flags&0x40000u)return true;
    flags|=0x40000u;std::memcpy(profile.data()+0x401b,&flags,sizeof flags);
    if(!NativeProfileImage::Sign(profile)){error="cannot sign Castrol bonus award";return false;}
    return true;
}

bool NativeStartupFlow::HandleMessage(MainMenuEvent event) {
    if (!package_ || AtMainMenu()) return false;
    if (stage_ == 0 || stage_ == 5) {
        if (event.message == kInitialize) {
            Queue(0xc0f2ae7cu); // MemoryCardBootScreen::PublishInitialization.
            return true;
        }
        if ((event.message == kEnterStorage || event.message == kLeaveStorage) &&
            storageComplete_) return Advance();
        return false;
    }
    if (IsMovie()) {
        if (event.message == kMovieFinished) return Advance();
        // A genuine skip follows MovieScreen::Notify's same advance path.
        // The owning frame closes the old player as it switches packages;
        // do not manufacture a decoder-completion event for a skipped movie.
        if ((event.message == kStart || event.message == kButton) && movieSkippable_)
            return Advance();
        return false;
    }
    // SplashScreen::Notify (0x005A32A0) has a separate package-ready gate.
    switch (event.message) {
    case kInitialize:
        canContinue_ = true;
        return true;
    case kStart:
    case kButton:
        return canContinue_ && Advance();
    case 0x98257537u: notices_.push_back(0x53f13fd1u); return true;
    // 5A32A0 calls598A60: this is a localized one-button notice, not an
    // FNG response with the same hash (which would recurse through Notify).
    case 0x6521e5c2u: notices_.push_back(0x6521e5c2u); return true;
    case 0xa6813b08u: Queue(0xa1161aafu); return true;
    default: return false;
    }
}

MainMenuTransition NativeStartupFlow::TakeTransition() {
    const auto result = transition_;
    transition_ = {};
    return result;
}

} // namespace nfs::frontend::native
