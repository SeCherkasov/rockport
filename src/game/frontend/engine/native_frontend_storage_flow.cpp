#include "game/frontend/engine/native_frontend_storage_flow.h"
#include "game/audio/effects/native_frontend_sound.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/hash/md5.h"
#include "game/save/storage_file_format.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <utility>

namespace nfs::frontend::native {
namespace {
constexpr std::uint32_t kNo = 0xb8a7c6ccu, kYes = 0xb8a7c6cdu;
constexpr std::uint32_t kAccept = 0x0c407210u;
void Mark(NativePackage& package, NativeObject& object, bool hidden) {
    if (!hidden && (object.flags & 0x40u)) return;
    object.flags |= 0x02400000u;
    object.flags = hidden ? object.flags | 1u : object.flags & ~1u;
    if (object.kind == 5)
        for (auto index : object.children)
            if (index < package.Objects().size()) Mark(package, package.Objects()[index], hidden);
}
std::uint32_t Hash(std::string_view name) { return NativePackageRegistry::NameHash(name); }
std::uint32_t Word(const std::uint8_t* bytes) {
    std::uint32_t word;
    std::memcpy(&word, bytes, sizeof word);
    return word;
}
}

bool NativeProfileImage::Read(const std::filesystem::path& path,
                              std::uint32_t initialCarChecksum, std::string& error) {
    // GetUserProfileSaveSize(0), 57FAA0: (48 + 0x825) * 19 + 0x59f9.
    // The two MC02 streams are the MemoryCard {kind,size} reply and profile.
    constexpr std::size_t kProfileBytes = SerializedBytes;
    constexpr std::size_t kVersion = 0x10 + 0x59f9;
    constexpr std::size_t kFileBytes = sizeof(save::SaveFileHeader) + 8 + kProfileBytes;
    error.clear();
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input || input.tellg() != static_cast<std::streamoff>(kFileBytes)) {
        error = "profile container has an unsupported size or cannot be read";
        return false;
    }
    std::vector<std::uint8_t> file(kFileBytes);
    input.seekg(0);
    if (!input.read(reinterpret_cast<char*>(file.data()), file.size()) ||
        input.peek() != std::char_traits<char>::eof()) {
        error = "profile container changed or was truncated while reading";
        return false;
    }
    save::SaveFileHeader header;
    std::memcpy(&header, file.data(), sizeof header);
    if (!save::SaveFileHeaderMatches(header, file.size()) ||
        header.firstBytes != 8 || header.secondBytes != kProfileBytes) {
        error = "invalid MC02 profile header";
        return false;
    }
    const auto* first = file.data() + sizeof header;
    const auto* profile = first + 8;
    if (save::SaveFileChecksum(first, 8) != header.firstChecksum ||
        save::SaveFileChecksum(profile, kProfileBytes) != header.secondChecksum) {
        error = "invalid MC02 profile stream checksum";
        return false;
    }
    // MemoryCard::CompleteLoadBorrowed 526CA7 and UserProfile::ReadImage.
    if (Word(first) != 0x10du || Word(first + 4) != kProfileBytes) {
        error = "invalid MemoryCard profile kind or size";
        return false;
    }
    hash::Md5 digest{};
    digest.state[0] = 0x67452301u; digest.state[1] = 0xefcdab89u;
    digest.state[2] = 0x98badcfeu; digest.state[3] = 0x10325476u;
    hash::Md5Update(&digest, reinterpret_cast<const char*>(profile + 0x10), kProfileBytes - 0x20);
    const auto* signature = hash::Md5Digest(&digest);
    if (!signature || std::memcmp(signature, profile + kProfileBytes - 0x10, 0x10) != 0) {
        error = "invalid UserProfile signature";
        return false;
    }
    if (initialCarChecksum == 0 || Word(profile + kVersion) != initialCarChecksum) {
        error = initialCarChecksum == 0 ? "initial car database is not initialized" :
            "profile version differs from the initial car database checksum";
        return false;
    }
    const auto* nameStart = reinterpret_cast<const char*>(profile + kVersion + 4);
    const auto* nameEnd = static_cast<const char*>(std::memchr(nameStart, 0, 0x20));
    if (!nameEnd || nameEnd == nameStart) {
        error = "profile alias is empty or unterminated";
        return false;
    }
    NativeProfileImage loaded;
    loaded.bytes.assign(profile, profile + kProfileBytes);
    loaded.name.assign(nameStart, nameEnd);
    loaded.version = initialCarChecksum;
    loaded.sourcePath=std::filesystem::absolute(path);
    loaded.sourceContainer=std::move(file);
    *this = std::move(loaded); // Failure never replaces the current profile.
    return true;
}

