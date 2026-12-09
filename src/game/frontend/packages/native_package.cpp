#include "game/frontend/packages/native_package.h"
#include "game/math/calculation.h"
#include "game/math/quaternions/quaternion_math.h"
#include "game/math/scalar/integer_conversion.h"

#include <algorithm>
#include <bit>
#include <cstring>
#include <unordered_map>

namespace nfs::math {
void Lerp2WithBias(const float*, const float*, float, const float*, float*);
void MultiplyAddThrough(const float*, const float*, float, const float*, float*);
}

namespace nfs::frontend::native {
namespace {
using Bytes = std::span<const std::uint8_t>;

std::uint32_t Word(Bytes bytes, std::size_t offset = 0) {
    return std::uint32_t(bytes[offset]) | (std::uint32_t(bytes[offset + 1]) << 8) |
           (std::uint32_t(bytes[offset + 2]) << 16) |
           (std::uint32_t(bytes[offset + 3]) << 24);
}
std::uint16_t Half(Bytes bytes, std::size_t offset = 0) {
    return std::uint16_t(bytes[offset]) | (std::uint16_t(bytes[offset + 1]) << 8);
}
std::uint32_t HashUpper(std::string_view text) {
    std::uint32_t hash = 0xffffffffu;
    for (unsigned char c : text) {
        if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
        hash = hash * 33u + c;
    }
    return hash;
}
bool String(Bytes bytes, std::string& out) {
    const auto end = std::find(bytes.begin(), bytes.end(), 0);
    if (end == bytes.end()) return false;
    out.assign(reinterpret_cast<const char*>(bytes.data()), end - bytes.begin());
    return true;
}

struct Chunk { std::uint32_t tag; Bytes bytes; };
bool Chunks(Bytes bytes, std::vector<Chunk>& chunks, bool shortTags,
            std::string& error) {
    const std::size_t header = shortTags ? 4 : 8;
    while (!bytes.empty()) {
        if (bytes.size() < header) { error = "Truncated FNG chunk header"; return false; }
        const std::size_t size = shortTags ? Half(bytes, 2) : Word(bytes, 4);
        if (size > bytes.size() - header) { error = "FNG chunk exceeds container"; return false; }
        chunks.push_back({shortTags ? Half(bytes) : Word(bytes), bytes.subspan(header, size)});
        bytes = bytes.subspan(header + size);
    }
    return true;
}
const Chunk* Find(const std::vector<Chunk>& chunks, std::uint32_t tag) {
    const auto it = std::find_if(chunks.begin(), chunks.end(),
        [tag](const Chunk& c) { return c.tag == tag; });
    return it == chunks.end() ? nullptr : &*it;
}
NativeRecord Record(const Chunk& chunk) {
    return {static_cast<std::uint16_t>(chunk.tag),
            {chunk.bytes.begin(), chunk.bytes.end()}};
}
std::vector<std::uint32_t> Words(Bytes bytes) {
    std::vector<std::uint32_t> words;
    for (std::size_t i = 0; i < bytes.size(); i += 4) words.push_back(Word(bytes, i));
    return words;
}

bool ReadScript(Bytes bytes, NativeObject& object, std::string& error) {
    std::vector<Chunk> records;
    if (!Chunks(bytes, records, true, error)) return false;
    NativeScript* script = nullptr;
    NativeTrack* track = nullptr;
    unsigned output = 0;
    auto need = [&](std::size_t size, const Chunk& record) {
        if (record.bytes.size() >= size) return true;
        error = "Truncated FNG script record";
        return false;
    };
    for (const auto& r : records) {
        if (r.tag == 0x6e53) { // Sn
            object.scripts.emplace_back(); script = &object.scripts.back();
            if (!String(r.bytes, script->name)) { error = "Unterminated script name"; return false; }
            script->hash = HashUpper(script->name); track = nullptr; output = 0;
        } else if (r.tag == 0x4953) { // SI: select inherited script
            if (!need(4, r)) return false;
            const auto hash = Word(r.bytes);
            auto found = std::find_if(object.scripts.begin(), object.scripts.end(),
                [hash](const NativeScript& s) { return s.hash == hash; });
            if (found == object.scripts.end()) { error = "Missing inherited FNG script"; return false; }
            script = &*found; track = nullptr; output = 0;
        } else if (r.tag == 0x6853) { // Sh
            if (!need(16, r)) return false;
            if (!script) { object.scripts.emplace_back(); script = &object.scripts.back(); }
            script->hash = Word(r.bytes); script->length = Word(r.bytes, 4);
            script->flags = Word(r.bytes, 8);
        } else if (script && r.tag == 0x5645) { // EV: message, target kind, time
            if (r.bytes.size() % 12) { error = "Invalid FNG script event table"; return false; }
            script->events.clear();
            for (std::size_t i = 0; i < r.bytes.size(); i += 12)
                script->events.push_back({Word(r.bytes, i), Word(r.bytes, i + 4), Word(r.bytes, i + 8)});
        } else if (script && r.tag == 0x4946) { // FI
            if (!need(8, r)) return false;
            script->tracks.emplace_back(); track = &script->tracks.back();
            track->kind = r.bytes[0]; track->size = r.bytes[1];
            track->interpolation = r.bytes[2]; track->flags = r.bytes[3];
            track->duration = Word(r.bytes, 4) & 0xffffffu;
            track->output = static_cast<std::int8_t>(output);
            output += track->size / 4;
            if (track->size % 4 || track->size > 16) { error = "Invalid FNG track value size"; return false; }
        } else if (script && r.tag == 0x6353) {
            if (!need(4, r)) return false;
            script->nextHash = Word(r.bytes);
        } else if (script && r.tag == 0x6c53) {
            if (!need(4, r)) return false;
            script->length = Word(r.bytes);
        } else if (script && r.tag == 0x6653) {
            if (!need(4, r)) return false;
            script->flags = Word(r.bytes);
        } else if (track && (r.tag == 0x6254 || r.tag == 0x644b)) { // Tb/Kd
            const unsigned stride = track->size + 4u;
            if (r.bytes.empty() || r.bytes.size() % stride) { error = "Invalid FNG track keys"; return false; }
            track->keys.clear();
            for (std::size_t offset = 0; offset < r.bytes.size(); offset += stride) {
                NativeTrackKey key{std::bit_cast<std::int32_t>(Word(r.bytes, offset)),
                    Words(r.bytes.subspan(offset + 4, track->size))};
                // The first Kd entry occupies the embedded base key at +8;
                // only subsequent entries belong to the delta-key list.
                if (offset == 0) track->base = std::move(key);
                else track->keys.push_back(std::move(key));
            }
        } else if (track && (r.tag == 0x6f54 || r.tag == 0x7454 || r.tag == 0x6154)) {
            if (!need(1, r)) return false;
            if (r.tag == 0x6f54) track->output = static_cast<std::int8_t>(r.bytes[0]);
            if (r.tag == 0x7454) track->interpolation = r.bytes[0];
            if (r.tag == 0x6154) track->flags = r.bytes[0];
        }
        if (script) script->records.push_back(Record(r));
    }
    return true;
}
}  // namespace

std::uint32_t NativeObject::WordAt(std::size_t offset, std::uint32_t fallback) const {
    return offset % 4 == 0 && offset / 4 < slots.size() ? slots[offset / 4] : fallback;
}
float NativeObject::FloatAt(std::size_t offset, float fallback) const {
    return std::bit_cast<float>(WordAt(offset, std::bit_cast<std::uint32_t>(fallback)));
}

namespace {
std::int32_t AddTime(std::int32_t a, std::int32_t b) {
    return std::bit_cast<std::int32_t>(std::bit_cast<std::uint32_t>(a) +
                                      std::bit_cast<std::uint32_t>(b));
}
std::int32_t SubTime(std::int32_t a, std::int32_t b) {
    return std::bit_cast<std::int32_t>(std::bit_cast<std::uint32_t>(a) -
                                      std::bit_cast<std::uint32_t>(b));
}
float Fraction(std::int32_t n, std::int32_t d) {
    return static_cast<float>(d) > 1.0e-5f ? static_cast<float>(n) / static_cast<float>(d) : 0;
}
int Length(const NativeTrack& t) {
    return std::bit_cast<std::int32_t>(t.duration << 8) >> 8;
}
void Floats(const std::vector<std::uint32_t>& words, float (&out)[4]) {
    for (std::size_t i = 0; i < words.size() && i < 4; ++i) out[i] = std::bit_cast<float>(words[i]);
}
// 0x005B9D10, using the already ported 5.16 numeric kernels. The base key is
// an additive bias (a quaternion product for kind 5), not an animated endpoint.
void Sample(const NativeTrack& t, int time, std::span<std::uint32_t> output) {
    if (t.base.words.size() != output.size()) return;
    if (t.interpolation == 0) {
        const NativeTrackKey* selected = &t.base;
        if (time >= 0 && time <= Length(t) && !t.keys.empty()) {
            selected = &t.keys.front();
            for (const auto& key : t.keys) {
                if (key.time > time) break;
                selected = &key;
            }
        }
        std::copy(selected->words.begin(), selected->words.end(), output.begin());
        return;
    }
    if (t.interpolation != 1 && t.interpolation != 3) return;
    if (t.keys.empty()) {
        std::copy(t.base.words.begin(), t.base.words.end(), output.begin());
        return;
    }
    const NativeTrackKey* from = nullptr;
    const NativeTrackKey* to = nullptr;
    float fraction = 0;
    const unsigned mode = t.flags & 0x7f;
    if (mode == 0 || mode == 1) {
        auto found = std::lower_bound(t.keys.begin(), t.keys.end(), time,
            [](const NativeTrackKey& key, int at) { return key.time < at; });
        if (found == t.keys.end()) found = t.keys.end() - 1;
        to = &*found;
        if (mode == 1 && to->time < time) {
            from = to; to = &t.keys.front();
            fraction = Fraction(SubTime(time, from->time), AddTime(Length(t), SubTime(to->time, from->time)));
        } else if (mode == 1 && to->time == time) {
            from = to;
        } else if (found == t.keys.begin()) {
            if (mode == 1) {
                from = &t.keys.back();
                const int behind = SubTime(Length(t), from->time);
                fraction = Fraction(AddTime(behind, time), AddTime(behind, to->time));
            } else fraction = 1;
        } else {
            from = &*(found - 1);
            fraction = time >= to->time ? 1 : Fraction(SubTime(time, from->time), SubTime(to->time, from->time));
        }
    }
    if (!to) {
        std::copy(t.base.words.begin(), t.base.words.end(), output.begin()); return;
    }
    if (!from) from = to;
    float base[4]{}, first[4]{}, last[4]{}, made[4]{};
    Floats(t.base.words, base); Floats(from->words, first); Floats(to->words, last);
    const auto& taken = fraction == 0 ? from->words : to->words;
    if (fraction == 0 || fraction == 1) {
        if (t.kind == 5) {
            const float* endpoint = fraction == 0 ? first : last;
            math::PublishQuaternionProduct(endpoint, made, base);
        } else for (std::size_t i = 0; i < output.size(); ++i) {
            if (t.kind == 1 || t.kind == 6) output[i] = t.base.words[i] + taken[i];
            else made[i] = std::bit_cast<float>(taken[i]) + base[i];
        }
    } else if (t.kind == 5) math::SlerpThenTurn_5b54d0(first, last, fraction, base, made);
    else if (t.kind == 3) math::Lerp2WithBias(first, last, fraction, base, made);
    else if (t.kind == 4) math::MultiplyAddThrough(first, last, fraction, base, made);
    else math::WithPrecision([&]<class Real>() {
        for (std::size_t i = 0; i < output.size(); ++i) {
            if (t.kind == 1 || t.kind == 6) {
                const int lo = std::bit_cast<int>(from->words[i]);
                const int delta = SubTime(std::bit_cast<int>(to->words[i]), lo);
                output[i] = static_cast<std::uint32_t>(math::IntegerConversion::ToInt32(
                    static_cast<Real>(delta) * fraction + 0.5)) + t.base.words[i] + from->words[i];
            } else made[i] = ((Real(last[i]) - first[i]) * fraction + first[i]) + base[i];
        }
    });
    if (t.kind != 1 && t.kind != 6)
        for (std::size_t i = 0; i < output.size(); ++i) output[i] = std::bit_cast<std::uint32_t>(made[i]);
}
void SampleScript(NativeObject& object, const NativeScript& script, int time) {
    for (const auto& track : script.tracks) {
        if (track.output < 0) continue;
        if ((track.flags & 0x7f) == 2 && !track.keys.empty() &&
            (track.interpolation == 1 || track.interpolation == 3)) {
            // Original 5B9D71..5B9D94 leaves the near pointer null before
            // the endpoint read. Do not invent a value for that boundary.
            object.animationError = "Unsupported FNG folding track in script " + std::to_string(script.hash);
            continue;
        }
        const auto offset = static_cast<std::size_t>(track.output);
        if (offset + track.size / 4 <= object.slots.size())
            Sample(track, time, std::span(object.slots).subspan(offset, track.size / 4));
    }
}
void CaptureOffsets(NativeObject& object, NativeScript& script) {
    for (auto& track : script.tracks) {
        track.flags &= 0x7f;
        if ((track.interpolation != 3 && track.interpolation != 4) || track.keys.empty() ||
            track.output < 0 || track.base.words.size() != track.size / 4u) continue;
        const auto offset = static_cast<std::size_t>(track.output);
        if (offset + track.size / 4 > object.slots.size()) continue;
        auto& target = track.keys.front().words;
        if (track.kind == 5) {
            float turn[4]{}, current[4]{}, made[4]{};
            Floats(track.base.words, turn);
            for (int i = 0; i < 3; ++i) turn[i] = -turn[i];
            for (int i = 0; i < 4; ++i) current[i] = std::bit_cast<float>(object.slots[offset + i]);
            math::PublishQuaternionProduct(current, made, turn);
            for (int i = 0; i < 4; ++i) target[i] = std::bit_cast<std::uint32_t>(made[i]);
        } else math::WithPrecision([&]<class Real>() {
            for (std::size_t i = 0; i < target.size(); ++i)
                target[i] = track.kind == 1 || track.kind == 6 ? object.slots[offset + i] - track.base.words[i] :
                    std::bit_cast<std::uint32_t>(static_cast<float>(Real(std::bit_cast<float>(object.slots[offset + i])) - std::bit_cast<float>(track.base.words[i])));
        });
    }
}
void IssueEvents(NativeObject& object, const NativeScript& script, int first, int last) {
    if (last < first) return;
    const auto limit = static_cast<std::uint32_t>(last) + (static_cast<std::uint32_t>(last) == script.length);
    for (const auto& event : script.events)
        if (event.position >= static_cast<std::uint32_t>(first) && event.position < limit)
            object.pendingEvents.push_back({object.guid, script.hash, event.message, event.kind});
}
} // namespace

bool NativeObject::SelectScript(std::uint32_t hash, std::int32_t time) {
    const auto found = std::find_if(scripts.begin(), scripts.end(),
        [hash](const NativeScript& s) { return s.hash == hash; });
    if (found == scripts.end()) return false;
    animationError.clear();
    CaptureOffsets(*this, *found);
    currentScriptHash = hash; scriptTime = time;
    SampleScript(*this, *found, time);
    return true;
}

void NativeObject::Advance(std::int32_t elapsed) {
    auto current = std::find_if(scripts.begin(), scripts.end(),
        [this](const NativeScript& s) { return s.hash == currentScriptHash; });
    if (current == scripts.end()) return;
    const int before = scriptTime;
    scriptTime = std::max(0, AddTime(scriptTime, elapsed));
    const int duration = std::bit_cast<std::int32_t>(current->length);
    if (scriptTime >= duration) {
        if (current->nextHash) {
            SampleScript(*this, *current, scriptTime);
            IssueEvents(*this, *current, before, duration);
            const auto next = std::find_if(scripts.begin(), scripts.end(),
                [&](const NativeScript& s) { return s.hash == current->nextHash; });
            if (next != scripts.end()) {
                scriptTime = SubTime(scriptTime, duration);
                currentScriptHash = next->hash;
                CaptureOffsets(*this, *next); current = next;
                IssueEvents(*this, *current, 0, scriptTime);
            }
        } else switch (current->flags & 3u) {
            case 0:
                IssueEvents(*this, *current, before, duration);
                scriptTime = AddTime(duration, 1); break;
            case 1:
                IssueEvents(*this, *current, before, duration);
                scriptTime = duration > 0 ? scriptTime % duration : 0;
                IssueEvents(*this, *current, 0, scriptTime);
                CaptureOffsets(*this, *current); break;
            case 2:
                scriptTime = duration > 0 && duration <= 0x3fffffff ? scriptTime % (duration * 2) : 0; break;
            default: break;
        }
    } else IssueEvents(*this, *current, before, scriptTime);
    SampleScript(*this, *current, scriptTime);
}

bool NativePackage::ReadLibraries(Bytes bytes, std::vector<std::string>& names,
                                  std::string& error) {
    error.clear();
    std::vector<Chunk> outer, chunks;
    if (!Chunks(bytes, outer, false, error)) return false;
    if (outer.size() != 1 || outer[0].tag != 0xe76e4546u) {
        error = "Invalid FNG package root"; return false;
    }
    if (!Chunks(outer[0].bytes, chunks, false, error)) return false;
    std::vector<std::string> result;
    if (const auto* refs = Find(chunks, 0x4c62694cu)) {
        if (refs->bytes.size() < 4 || Word(refs->bytes) > (refs->bytes.size() - 4) / 4) {
            error = "Invalid FNG library names"; return false;
        }
        for (unsigned i = 0; i < Word(refs->bytes); ++i) {
            const auto offset = Word(refs->bytes, 4 + i * 4);
            std::string name;
            if (offset >= refs->bytes.size() || !String(refs->bytes.subspan(offset), name)) {
                error = "Invalid FNG library name offset"; return false;
            }
            result.push_back(std::move(name));
        }
    }
    names = std::move(result);
    return true;
}

bool NativePackage::Read(Bytes bytes, std::string& error,
                         std::span<const NativePackage* const> libraries) {
    error.clear();
    NativePackage result;
    std::vector<Chunk> outer;
    if (!Chunks(bytes, outer, false, error)) return false;
    if (outer.size() != 1 || outer[0].tag != 0xe76e4546u) {
        error = "Invalid FNG package root"; return false;
    }
    std::vector<Chunk> chunks;
    if (!Chunks(outer[0].bytes, chunks, false, error)) return false;
    const Chunk* header = Find(chunks, 0x64486b50u);
    const Chunk* objects = Find(chunks, 0xcc6a624fu);
    if (!header || header->bytes.size() < 24 || Word(header->bytes) < 0x20000u || !objects) {
        error = "Missing FNG package header or objects"; return false;
    }
    if (!String(header->bytes.subspan(24), result.name_)) {
        error = "Unterminated FNG package name"; return false;
    }
    result.hash_ = HashUpper(result.name_);
    if (!ReadLibraries(bytes, result.libraries_, error)) return false;
    if (const auto* messages = Find(chunks, 0x52676b50u)) {
        std::vector<Chunk> rows;
        if (!Chunks(messages->bytes, rows, true, error)) return false;
        for (const auto& row : rows) result.messages_.push_back(Record(row));
    }
    std::vector<NativeLibraryReference> refs;
    if (const auto* lib = Find(chunks, 0x5262694cu)) {
        if (lib->bytes.size() % 12) { error = "Invalid FNG library reference table"; return false; }
        for (std::size_t i = 0; i < lib->bytes.size(); i += 12)
            refs.push_back({Word(lib->bytes, i), Word(lib->bytes, i + 4), Word(lib->bytes, i + 8)});
    }
    std::vector<std::uint32_t> resources;
    if (const auto* res = Find(chunks, 0xcc736552u)) {
        std::vector<Chunk> resourceChunks;
        if (!Chunks(res->bytes, resourceChunks, false, error)) return false;
        if (const auto* rows = Find(resourceChunks, 0x71527352u)) {
            if (rows->bytes.size() < 4 || Word(rows->bytes) > (rows->bytes.size() - 4) / 24) {
                error = "Invalid FNG resource table"; return false;
            }
            const auto* names = Find(resourceChunks, 0x6d4e7352u);
            for (unsigned i = 0; i < Word(rows->bytes); ++i) {
                const auto row = rows->bytes.subspan(4 + i * 24, 24);
                auto hash = Word(row);
                const auto type = Word(row, 8);
                if (type == 1 || type == 2) {
                    // RsRq identifies the authored filename including its suffix.
                    // Texture packs and FNTF styles publish the asset stem.
                    const auto offset = Word(row, 4);
                    std::string name;
                    if (!names || offset >= names->bytes.size() ||
                        !String(names->bytes.subspan(offset), name)) {
                        error = "Invalid FNG resource name"; return false;
                    }
                    const std::string_view filename(name);
                    hash = HashUpper(filename.substr(0, filename.rfind('.')));
                }
                resources.push_back(hash);
            }
        }
    }
    std::vector<Chunk> bodies;
    if (!Chunks(objects->bytes, bodies, false, error)) return false;
    for (const auto& body : bodies) {
        if (body.tag != 0xea624f46u) continue;
        std::vector<Chunk> parts;
        if (!Chunks(body.bytes, parts, false, error)) return false;
        NativeObject object;
        bool built = false;
        for (const auto& part : parts) {
            if (part.tag == 0x70726353u) {
                if (!ReadScript(part.bytes, object, error)) return false;
            } else if (part.tag == 0x5267734du) {
                std::vector<Chunk> messages;
                if (!Chunks(part.bytes, messages, true, error)) return false;
                for (const auto& message : messages) object.messages.push_back(Record(message));
            } else if (part.tag == 0x446a624fu) {
                std::vector<Chunk> records;
                if (!Chunks(part.bytes, records, true, error)) return false;
                for (const auto& r : records) {
                    auto need = [&](std::size_t size) {
                        if (r.bytes.size() >= size) return true;
                        error = "Truncated FNG object record"; return false;
                    };
                    switch (r.tag) {
                    case 0x744f: if (!need(4)) return false; object.kind = Word(r.bytes); built = true; break;
                    case 0x504f: {
                        if (!need(16)) return false;
                        const auto guid = Word(r.bytes), hash = Word(r.bytes, 4), flags = Word(r.bytes, 8);
                        const auto resource = static_cast<std::uint16_t>(Word(r.bytes, 12));
                        if (flags & 0x100000u) {
                            const NativeObject* inherited = nullptr;
                            for (const auto& ref : refs) if (ref.guid == guid) {
                                for (const auto* lib : libraries) if (lib && lib->Hash() == ref.packageHash)
                                    inherited = lib->FindGuid(ref.objectGuid);
                            }
                            if (!inherited) { error = "Missing FNG library object for GUID " + std::to_string(guid); return false; }
                            object = *inherited; object.children.clear(); object.parent = kNoObject; object.parentGuid = 0;
                        }
                        object.guid = guid; object.hash = hash; object.flags |= flags;
                        object.resource = resource;
                        if (resource != 0xffff) {
                            if (resource >= resources.size()) { error = "FNG resource index out of range"; return false; }
                            object.resourceHash = resources[resource];
                        }
                        break;
                    }
                    case 0x4153:
                        if (r.bytes.size() % 4) { error = "Unaligned FNG object slots"; return false; }
                        object.slots = Words(r.bytes); break;
                    case 0x4150: if (!need(4)) return false; object.parentGuid = Word(r.bytes); break;
                    case 0x684f: if (!need(4)) return false; object.hash = Word(r.bytes); break;
                    case 0x6e4f:
                        if (!String(r.bytes, object.name)) { error = "Unterminated FNG object name"; return false; } break;
                    case 0x6649: if (!need(4)) return false; object.imageFlags = Word(r.bytes); break;
                    case 0x4853: if (!need(4)) return false; object.textHash = Word(r.bytes); break;
                    case 0x4c53:
                        if (!String(r.bytes, object.label)) { error = "Unterminated FNG string label"; return false; } break;
                    case 0x6a53: if (!need(4)) return false; object.justification = Word(r.bytes); break;
                    case 0x6c53: if (!need(4)) return false; object.lineAdvance = Word(r.bytes); break;
                    case 0x7753: if (!need(4)) return false; object.width = Word(r.bytes); break;
                    case 0x7453:
                        if (r.bytes.size() % 2) { error = "Unaligned FNG wide string"; return false; }
                        object.text.clear();
                        for (std::size_t i = 0; i < r.bytes.size() && Half(r.bytes, i); i += 2)
                            object.text.push_back(static_cast<char16_t>(Half(r.bytes, i)));
                        break;
                    default: break;
                    }
                    object.records.push_back(Record(r));
                }
            }
        }
        if (built) {
            if (object.kind == 2) object.fontHash = object.resourceHash;
            object.SelectScript(0x001744b3u);
            result.objects_.push_back(std::move(object));
        }
    }
    std::unordered_map<std::uint32_t, std::size_t> indices;
    for (std::size_t i = 0; i < result.objects_.size(); ++i) {
        if (!indices.emplace(result.objects_[i].guid, i).second) { error = "Duplicate FNG object GUID"; return false; }
    }
    for (std::size_t i = 0; i < result.objects_.size(); ++i) {
        auto& object = result.objects_[i];
        if (!object.parentGuid) { result.roots_.push_back(i); continue; }
        const auto parent = indices.find(object.parentGuid);
        if (parent == indices.end() || parent->second >= i) { error = "Missing or forward FNG parent"; return false; }
        object.parent = parent->second;
        result.objects_[parent->second].children.push_back(i);
    }
    *this = std::move(result);
    return true;
}

NativeObject* NativePackage::FindGuid(std::uint32_t guid) {
    for (auto& object : objects_) if (object.guid == guid) return &object;
    return nullptr;
}
const NativeObject* NativePackage::FindGuid(std::uint32_t guid) const {
    for (const auto& object : objects_) if (object.guid == guid) return &object;
    return nullptr;
}
NativeObject* NativePackage::FindHash(std::uint32_t hash) {
    for (auto& object : objects_) if (object.hash == hash) return &object;
    return nullptr;
}
const NativeObject* NativePackage::FindHash(std::uint32_t hash) const {
    for (const auto& object : objects_) if (object.hash == hash) return &object;
    return nullptr;
}
void NativePackage::Advance(std::int32_t elapsed) {
    for (auto& object : objects_) {
        object.Advance(elapsed);
        events_.insert(events_.end(), object.pendingEvents.begin(), object.pendingEvents.end());
        object.pendingEvents.clear();
    }
}
std::vector<NativeScriptSignal> NativePackage::TakeScriptEvents() {
    std::vector<NativeScriptSignal> result;
    result.swap(events_);
    return result;
}
}  // namespace nfs::frontend::native
