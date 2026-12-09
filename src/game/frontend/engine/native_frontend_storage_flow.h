#pragma once

#include "game/frontend/engine/native_frontend_events.h"
#include "game/frontend/flow/native_startup_flow.h"
#include <optional>
#include <span>

namespace nfs::audio { class NativeFrontendSound; }

namespace nfs::frontend::native {

class NativeTextResources;
// Storage-operation flags and the destination's FE mode are distinct words.
struct NativeProfileReturn {
    std::string package;
    std::uint32_t requestFlags=0,selectionFlags=0;
    bool accepted=false;
};
// Validated serialized primary UserProfile and its immutable loaded disk
// witness. Coordinates remain i686 file offsets, never process addresses.
struct NativeProfileImage {
    static constexpr std::size_t SerializedBytes=(48+0x825)*19+0x59f9;
    static bool Sign(std::span<std::uint8_t> image);
    static bool BuildSessionImage(const std::filesystem::path&,std::string_view,const NativeTextResources&,bool,
        std::vector<std::uint8_t>&,unsigned&,std::string&);
    bool Create(const std::filesystem::path& root,const std::filesystem::path& saveDirectory,
                const std::string& alias,const NativeTextResources&,std::string& error,bool metric=false);
    std::vector<std::uint8_t> bytes;
    std::string name;
    std::uint32_t version = 0;
    std::filesystem::path sourcePath;
    std::vector<std::uint8_t> sourceContainer;
    bool Read(const std::filesystem::path&, std::uint32_t initialCarChecksum,
              std::string& error);
};

// Native owner for MC_Main's first-run confirmation and alias entry. All
// presentation and response animations come from its external FNG image.
class NativeStorageFlow {
public:
    void SetNavigationSound(audio::NativeFrontendSound* sound) { navigationSound_=sound; }
    bool BindPackage(NativePackage&, const NativeStartupSettings&, std::string& error,
                     const NativeTextResources* text=nullptr);
    bool LoadLocale(const std::filesystem::path& root,const std::filesystem::path& languageFile,
                    std::string& error);
    bool HandleMessage(MainMenuEvent);
    void PublishAttachment(FrontendEvents&);
    // Route physical input here instead of broadcasting it to every button.
    void Input(FrontendEvents&, MainMenuEvent);
    void BeginCreate() { createSelected_=true; }
    void BeginDelete() { deleteSelected_=true; }
    std::filesystem::path TakeDeleteRequest();
    void DeleteCompleted(bool success);
    void Text(std::string_view text);
    std::uint32_t PointerTarget(std::uint32_t hit) const;
    bool Active() const { return package_ != nullptr && !completed_; }
    bool Completed() const { return completed_; }
    bool EditingName() const { return Active() && editing_ && !loading_; }
    std::uint32_t AttachedGuid() const { return attached_; }
    std::span<const MainMenuEvent> PendingEvents() const { return events_; }
    void ClearEvents() { events_.clear(); }
    std::string_view Alias() const { return alias_; }
    std::span<const NativeProfileFile> Profiles() const { return profiles_; }
    std::filesystem::path TakeProfileRequest();
    std::string TakeCreateRequest();
    std::string_view RequestedPackage() const { return requestedPackage_; }
    void ProfileLoaded(bool success);
    // MainMenuTransition keeps its operation packet across MC_Main/MC_List.
    // Acceptance and cancellation finish the pending return exactly once.
    void RequestProfileReturn(std::string_view package,std::uint32_t flags,
                              std::uint32_t selectionFlags,bool returnOnCancel=false);
    std::optional<NativeProfileReturn> TakeProfileReturn();
private:
    void SetVisible(std::uint32_t hash, bool visible);
    void SetText(std::uint32_t objectHash, std::uint32_t languageHash);
    void ShowConfirmation();
    void ShowKeyboard();
    void RefreshList();
    void ShowLoadComplete();
    void ShowDeleteConfirmation();
    void SetLocaleText(std::uint32_t hash,unsigned key,std::u16string_view argument={});
    void Select(FrontendEvents&, std::uint32_t hash);
    NativePackage* package_ = nullptr;
    audio::NativeFrontendSound* navigationSound_=nullptr;
    const NativeTextResources* text_=nullptr;
    std::vector<NativeProfileFile> profiles_;
    std::vector<MainMenuEvent> events_;
    std::string alias_, requestedPackage_, createRequest_;
    std::filesystem::path profileRequest_;
    std::filesystem::path deletePath_,deleteRequest_;
    std::array<std::u16string,15> locale_;
    std::string loadedName_;
    bool loadComplete_=false;
    std::uint32_t attached_ = 0;
    bool completed_ = false, editing_ = false, pendingAccept_ = false;
    bool listing_ = false, listInitialized_=false, createSelected_=false;
    bool loading_ = false, corrupt_ = false;
    bool acceptedProfile_ = false;
    bool deleteSelected_=false,returnOnCancel_=false;
    std::optional<NativeProfileReturn> profileReturn_;
    std::size_t selectedProfile_ = 0;
};
} // namespace nfs::frontend::native
