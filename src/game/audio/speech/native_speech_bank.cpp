#include "game/audio/speech/native_speech_bank.h"
#include <algorithm>
#include <cstring>
#include <fstream>

namespace nfs::audio {
namespace {
struct View {
    const std::vector<unsigned char>& b;
    bool Range(std::size_t p, std::size_t n) const {
        return p <= b.size() && n <= b.size() - p;
    }
    unsigned H(std::size_t p) const {
        return b[p] | unsigned(b[p + 1]) << 8;
    }
    unsigned W(std::size_t p) const {
        return H(p) | H(p + 2) << 16;
    }
};
bool Read(const std::filesystem::path& path, std::vector<unsigned char>& out,
          std::string& error) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        error = "cannot open speech bank: " + path.string();
        return false;
    }
    out.assign(std::istreambuf_iterator<char>(input), {});
    return true;
}
}

bool NativeSpeechBank::Load(const std::filesystem::path& root, std::string_view bank,
                            std::string& error) {
    NativeSpeechBank next;
    next.root_ = root;
    next.bank_ = bank;
    const std::string path(bank);
    if (!Read(root / (path + ".csi"), next.csi_, error) ||
        !Read(root / (path + ".evt"), next.evt_, error) ||
        !Read(root / (path + ".idx"), next.idx_, error)) {
        return false;
    }
    const View c{next.csi_}, e{next.evt_}, i{next.idx_};
    if (!c.Range(0, 40) || std::memcmp(c.b.data(), "MOIR", 4) ||
        !c.Range(40, std::size_t(c.H(10)) * 12u) ||
        !e.Range(0, 24) || !e.Range(24, std::size_t(e.H(16)) * 2u) ||
        !e.Range(e.W(4), std::size_t(e.H(16)) * 32u) ||
        !i.Range(0, 88) || !i.Range(88, std::size_t(i.W(84)) * 16u)) {
        error = "invalid speech bank directory";
        return false;
    }
    *this = std::move(next);
    error.clear();
    return true;
}

