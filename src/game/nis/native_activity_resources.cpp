#include "game/nis/native_activity_resources.h"
#include "game/nis/activity_playback.h"
#include "game/string/string.h"
#include <algorithm>
#include <bit>
#include <cstring>

namespace nfs::nis {
namespace {
using ByteSpan = std::span<const std::uint8_t>;
std::uint32_t Word(ByteSpan bytes, std::size_t offset) {
    std::uint32_t value;
    std::memcpy(&value, bytes.data() + offset, sizeof(value));
    return value;
}
bool Fail(std::string& error, const char* message) { error = message; return false; }
template<class Visitor>
bool Visit(ByteSpan bytes, Visitor&& visitor, std::string& error) {
    for (std::size_t cursor = 0; cursor < bytes.size();) {
        if (bytes.size() - cursor < 8) return Fail(error, "truncated NIS chunk header");
        const auto size = Word(bytes, cursor + 4);
        if (size > bytes.size() - cursor - 8) return Fail(error, "truncated NIS chunk payload");
        if (!visitor(Word(bytes, cursor), cursor, bytes.subspan(cursor + 8, size))) return false;
        cursor += 8 + size;
    }
    return true;
}
bool Directory(ByteSpan bundle, ByteSpan& table, std::string& error) {
    // LoaderAnimDirectoryData (4497B0) only opens this directory's children.
    return Visit(bundle, [&](unsigned kind, std::size_t, ByteSpan payload) {
        if (kind != 0x80037050u) return true;
        return Visit(payload, [&](unsigned child, std::size_t, ByteSpan data) {
            if (child == 0x37060u) table = data;
            return true;
        }, error);
    }, error);
}
bool AppendBand(ByteSpan table, unsigned pair, std::vector<std::string>& names,
                std::string& error) {
    // SizeNeeded (447280) / NextActiveStep (44A5D0): low byte is count,
    // next byte is the first 64-byte filename descriptor at table +808.
    const auto first = (pair >> 8) & 255u;
    for (unsigned index = 0; index < (pair & 255u); ++index) {
        const std::size_t offset = 0x808u + std::size_t(first + index) * 64u;
        if (offset > table.size() || table.size() - offset < 64)
            return Fail(error, "NIS filename descriptor outside directory");
        const auto name = table.subspan(offset, 64);
        const auto end = std::find(name.begin(), name.end(), 0);
        if (end == name.end() || end == name.begin()) return Fail(error, "invalid NIS filename descriptor");
        std::string path(name.begin(), end);
        std::replace(path.begin(), path.end(), '\\', '/');
        names.push_back(std::move(path));
    }
    return true;
}
}
bool NativeActivityResources::Load(const std::filesystem::path& root, ByteSpan directoryBundle,
                                   std::string_view sceneName, std::string& error) {
    NativeActivityResources next;
    const std::string name(sceneName);
    next.sceneKey_ = str::Hash(name.c_str());
    ByteSpan table;
    if (!Directory(directoryBundle, table, error)) return false;
    if (table.size() < 4 || Word(table, 0) > (table.size() - 4) / 8)
        return Fail(error, "missing or invalid NIS scene directory");
    bool found = false;
    unsigned bands = 0;
    // Player_Load (44CC90): the first matching key selects both bands.
    for (unsigned i = 0; i < Word(table, 0); ++i) {
        if (Word(table, 4 + std::size_t(i) * 8) != next.sceneKey_) continue;
        bands = Word(table, 8 + std::size_t(i) * 8);
        found = true;
        break;
    }
    if (!found) return Fail(error, "NIS scene is absent from resource directory");
    if (!AppendBand(table, bands, next.names_, error) ||
        !AppendBand(table, bands >> 16, next.names_, error)) return false;
    if (next.names_.empty()) return Fail(error, "NIS scene directory selects no resource files");
    next.files_.resize(next.names_.size());
    bool hasDefinition = false;
    for (std::size_t i = 0; i < next.files_.size(); ++i) {
        auto& bundle = next.files_[i];
        if (!bundle.Read(root / next.names_[i], error)) return false;
        if (!Visit(bundle.Bytes(), [&](unsigned kind, std::size_t offset, ByteSpan payload) {
            if (kind == 0) return true;
            // AnimationBanks::Load and Load_648210 align the data after the
            // bChunk header. Preserve the complete payload for those owners.
            next.chunks_.push_back({i, kind, offset + 8, payload.size()});
            if (kind == 0x80037020u) {
                // AnimationSceneSources::Load/Create (44E530/44E4D0): the
                // 37030 payload is the definition; its runtime pointer words
                // must not be expanded in the serialized image.
                return Visit(payload, [&](unsigned child, std::size_t childOffset, ByteSpan data) {
                    if (child != 0x37030u) return true;
                    if (data.size() < 0x40) return Fail(error, "truncated NIS scene definition");
                    if (Word(data, 0) != next.sceneKey_ || hasDefinition) return true;
                    next.definition_.mode = std::bit_cast<std::int32_t>(Word(data, 0x18));
                    // CAnimScene::Configure reads this exact frame range.
                    next.definition_.firstFrame = std::bit_cast<std::int32_t>(Word(data, 0x28));
                    next.definition_.lastFrame = std::bit_cast<std::int32_t>(Word(data, 0x2c));
                    next.definition_.source = {i, child, offset + 16 + childOffset, data.size()};
                    hasDefinition = true;
                    return true;
                }, error);
            }
            return true;
        }, error)) return false;
    }
    if (!hasDefinition) return Fail(error, "NIS resources contain no matching scene definition");
    *this = std::move(next);
    return true;
}
std::span<const std::uint8_t> NativeActivityResources::Bytes(
    const NativeActivityResourceChunk& chunk) const {
    if (chunk.file >= files_.size()) return {};
    const auto bytes = files_[chunk.file].Bytes();
    if (chunk.offset > bytes.size() || chunk.size > bytes.size() - chunk.offset) return {};
    return bytes.subspan(chunk.offset, chunk.size);
}
bool NativeActivityResources::Update(ActivityPlayback& activity, ActivityStep& step,
                                     std::string& error) const {
    if (files_.empty()) return Fail(error, "NIS resources have not been loaded");
    if (!activity.animation) return Fail(error, "NIS resource has no native ScenePlayback owner");
    if (activity.timer) return Fail(error, "resource NIS requires scene and ICE playback");
    UpdateActivityPlayback(activity, step);
    return true;
}
}