void NativeStorageFlow::SetVisible(std::uint32_t hash, bool visible) {
    if (auto* object = package_->FindHash(hash)) Mark(*package_, *object, !visible);
}

void NativeStorageFlow::SetText(std::uint32_t objectHash, std::uint32_t languageHash) {
    // SetObjectTextKey walks group descendants, as the original controller does.
    auto* root = package_->FindHash(objectHash);
    if (!root) return;
    const auto set = [&](auto&& self, NativeObject& object) -> void {
        if (object.kind == 2) {
            object.textHash = languageHash;
            object.text.clear();
            object.flags = (object.flags & ~2u) | 0x00400000u;
        }
        for (auto index : object.children)
            if (index < package_->Objects().size()) self(self, package_->Objects()[index]);
    };
    set(set, *root);
}

bool NativeStorageFlow::BindPackage(NativePackage& package, const NativeStartupSettings& settings,
                                    std::string& error,const NativeTextResources* text) {
    error.clear();
    if(locale_[5].empty()&&!LoadLocale(std::filesystem::current_path(),SelectInstalledLanguage().file,error))return false;
    const bool list = Hash(package.Name()) == Hash("MC_List.fng");
    if (!list && Hash(package.Name()) != Hash("MC_Main.fng")) {
        error = "storage owner requires MC_Main.fng or MC_List.fng";
        return false;
    }
    const bool rejectedProfile = corrupt_;
    package_ = &package;
    text_=text;
    profiles_ = settings.profiles;
    events_.clear();
    completed_ = editing_ = pendingAccept_ = false;
    loading_ = corrupt_ = false;
    acceptedProfile_ = false;
    listing_ = list;
    listInitialized_ = false;
    attached_ = 0;
    requestedPackage_.clear();
    profileRequest_.clear();
    createRequest_.clear();
    if (!list) {
        // MemoryCardDialogScreen::Setup publishes its real localized header
        // and warning resource before any prompt is displayed.
        SetText(0x42adb44cu, 0x774e4f02u);
        for (auto key : {0x0d4f4069u, 0xfac88427u})
            if (auto* object = package_->FindHash(key)) {
                object->resourceHash = 0x6948e2b3u;
                object->flags |= 0x02400000u;
            }
        if(loadComplete_) {acceptedProfile_=true;ShowLoadComplete();return true;}
        if(deleteSelected_) {
            if(deletePath_.empty())requestedPackage_="MC_List.fng";
            else ShowDeleteConfirmation();
            return true;
        }
        if(std::exchange(createSelected_,false)) {ShowConfirmation();ShowKeyboard();return true;}
        if (rejectedProfile) { ProfileLoaded(false); return true; }
        // MemoryCardMainScreen::ChooseOperation (0x00563Fxx), band 0x20:
        // no aliases enters state 2; populated storage opens the file pane.
        if (profiles_.empty()) ShowConfirmation();
        else if (profiles_.size() == 1) { profileRequest_ = profiles_.front().path; loading_ = true; }
        else requestedPackage_ = "MC_List.fng";
        return true;
    }
    if(!deleteSelected_ || selectedProfile_>=profiles_.size())selectedProfile_ = 0;
    // MemcardListScreen::PublishDeviceChoice uses the lower-case list title,
    // rather than the FNG's authored placeholder caption (54FCxx).
    SetText(0x48d4fcaeu,deleteSelected_?0xe85326e2u:0x841c21afu);
    SetText(0x426c7b4du,deleteSelected_?0xe85326e2u:0x841c21afu);
    // FillRecords starts this button group's show response once rows exist.
    if(auto* controls=package_->FindHash(0x47ff4e7cu)) {
        Mark(*package_,*controls,false);
        controls->SelectScript(0x0013c37bu);
    }
    // The PC FNG publishes its Back control directly instead of the older
    // shared button group used by the list controller's optional lookup.
    SetVisible(0xc0a32823u,true);
    if(auto* back=package_->FindHash(0xc0a32823u))back->SelectScript(0x001ca7c0u);
    SetVisible(kYes,true);
    RefreshList();
    SetText(kYes, 0x1a294dadu); // Original SelectFirstRow: cancel file selection.
    return true;
}

