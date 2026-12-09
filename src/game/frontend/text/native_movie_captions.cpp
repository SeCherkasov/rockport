#include "game/frontend/text/native_movie_captions.h"
#include "game/frontend/packages/native_package.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/text/native_text_resources.h"

#include "game/frontend/engine/native_frontend_events.h"

#include <array>
#include <bit>
#include <cmath>
#include <fstream>

namespace nfs::frontend::native {

bool NativeMovieCaptions::Open(const std::filesystem::path& file, NativePackage& package, FrontendEvents* tutorialEvents) {
    *this = {};
    std::ifstream input(file, std::ios::binary);
    if (!input) return false;
    // SubTitler::HasTerminator accepts a final 16-bit sentinel without a key.
    std::array<std::uint8_t, 8> row;
    while (input.read(reinterpret_cast<char*>(row.data()), 2)) {
        const auto time = static_cast<std::uint16_t>(row[0] | (unsigned(row[1]) << 8));
        if (time == 0xffff) {
            tutorialEvents_ = tutorialEvents;
            package_ = &package;
            for (auto hash : {0x599b8442u, 0x2e8da933u}) {
                if (auto* field = package.FindHash(hash); field && field->kind == 2) {
                    field->flags |= 2u;
                    field->text.clear();
                    field->SelectScript(NativePackageRegistry::NameHash("SHOWSUBS"));
                }
            }
            return true;
        }
        if (!input.read(reinterpret_cast<char*>(row.data() + 2), 6)) break;
        const auto key = std::uint32_t(row[4]) | (std::uint32_t(row[5]) << 8) |
            (std::uint32_t(row[6]) << 16) | (std::uint32_t(row[7]) << 24);
        cues_.push_back({time, key});
    }
    cues_.clear();
    return false;
}

void NativeMovieCaptions::Update(double playbackSeconds, const NativeTextResources& language) {
    if (!package_ || next_ == cues_.size() || !std::isfinite(playbackSeconds) ||
        cues_[next_].tenths > std::nearbyint(playbackSeconds * 10.0)) return;
    // 0x0054F350 consumes one cue per FE tick. ShowPlainCaption publishes
    // the text key and aligns the background anchor with the text's Y.
    const auto key = cues_[next_++].text;
    if (tutorialEvents_) {
        // SubTitler::Settle (54F350): tutorial records supply a seed for
        // two independently localized lines. The clear record is a broadcast.
        if (key == 0x001a20bau) {
            tutorialEvents_->Dispatch(*package_, {0xdbdf2888u});
            return;
        }
        for (const auto [widget, suffix] : {std::pair{0x599b8442u, 'A'}, std::pair{0x2e8da933u, 'B'}}) {
            auto* field = package_->FindHash(widget);
            if (!field || field->kind != 2) continue;
            field->SelectScript(0x0016a259u);
            const auto line = (key * 33u + '_') * 33u + suffix;
            if (language.LookupExact(line)) {
                field->flags &= ~2u;
                field->text.clear();
                field->textHash = line;
                field->SelectScript(0xbcbf0306u);
            }
        }
        return;
    }
    const char* localized = language.Lookup(key);
    const bool visible = key != 0x001a20bau && localized && *localized;
    auto* field = package_->FindHash(0x599b8442u);
    if (!field || field->kind != 2) return;
    if (visible) {
        field->flags &= ~2u;
        field->textHash = key;
    } else {
        field->flags |= 2u;
        field->text.clear();
    }
    if (auto* anchor = package_->FindHash(0x8bd49bccu); anchor && anchor->slots.size() > 8)
        anchor->slots[8] = visible ? field->WordAt(0x20) : std::bit_cast<unsigned>(6000.0f);
}
}