bool NativeSpeechBank::Prepare(std::string_view event, std::span<const unsigned> masks,
        const Draw& draw, Request& out, std::string& error) {
    const auto fail = [&](const char* text) {
        error = text;
        return false;
    };
    if (!draw) {
        return fail("speech bank has no audio draw owner");
    }
    const View c{csi_}, e{evt_}, b{idx_};
    unsigned tag = 0;
    for (unsigned n = 0; n < c.H(10); ++n) {
        const std::size_t p = 40 + std::size_t(n) * 12u;
        const unsigned name = c.W(p + 4);
        if (c.Range(name, event.size() + 1) &&
            !std::memcmp(c.b.data() + name, event.data(), event.size()) &&
            c.b[name + event.size()] == 0) {
            tag = c.H(p + 8);
        }
    }
    if (!tag) {
        return fail("speech event is absent from CSI exports");
    }
    unsigned record = 0;
    for (unsigned n = 0; n < e.H(16); ++n) {
        if (e.W(std::size_t(e.W(4)) + std::size_t(n) * 32u + 4) ==
            (tag << 16 | c.H(16))) {
            record = e.H(24 + n * 2u) * 4u;
        }
    }
    if (!record || !e.Range(record, 14)) {
        return fail("speech event has no EVT record");
    }
    const unsigned shape = record + e.H(record + 12) * 4u;
    if (!e.Range(shape, 8)) {
        return fail("truncated speech shape");
    }
    const unsigned slots = e.b[shape + 2] >> 2;
    // Report's six independent slots use this exact native833C45 path.
    if (slots > 12 || (e.b[shape + 2] & 3u) != 0 || e.b[shape + 3] != 0 ||
        !e.Range(shape + 8, slots)) {
        return fail("unsupported constrained speech shape");
    }
    Request next;
    next.id = e.H(record);
    for (unsigned slot = 0; slot < slots; ++slot) {
        const unsigned group = shape + e.b[shape + 8 + slot] * 4u;
        if (!e.Range(group, 8)) {
            return fail("truncated speech slot");
        }
        const unsigned key = e.H(group), terms = e.b[group + 4];
        if ((e.b[group + 2] != 0 && e.b[group + 2] != 1) ||
            e.b[group + 3] > 1 || terms > 16 || !e.Range(group + 8, terms * 8u)) {
            return fail("unsupported speech slot reference");
        }
        std::size_t directory = 0, index = 0;
        const unsigned referenceKind = e.b[group + 2];
        const unsigned referenceIndex = e.b[group + 3];
        if (referenceKind == 1 && referenceIndex >= masks.size()) {
            return fail("speech reference names an absent payload word");
        }
        for (unsigned n = 0; n < b.W(84); ++n) {
            const std::size_t p = 88 + std::size_t(n) * 16u;
            const std::size_t entry = b.W(p + 8);
            if (!b.Range(entry, 12)) {
                return fail("truncated speech index entry");
            }
            if (b.H(entry) != key) {
                continue;
            }
            if (referenceKind == 1 &&
                b.H(entry + 2) != std::uint16_t(masks[referenceIndex])) {
                continue;
            }
            directory = p;
            index = entry;
            break;
        }
        if (!directory) {
            return fail("speech slot bank key is absent");
        }
        const unsigned stride = (b.b[index + 4] & 0x7fu) + 2u;
        const unsigned rows = b.b[index + 5], history = b.b[index + 6];
        if (stride != terms + 2 || !b.Range(index + 12, std::size_t(rows) * stride) ||
            (b.b[index + 4] & 0x80u)) {
            return fail("unsupported speech index row shape");
        }
        auto& recent = recent_[key];
        if (recent.values.empty()) {
            recent.values.assign(history, 0xffu);
        }
        std::vector<unsigned> candidates;
        int oldest = -1;
        unsigned fallback = ~0u;
        for (unsigned row = 0; row < rows; ++row) {
            const std::size_t p = index + 12 + std::size_t(row) * stride;
            bool matched = true;
            for (unsigned term = 0; term < terms; ++term) {
                const unsigned cond = group + 8 + term * 8u;
                const unsigned bitIndex = b.b[p + 2 + term], selector = e.b[cond + 4];
                if (bitIndex >= 32 || !(e.W(cond) & (1u << bitIndex))) {
                    matched = false;
                    break;
                }
                if (selector == 0 || selector == 0xfeu) {
                    continue;
                }
                if (selector == 0xffu || selector >= masks.size()) {
                    return fail("unsupported indirect speech predicate");
                }
                if (!(masks[selector] & (1u << bitIndex))) {
                    matched = false;
                    break;
                }
            }
            if (!matched) {
                continue;
            }
            int age = 0;
            if (history) {
                unsigned cursor = recent.cursor;
                for (unsigned distance = 1; distance <= history; ++distance) {
                    cursor = cursor ? cursor - 1 : history - 1;
                    if (recent.values[cursor] == row) {
                        age = int(distance);
                        break;
                    }
                }
            }
            if (age == 0) {
                candidates.push_back(row);
            } else if (age > oldest) {
                oldest = age;
                fallback = row;
            }
        }
        if (candidates.empty() && fallback != ~0u) {
            candidates.push_back(fallback);
        }
        if (candidates.empty()) {
            return fail("speech predicates selected no row");
        }
        // Record-table tags identify the same index bank across requests.
        // The native tag is an opaque record-table identity. The owned IDX
        // ordinal is a bijection for this bank, preserving equality/history
        // without embedding the original process-global table index.
        const int recordIdentity = int((directory - 88) / 16);
        const unsigned ordinal = draw(unsigned(candidates.size()), recordIdentity);
        if (ordinal >= candidates.size()) {
            return fail("audio draw exceeded speech candidate range");
        }
        const unsigned row = candidates[ordinal];
        const std::size_t entry = index + 12 + std::size_t(row) * stride;
        if (history) {
            recent.values[recent.cursor] = static_cast<unsigned char>(row);
            recent.cursor = (recent.cursor + 1) % history;
        }
        const unsigned scale = (unsigned(b.b[index + 7]) + 1u) << 8;
        const auto span = [&](std::size_t at) {
            return unsigned(b.b[at]) << 8 | b.b[at + 1];
        };
        const std::uint64_t begin = std::uint64_t(span(entry)) * scale;
        const std::uint64_t end =
            std::uint64_t(row + 1 < rows ? span(entry + stride) : b.H(index + 8)) * scale;
        if (begin >= end) {
            return fail("speech sample span is invalid");
        }
        next.samples.push_back({root_ / (bank_ + ".big"), next.id, 0, 0, key, row,
            std::uint64_t(b.W(directory + 12)) + begin,
            std::uint64_t(b.W(directory + 12)) + end});
    }
    out = std::move(next);
    error.clear();
    return true;
}
}