void NativeStorageFlow::RefreshList() {
    // UIOptionScroller hides the authored scrollbar while all rows fit.
    for(const auto* suffix:{"_Backing","_Handle","_Arrow_1","_Arrow_2"})
        SetVisible(Hash(std::string("Scrollbar")+suffix),profiles_.size()>8);
    // MemcardListScreen::BuildDisplayRows/FillRecords uses these authored
    // widgets. Discovery data supplies only the filenames; no profile is loaded.
    for (unsigned row = 1; row <= 8; ++row) {
        const auto suffix = std::to_string(row);
        const auto first = selectedProfile_ / 8 * 8;
        const auto profile = first + row - 1;
        const bool used = profile < profiles_.size();
        for (const auto prefix : {"option_name_", "option_data_", "option_mouse_"})
            SetVisible(Hash(std::string(prefix) + suffix), used);
        if (used) {
            if (auto* object = package_->FindHash(Hash("option_name_" + suffix))) {
                object->text.assign(profiles_[profile].name.begin(), profiles_[profile].name.end());
                object->textHash = 0;
                object->flags |= 0x00400002u;
                // Notify 563820 selects the first row only on 35F8620B.
                // Starting SELECT while the package is entering publishes its
                // cursor before the panel and consumes the caption's pulse.
                const auto script=listInitialized_ && profile==selectedProfile_ ? 0x249db7b7u : 0x7ab5521au;
                if(object->currentScriptHash!=script)object->SelectScript(script);
            }
            if (auto* object = package_->FindHash(Hash("option_data_" + suffix))) {
                // The file's serialized description belongs to profile loading.
                object->text.clear(); object->textHash = 0; object->flags |= 2u;
            }
        }
    }
}

void NativeStorageFlow::ShowConfirmation() {
    editing_ = false;
    // MemoryCardDialogScreen::ShowOperationPrompt/ShowConfirmation:
    // state 2, title key, two real captions, third choice hidden, No selected.
    SetText(Hash("message_blurb_shadow"), 0xbe97590fu);
    SetText(0x1e2640fau, 0xbe97590fu);
    SetText(0x426c7b4du, 0xbe97590fu);
    SetText(0xf9363f30u, 0x417b25e4u);
    SetText(0xfb8b67d1u, 0x70e01038u);
    SetVisible(kNo, true); SetVisible(kYes, true); SetVisible(0xb8a7c6ceu, false);
    SetVisible(0xf9363f30u, true); SetVisible(0xfb8b67d1u, true); SetVisible(0xfde09072u, false);
    if (auto* object = package_->FindHash(0x57689fddu)) object->SelectScript(0xde6eff34u);
    if (auto* object = package_->FindHash(kNo)) attached_ = object->guid;
    events_.push_back({0xc0f2ae7cu});
    events_.push_back({Hash("INITIALIZE_SCREEN")});
}

