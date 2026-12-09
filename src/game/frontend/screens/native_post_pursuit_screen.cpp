#include "game/frontend/screens/native_post_pursuit_screen.h"
#include "game/frontend/engine/native_frontend_storage_flow.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/attrib/images/native_attribute_image.h"
#include "game/render/resources/texture_archive.h"
#include "platform/game_directory.h"
#include "core/hash.h"
#include <algorithm>
#include <bit>
#include <cstring>
#include <fstream>
#include <sstream>

namespace nfs::frontend::native {
namespace {
constexpr unsigned kCarDatabase = 0x10 + 0x59f9 + 4 + 0x20 + 0xf0 + 0x84;
constexpr unsigned kCareerRows = kCarDatabase + 0x8728;
constexpr unsigned kCareerRowBytes = 0x38;
constexpr unsigned kMarkers = 0x4289 + 0x12c4 + 57 * 8;
constexpr unsigned kMarkerCount = 63;
constexpr unsigned kMarkerBytes = 12;
constexpr unsigned kCurrentCash = 0x4015;
constexpr unsigned kCareerFlags = 0x401b;
constexpr unsigned kMarkerTutorialSeen = 0x1000;
constexpr unsigned kGetOutOfJailMarker = 0x11;
constexpr unsigned kStrikeLimit = 2;
constexpr unsigned kStrikes = 3;
constexpr unsigned kImpoundState = 4;
constexpr unsigned kImpoundTimer = 5;
constexpr unsigned kImpoundUnknown = 6;
constexpr unsigned kHeat = 0xc;
constexpr unsigned kBustedCount = 0x16;
constexpr unsigned kOutstandingInfractions = 0x18;
constexpr unsigned kServedInfractions = 0x28;
constexpr unsigned kMarkerButton = 0xb8a7c6cc;
constexpr unsigned kPayButton = 0xb8a7c6cd;
constexpr unsigned kAccept = 0x0c407210;
constexpr unsigned kButtons[]{kMarkerButton, kPayButton};
using Bytes = std::span<const std::uint8_t>;

unsigned Word(Bytes bytes, unsigned offset) {
    unsigned value;
    std::memcpy(&value, bytes.data() + offset, 4);
    return value;
}
unsigned Half(Bytes bytes, unsigned offset) {
    return bytes[offset] | (unsigned(bytes[offset + 1]) << 8);
}
void Store(std::vector<std::uint8_t>& bytes, unsigned offset, unsigned value) {
    for (unsigned i = 0; i < 4; ++i) bytes[offset + i] = value >> (i * 8);
}
void StoreHalf(std::vector<std::uint8_t>& bytes, unsigned offset, unsigned value) {
    bytes[offset] = value;
    bytes[offset + 1] = value >> 8;
}
void SetText(NativePackage& package, unsigned hash, std::string value) {
    auto* root = package.FindHash(hash);
    if (!root) return;
    const auto apply = [&](auto&& self, NativeObject& object) -> void {
        if (object.kind == 2) {
            object.text.assign(value.begin(), value.end());
            object.textHash = 0xffffffffu;
            object.flags = (object.flags & ~2u) | 0x00400000u;
        }
        for (auto child : object.children) self(self, package.Objects()[child]);
    };
    apply(apply, *root);
}
void SelectScript(NativePackage& package, unsigned hash, unsigned script) {
    if (auto* object = package.FindHash(hash)) object->SelectScript(script);
}
}

unsigned NativePostPursuitScreen::MarkerCount() const {
    unsigned count = 0;
    for (unsigned i = 0; i < kMarkerCount; ++i) {
        const auto marker = kMarkers + i * kMarkerBytes;
        if (Word(profile_, marker) == kGetOutOfJailMarker &&
            Word(profile_, marker + 4) == 0 && Word(profile_, marker + 8) == 1) ++count;
    }
    return count;
}
void NativePostPursuitScreen::PublishMarkers() {
    const auto count = MarkerCount();
    for (auto hash : {0x5b875870u, 0xea8aecd9u}) SetText(package_, hash, std::to_string(count));
    if (count == 0) {
        for (auto hash : {0xf9363f30u, 0x6b6973c1u, 0x39f11e5cu})
            SelectScript(package_, hash, 0x00163c76u);
        package_.SetTreeVisible(kMarkerButton, false);
    } else {
        SelectScript(package_, 0x39f11e5cu, 0x6ebbfb68u);
    }
}
void NativePostPursuitScreen::Select(unsigned hash) {
    if (auto* object = package_.FindHash(hash)) events_.SelectAttached(package_, object->guid);
}

bool NativePostPursuitScreen::Open(const std::filesystem::path& root,
        NativePackageRegistry& registry, NativeTextResources& text, render::TextureArchive& textures, Bytes profile,
        unsigned carRecord, unsigned infractions, unsigned language, std::string& error) {
    if (active_ || profile.size() != NativeProfileImage::SerializedBytes) {
        error = "arrest screen requires one complete terminal profile";
        return false;
    }
    // Factory 595E20 is registered against Infractions.fng. PostBusted.fng
    // belongs to the separate factory 5A9660.
    const auto* source = registry.Materialize("Infractions.fng", error);
    if (!source) return false;
    unsigned careerRow = 0;
    for (unsigned i = 0; i < 200; ++i) {
        const auto record = kCarDatabase + i * 20;
        if (Word(profile, record) != carRecord) continue;
        const unsigned careerIndex = profile[record + 17];
        if (careerIndex <= 25) {
            const auto candidate = kCareerRows + careerIndex * kCareerRowBytes;
            if (profile[candidate] != 0xff) careerRow = candidate;
        }
        break;
    }
    if (!careerRow) {
        error = "arrest car has no live career row";
        return false;
    }
    for (auto hash : {kMarkerButton, kPayButton, 0x854af1f4u, 0x1930b057u, 0xbd66334au}) {
        if (source->FindHash(hash)) continue;
        error = "Infractions.fng is missing an authored control";
        return false;
    }
    attrib::NativeAttributeImage attributes;
    if (!attributes.Load(root / "GLOBAL/attributes.bin", "db", error)) return false;
    constexpr const char* offences[]{"speeding", "racing", "reckless_driving", "assault",
        "hit_and_run", "damage", "resisting_arrest", "off_road"};
    unsigned currentCount = 0;
    unsigned outstandingCount = 0;
    unsigned currentFine = 0;
    unsigned totalFine = 0;
    for (unsigned i = 0; i < 8; ++i) {
        unsigned fine = 0;
        const auto* collection = attributes.Find(0x2870de90, nfs::HashString(offences[i]));
        if (collection && attributes.Range(collection->base, 4)) fine = attributes.Word(collection->base);
        const unsigned occurred = (infractions >> i) & 1u;
        const auto count = Half(profile, careerRow + kOutstandingInfractions + i * 2);
        currentCount += occurred;
        outstandingCount += count;
        currentFine += occurred * fine;
        totalFine += count * fine;
    }
    // WeighInfractions581CB0 first tests a WORD sum, before DWORD products.
    if (!(outstandingCount & 0xffff)) totalFine = 0;
    package_ = *source;
    profile_.assign(profile.begin(), profile.end());
    row_ = careerRow;
    infractions_ = infractions & 255;
    total_ = totalFine;
    heldCash_ = Word(profile, kCurrentCash);
    registry_ = &registry;
    text_ = &text;
    selectionFlags_ = 1;
    active_ = true;
    complete_ = false;
    accepting_ = false;
    chosen_ = false;
    initialNotice_ = false;
    seeded_ = (Word(profile_, kCareerFlags) & kMarkerTutorialSeen) == 0;
    if (seeded_ && MarkerCount() == 0) {
        for (unsigned grant = 0; grant < 4; ++grant) {
            for (unsigned i = 0; i < kMarkerCount; ++i) {
                const auto marker = kMarkers + i * kMarkerBytes;
                if (Word(profile_, marker)) continue;
                Store(profile_, marker, kGetOutOfJailMarker);
                Store(profile_, marker + 4, 0);
                Store(profile_, marker + 8, 1);
                break;
            }
        }
    }
    Store(profile_, kCareerFlags, Word(profile_, kCareerFlags) | kMarkerTutorialSeen);
    events_.Clear();
    events_.Dispatch(package_, {NativePackageRegistry::NameHash("INITIALIZE_SCREEN")});
    unsigned ticketKey = 0;
    std::filesystem::path ticketArchive;
    std::ifstream manifest(platform::BundledAssetPath("manifests/post-pursuit-textures.txt"));
    if (!manifest) {
        error = "cannot open post-pursuit-textures.txt";
        return false;
    }
    std::string line;
    while (std::getline(manifest, line)) {
        std::istringstream fields(line);
        std::string kind, name;
        fields >> kind;
        if (kind.empty() || kind[0] == '#') continue;
        if (kind == "archive") {
            if (!(fields >> name)) {
                error = "invalid arrest ticket archive";
                return false;
            }
            ticketArchive = name;
        } else if (kind == "ticket") {
            unsigned locale;
            if (!(fields >> locale >> name)) {
                error = "invalid arrest ticket language";
                return false;
            }
            if (locale == (language < 14 ? language : 0)) ticketKey = NativePackageRegistry::NameHash(name);
        } else {
            error = "unknown arrest ticket manifest entry";
            return false;
        }
    }
    if (!ticketKey || ticketArchive.empty()) {
        error = "arrest ticket manifest has no requested language";
        return false;
    }
    if (!textures.Find(ticketKey) && !textures.LoadMatching(root / ticketArchive, std::span(&ticketKey, 1), error))
        return false;
    if (auto* image = package_.FindHash(0x2347122a)) {
        image->resourceHash = ticketKey;
        // 58CEF0 masks this image before the asynchronous texture request.
        // A missing authored image (BUSTED_CHI in the retail DYNTEX) keeps
        // that mask; the financial screen remains usable.
        if (textures.Find(ticketKey)) image->flags &= ~1u;
        else image->flags |= 1u;
    }
    SetText(package_, 0xbd66334a, FormatNativeCareerAmount(currentFine));
    SetText(package_, 0xb967f64d, std::to_string(currentCount & 65535));
    SetText(package_, 0xa4c79522, FormatNativeCareerAmount(totalFine - currentFine));
    SetText(package_, 0x5344f2a6, std::to_string((outstandingCount & 65535) - (currentCount & 65535)));
    SetText(package_, 0x854af1f4, FormatNativeCareerAmount(totalFine));
    SetText(package_, 0x1930b057, FormatNativeCareerAmount(heldCash_));
    PublishMarkers();
    Select(seeded_ && MarkerCount() ? kMarkerButton : kPayButton);
    return Notifications(error);
}

bool NativePostPursuitScreen::Choose(unsigned hash, std::string& error) {
    if (chosen_ || (hash != kMarkerButton && hash != kPayButton)) return true;
    if (hash == kMarkerButton && !MarkerCount()) return true;
    chosen_ = true;
    accepting_ = false;
    bool strikeLimitReached = false;
    bool insufficientCash = false;
    if (hash == kPayButton) {
        // Notify5A15B0 pays all outstanding fines, then serves their counters.
        Store(profile_, kCurrentCash, total_ > heldCash_ ? 0 : heldCash_ - total_);
        const auto strikes = std::uint8_t(profile_[row_ + kStrikes] + 1);
        profile_[row_ + kStrikes] = strikes;
        profile_[row_ + kImpoundUnknown] = 0;
        strikeLimitReached = int(std::bit_cast<std::int8_t>(strikes)) >= profile_[row_ + kStrikeLimit];
        for (unsigned i = 0; i < 8; ++i) {
            const auto outstanding = row_ + kOutstandingInfractions + i * 2;
            const auto served = row_ + kServedInfractions + i * 2;
            StoreHalf(profile_, served, Half(profile_, served) + Half(profile_, outstanding));
            StoreHalf(profile_, outstanding, 0);
        }
        Store(profile_, row_ + kHeat, 0x3f800000);
        insufficientCash = std::bit_cast<int>(total_) > std::bit_cast<int>(heldCash_);
        selectionFlags_ |= 0x100;
    } else {
        for (unsigned i = 0; i < kMarkerCount; ++i) {
            const auto marker = kMarkers + i * kMarkerBytes;
            if (Word(profile_, marker) != kGetOutOfJailMarker || Word(profile_, marker + 4) ||
                Word(profile_, marker + 8) != 1) continue;
            Store(profile_, marker, 0);
            Store(profile_, marker + 8, 0);
            break;
        }
        // WaiveIncractions56F840 removes this pursuit only, including its bust.
        for (unsigned i = 0; i < 8; ++i) {
            if (!(infractions_ & (1u << i))) continue;
            const auto outstanding = row_ + kOutstandingInfractions + i * 2;
            StoreHalf(profile_, outstanding, Half(profile_, outstanding) - 1);
        }
        StoreHalf(profile_, row_ + kBustedCount, Half(profile_, row_ + kBustedCount) - 1);
        PublishMarkers();
    }
    if (strikeLimitReached || insufficientCash) {
        profile_[row_ + kImpoundState] = strikeLimitReached ? 2 : 3;
        profile_[row_ + kStrikes] = profile_[row_ + kStrikeLimit];
        profile_[row_ + kImpoundTimer] = 5;
        // The native selector also requires its career-category bit.
        selectionFlags_ = 0x201;
        if (!notice_.OpenNotice(*registry_, *text_, strikeLimitReached ? 0x78f0e298 : 0x1ecffa6e, error))
            return false;
    } else {
        complete_ = true;
    }
    if (!NativeProfileImage::Sign(profile_)) {
        error = "cannot sign terminal arrest choice";
        return false;
    }
    return true;
}

bool NativePostPursuitScreen::Notifications(std::string& error) {
    for (unsigned pass = 0; pass < 32; ++pass) {
        const auto batch = events_.TakeNotifications();
        if (batch.empty()) break;
        for (const auto event : batch) {
            if (event.message == 0x35f8620b) {
                Select(seeded_ && MarkerCount() ? kMarkerButton : kPayButton);
                if (seeded_ && !initialNotice_) {
                    initialNotice_ = true;
                    if (!notice_.OpenNotice(*registry_, *text_, 0x9c14b5f1, error)) return false;
                }
            } else if (event.message == kAccept && accepting_) {
                const auto* object = package_.FindGuid(event.first);
                if (object && !Choose(object->hash, error)) return false;
            }
        }
    }
    return true;
}
bool NativePostPursuitScreen::Input(MainMenuEvent event, std::string& error) {
    if (!active_ || complete_) return true;
    if (notice_.Active()) {
        notice_.Input(event);
        return true;
    }
    if (chosen_ || accepting_ || !events_.InputEnabled()) return true;
    if (event.message == 0x9120409e || event.message == 0xb5971bf1 ||
        event.message == 0x911c0a4b || event.message == 0x72619778) {
        if (MarkerCount()) {
            const auto* selected = package_.FindGuid(events_.AttachedGuid());
            Select(selected && selected->hash == kMarkerButton ? kPayButton : kMarkerButton);
        }
        return Notifications(error);
    }
    if (event.message != 0xc98356ba && event.message != kAccept) return true;
    if (event.first) {
        const auto guid = NativeButtonGuid(package_, event.first, kButtons);
        if (!guid) return true;
        const auto* object = package_.FindGuid(guid);
        if (object && object->hash == kMarkerButton && !MarkerCount()) return true;
        events_.SelectAttached(package_, guid);
    }
    if (event.message == kAccept) {
        accepting_ = true;
        events_.DispatchInput(package_, {event.message});
    }
    return Notifications(error);
}
bool NativePostPursuitScreen::Advance(float seconds, std::string& error) {
    if (!active_ || complete_) return true;
    notice_.AdvanceSeconds(seconds);
    if (notice_.TakeAnswer() && chosen_) complete_ = true;
    events_.AdvanceSeconds(package_, seconds);
    return Notifications(error);
}
}