void NativeStorageFlow::Select(FrontendEvents& events, std::uint32_t hash) {
    if (auto* object = package_->FindHash(hash)) {
        events.SelectAttached(*package_, object->guid);
        attached_ = object->guid;
    }
}
void NativeStorageFlow::PublishAttachment(FrontendEvents& events) {
    // ShowOK 543BE0 selects B8A7C6CD before publishing the dialog. Replay
    // that selection after its queued initialization so the real FNG owns
    // the selected caption colour and frame before the first input.
    if(Active()&&loadComplete_&&!pendingAccept_&&attached_&&events.AttachedGuid()!=attached_)
        events.SelectAttached(*package_,attached_);
}

std::uint32_t NativeStorageFlow::PointerTarget(std::uint32_t hit) const {
    if (!Active() || !hit) return 0;
    const auto* object = package_->FindGuid(hit);
    while (object) {
        if (object->hash == kNo || object->hash == kYes) return object->guid;
        if (listing_) {
            if(object->hash==0xc0a32823u)return object->guid;
            for (unsigned i = 1; i <= 8; ++i) {
                const auto suffix = std::to_string(i);
                if (object->hash != Hash("option_name_" + suffix) &&
                    object->hash != Hash("option_data_" + suffix) &&
                    object->hash != Hash("option_mouse_" + suffix)) continue;
                if (const auto* row = package_->FindHash(Hash("option_mouse_" + suffix)))
                    return row->guid;
            }
        }
        if (object->parent >= package_->Objects().size()) break;
        object = &package_->Objects()[object->parent];
    }
    return 0;
}
void NativeStorageFlow::Input(FrontendEvents& events, MainMenuEvent event) {
    if (!Active()) return;
    if (loading_) {
        if (event.message == 0x911ab364u) {
            // No read/create has started until the session consumes these
            // requests. Cancellation must not publish a later acceptance.
            profileRequest_.clear();createRequest_.clear();
            loading_=acceptedProfile_=false;completed_=true;
        }
        return;
    }
    if (listing_) {
        if (event.message == 0x911ab364u || (event.message == kAccept && event.first ==
            (package_->FindHash(kYes) ? package_->FindHash(kYes)->guid : 0)) ||
            (event.message==kAccept&&event.first&&package_->FindGuid(event.first)&&
             package_->FindGuid(event.first)->hash==0xc0a32823u)) {
            completed_ = true;deleteSelected_=false; return;
        }
        if (!profiles_.empty() && (event.message == 0x911c0a4bu || event.message == 0x72619778u)) {
            // MC_List consumes this wrapping-list key before FNG dispatch;
            // mirror SliderRowList::Next/Previous's direct common sound.
            if(navigationSound_)navigationSound_->Play(0);
            if (event.message == 0x911c0a4bu) selectedProfile_ = selectedProfile_ == 0 ? profiles_.size()-1 : selectedProfile_-1;
            else selectedProfile_ = (selectedProfile_+1) % profiles_.size();
            RefreshList();
        }
        if (event.message == 0xc98356bau && event.first != 0) {
            for (unsigned row = 1; row <= 8; ++row)
                if (const auto* object = package_->FindHash(Hash("option_mouse_" + std::to_string(row))))
                    if (object->guid == event.first) {
                        const auto index = selectedProfile_ / 8 * 8 + row - 1;
                        if (index < profiles_.size() && index != selectedProfile_) { selectedProfile_ = index; RefreshList(); }
                    }
        }
        if (event.message == kAccept || event.message == 0x406415e3u)
            if (!profiles_.empty()) {
                if(deleteSelected_) {deletePath_=profiles_[selectedProfile_].path;requestedPackage_="MC_Main.fng";}
                else {
                    // The list consumes Accept before the package can relay
                    // its common confirmation sample to EAXSound (4AE8F0).
                    if (navigationSound_) navigationSound_->Play(4);
                    profileRequest_ = profiles_[selectedProfile_].path;
                    loading_ = true;
                }
            }
        return;
    }
    if(deleteSelected_ && event.message==0x911ab364u) {
        deletePath_.clear();requestedPackage_="MC_List.fng";return;
    }
    if (editing_) {
        if (event.message == 0x911ab364u) { alias_.clear(); ShowConfirmation(); return; }
        if ((event.message == kAccept || event.message == 0x406415e3u) && !alias_.empty()) {
            createRequest_=alias_;
            loading_=true;
            return;
        }
        return;
    }
    if (events.AttachedGuid() == 0) events.SelectAttached(*package_, attached_);
    if (event.message == 0x9120409eu || event.message == 0x911c0a4bu) Select(events, kNo);
    else if (event.message == 0xb5971bf1u || event.message == 0x72619778u) Select(events, kYes);
    else if (event.message == 0xc98356bau) {
        if (auto* object = package_->FindGuid(static_cast<std::uint32_t>(event.first)))
            if (object->hash == kNo || object->hash == kYes) Select(events, object->hash);
    } else if (event.message == kAccept || event.message == 0x406415e3u) {
        pendingAccept_ = true;
        events.DispatchInput(*package_, {kAccept});
    }
}

bool NativeStorageFlow::HandleMessage(MainMenuEvent event) {
    if (!Active()) return false;
    if (listing_) {
        if(event.message==0x35f8620bu && !listInitialized_) {
            listInitialized_=true;
            RefreshList();
            return true;
        }
        return false;
    }
    // Actual button response/animation reports the clicked FE object. Wait
    // for its Request notification; pressing Return alone cannot finish MC.
    if (event.message == kAccept && pendingAccept_) {
        auto* object = package_->FindGuid(static_cast<std::uint32_t>(event.first));
        if (!object) return false;
        pendingAccept_ = false;
        if(deleteSelected_) {
            if(object->hash==kYes) {deleteRequest_=deletePath_;loading_=true;}
            else if(object->hash==kNo) {deletePath_.clear();requestedPackage_="MC_List.fng";}
        }
        else if(loadComplete_ && object->hash==kYes) {loadComplete_=false;completed_=true;}
        else if (corrupt_) completed_ = true;
        else if (object->hash == kYes) ShowKeyboard();
        else if (object->hash == kNo) completed_ = true;
        return true;
    }
    return false;
}

void NativeStorageFlow::ShowKeyboard() {
    editing_ = true;
    alias_.clear();
    // UIMemcardBase::ShowKeyboard (0x00544310).
    SetVisible(0x1e2640fau, false);
    SetVisible(kNo, false); SetVisible(0xf9363f30u, false);
    SetText(0xfb8b67d1u, 0x4f876b6fu);
    if (auto* object = package_->FindHash(0x6042a783u)) object->SelectScript(0x001ca7c0u);
    if (auto* object = package_->FindHash(0x8f095fd5u)) {
        object->text.clear(); object->textHash = 0; object->flags |= 0x00400002u;
    }
}

void NativeStorageFlow::Text(std::string_view text) {
    if (!EditingName()) return;
    for (const unsigned char byte : text) {
        if (byte == '\b') { if (!alias_.empty()) alias_.pop_back(); }
        else if (alias_.size() < 7 && ((byte >= '0' && byte <= '9') ||
                 (byte >= 'A' && byte <= 'Z') || (byte >= 'a' && byte <= 'z'))) alias_.push_back(byte);
    }
    if (auto* object = package_->FindHash(0x8f095fd5u)) {
        object->text.assign(alias_.begin(), alias_.end()); object->textHash = 0; object->flags |= 0x00400002u;
    }
}

std::string NativeStorageFlow::TakeCreateRequest() {return std::exchange(createRequest_,{});}
std::filesystem::path NativeStorageFlow::TakeDeleteRequest() {return std::exchange(deleteRequest_,{});}
void NativeStorageFlow::DeleteCompleted(bool success) {
    loading_=false;deletePath_.clear();
    if(success){deleteSelected_=false;acceptedProfile_=true;completed_=true;}
    else requestedPackage_="MC_List.fng";
}
std::filesystem::path NativeStorageFlow::TakeProfileRequest() {
    if(!profileRequest_.empty())loadedName_=profileRequest_.filename().string();
    return std::exchange(profileRequest_, {});
}
void NativeStorageFlow::ShowLoadComplete() {
    // The PC storage backend's locale text 10 precedes the FE completion
    // notice. It is distinct from MC_BOOTLOAD_SUCCESS's console wording.
    SetLocaleText(0x1e2640fau,10);
    SetLocaleText(Hash("message_blurb_shadow"),10);
    SetVisible(0x1e2640fau,true);
    SetVisible(kNo,false);SetVisible(0xf9363f30u,false);
    SetVisible(kYes,true);SetVisible(0xfb8b67d1u,true);
    SetVisible(0xb8a7c6ceu,false);SetVisible(0xfde09072u,false);
    SetLocaleText(0xfb8b67d1u,5);
    if(auto* button=package_->FindHash(kYes))attached_=button->guid;
    events_.push_back({0xc0f2ae7cu});events_.push_back({Hash("INITIALIZE_SCREEN")});
}
void NativeStorageFlow::ShowDeleteConfirmation() {
    ShowConfirmation();
    const auto alias=deletePath_.filename().string();
    std::u16string wide(alias.begin(),alias.end());
    SetLocaleText(0x1e2640fau,12,wide);
    SetLocaleText(Hash("message_blurb_shadow"),12,wide);
    SetLocaleText(0xf9363f30u,4);
    SetLocaleText(0xfb8b67d1u,3);
}
void NativeStorageFlow::SetLocaleText(std::uint32_t hash,unsigned key,std::u16string_view argument) {
    if(key>=locale_.size())return;
    auto caption=locale_[key];
    if(const auto at=caption.find(u"%1");at!=std::u16string::npos)caption.replace(at,2,argument);
    if(auto* root=package_->FindHash(hash)) {
        const auto set=[&](auto&& self,NativeObject& object)->void {
            if(object.kind==2){object.text=caption;object.textHash=0;object.flags|=0x00400002u;}
            for(auto child:object.children)self(self,package_->Objects()[child]);
        };set(set,*root);
    }
}
bool NativeStorageFlow::LoadLocale(const std::filesystem::path& root,const std::filesystem::path& languageFile,
                                  std::string& error) {
    std::string name=languageFile.stem().string();
    for(auto& c:name)if(c>='a'&&c<='z')c-=32;
    if(name=="CHINESE")name=SelectInstalledLanguage().simplifiedChinese?"SIMPLIFIED_CHINESE":"TRADITIONAL_CHINESE";
    auto path=root/"MEMCARD"/("LOCALE_"+name+".loc");
    if(!std::filesystem::exists(path))path=root/"MEMCARD/LOCALE_ENGLISH.loc";
    std::ifstream input(path,std::ios::binary);
    std::vector<std::uint8_t> bytes(std::istreambuf_iterator<char>(input),{});
    std::vector<std::pair<unsigned,unsigned>> indices;
    std::vector<std::u16string> strings;
    const auto invalid=[&]{error="invalid PC storage locale: "+path.string();return false;};
    if(!input||bytes.size()>0x10000)return invalid();
    for(std::size_t p=0;p<bytes.size();) {
        if(bytes.size()-p<8)return invalid();
        const auto kind=Word(bytes.data()+p),size=Word(bytes.data()+p+4);
        if(size<8||size>bytes.size()-p)return invalid();
        if(kind==0x49434f4cu) { // LOCI: numeric text IDs and string indices.
            if(size<16)return invalid();const auto count=Word(bytes.data()+p+8);
            if(count>(size-16)/4)return invalid();
            for(unsigned i=0;i<count;++i){const auto pair=Word(bytes.data()+p+16+4*i);indices.emplace_back(pair&0xffffu,pair>>16);}
        } else if(kind==0x4c434f4cu) { // LOCL: UTF-16 strings, chunk-relative offsets.
            if(size<16)return invalid();const auto count=Word(bytes.data()+p+12);
            if(count>(size-16)/4)return invalid();
            for(unsigned i=0;i<count;++i) {
                const auto offset=Word(bytes.data()+p+16+4*i);
                if(offset>=size||(offset&1u))return invalid();
                std::u16string value;bool terminated=false;
                for(unsigned at=offset;at+1<size;at+=2){const unsigned unit=bytes[p+at]|unsigned(bytes[p+at+1])<<8;
                    if(!unit){terminated=true;break;}value.push_back(static_cast<char16_t>(unit));}
                if(!terminated)return invalid();strings.push_back(std::move(value));
            }
        }
        p+=size;
    }
    std::array<std::u16string,15> parsed;
    for(const auto [key,index]:indices){if(index>=strings.size())return invalid();if(key<parsed.size())parsed[key]=strings[index];}
    if(parsed[3].empty()||parsed[4].empty()||parsed[5].empty()||parsed[10].empty()||parsed[12].empty())return invalid();
    locale_=std::move(parsed);error.clear();return true;
}
void NativeStorageFlow::ProfileLoaded(bool success) {
    loading_ = false;
    acceptedProfile_ = success;
    if (success) {
        if(editing_)completed_=true;
        else {loadComplete_=true;if(listing_)requestedPackage_="MC_Main.fng";else ShowLoadComplete();}
        return;
    }
    if(editing_) {ShowKeyboard();return;}
    if (listing_) {
        // The error dialog belongs to MC_Main, not the file-list package.
        corrupt_ = true;
        requestedPackage_ = "MC_Main.fng";
        return;
    }
    listing_ = false;
    corrupt_ = true;
    // MemoryCard::RejectLoadedProfile -> F35D144E -> ShowCorruptProfile.
    SetText(0x1e2640fau, 0xc5ec352du);
    SetText(Hash("message_blurb_shadow"), 0xc5ec352du);
    SetText(0xfb8b67d1u, 0x417b2601u);
    SetVisible(kNo, false); SetVisible(0xf9363f30u, false);
    SetVisible(kYes, true); SetVisible(0xfb8b67d1u, true);
    if (auto* object = package_->FindHash(kYes)) attached_ = object->guid;
    events_.push_back({0xc0f2ae7cu});
    events_.push_back({Hash("INITIALIZE_SCREEN")});
}
void NativeStorageFlow::RequestProfileReturn(std::string_view package,std::uint32_t flags,
                                           std::uint32_t selectionFlags,bool returnOnCancel) {
    profileReturn_=NativeProfileReturn{std::string(package),flags,selectionFlags};
    returnOnCancel_=returnOnCancel;
}
std::optional<NativeProfileReturn> NativeStorageFlow::TakeProfileReturn() {
    if(!completed_||!profileReturn_)return std::nullopt;
    auto result=std::move(profileReturn_);
    profileReturn_.reset();
    result->accepted=acceptedProfile_;
    if(!acceptedProfile_&&!returnOnCancel_){result->package="MainMenu.fng";result->selectionFlags=0;}
    // ApplyExitDestination5630DC: bit16 selects the accepted-profile
    // challenge return, and the frontend database receives mode bit1.
    // The complete storage-operation flags remain a separate packet.
    else if(result->requestFlags&0x10000u)result->selectionFlags=2u;
    return result;
}
} // namespace nfs::frontend::native
