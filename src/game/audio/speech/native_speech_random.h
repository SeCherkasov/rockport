#pragma once
#include <array>
#include <algorithm>
#include <bit>
#include <cstdint>

namespace nfs::audio {
// SpeechManager71DD20's seed counter and the CSIS83458F/8346FF owner.
// This object is borrowed by the driving session and retained by frontend.
class NativeSpeechRandom final {
public:
    void AudioWord(unsigned word) {
        audioWord_ = word;
    }

    void Initialize(unsigned audioWord) {
        audioWord_ = audioWord;
        seedCounter_ = 0;
    }

    void EnterSpeechBank() {
        if (seedCounter_ == 0) {
            seedCounter_ = audioWord_ % 0xffffffffu;
            const unsigned mixed = audioWord_ ^ 0x1d872b41u;
            const unsigned folded = (mixed >> 5) ^ mixed;
            audioWord_ = ((folded << 27) ^ folded) ^ mixed;
        } else {
            ++seedCounter_;
        }
        const unsigned magnitude = std::bit_cast<int>(seedCounter_) < 0
            ? 0u - seedCounter_ : seedCounter_;
        Seed(std::bit_cast<int>(magnitude));
    }

    void Seed(int seed) {
        for (auto& entry : history_) {
            entry = {0xffffu, 0xffffu};
        }
        head_ = 0;
        const unsigned scrambled = unsigned(seed) * 0x10001u;
        unsigned value = scrambled - 0x0dd2f1aau;
        words_[0] = value;
        words_[1] = value -= 0x69fbe76du;
        words_[2] = value += 0x3df3b646u;
        words_[3] = value += 0x40dde76du;
        words_[4] = value -= 0x68cd851fu;
        words_[5] = value += 0xd1a9fbe7u;
        const int rounds = 32 - (std::bit_cast<int>(scrambled) % 32);
        for (int i = 0; i < rounds; ++i) {
            Draw(10, -1);
        }
    }

    unsigned Next() {
        const unsigned low = words_[4];
        const unsigned step = words_[5];
        unsigned sum = low + step;
        unsigned carry = sum < step || sum < low;
        words_[4] = sum;
        for (int i = 3; i >= 1; --i) {
            const unsigned old = words_[i];
            sum += old + carry;
            carry = sum < old;
            words_[i] = sum;
        }
        words_[0] += sum + carry;
        unsigned result = words_[0];
        if (++words_[5] == 0 && ++words_[4] == 0 && ++words_[3] == 0 &&
            ++words_[2] == 0 && ++words_[1] == 0) {
            result = ++words_[0];
        }
        return result;
    }

    unsigned Draw(int range, int tag) {
        const auto candidate = [&] {
            return ((Next() >> 16) * unsigned(range)) >> 16;
        };
        unsigned result = candidate();
        if (tag == -1) {
            return result;
        }
        const int depth = std::min(range / 2, 10);
        unsigned selected = result;
        int deepest = -1;
        for (unsigned draw = 0; draw < 32; ++draw) {
            unsigned cursor = head_;
            int matched = 0;
            int found = -1;
            for (unsigned step = 0; step <= 32 && matched < depth; ++step) {
                const auto& entry = history_[cursor];
                if (entry[1] == std::uint16_t(tag)) {
                    ++matched;
                    if (entry[0] == std::uint16_t(result)) {
                        found = matched - 1;
                        break;
                    }
                }
                cursor = (cursor + 31) % 32;
            }
            if (found == -1) {
                selected = result;
                break;
            }
            if (found > deepest) {
                deepest = found;
                selected = result;
            }
            if (draw == 31) {
                break;
            }
            result = candidate();
        }
        head_ = (head_ + 1) % 32;
        history_[head_] = {std::uint16_t(selected), std::uint16_t(tag)};
        return result; // Native replies with the last draw, even on exhaustion.
    }

    const std::array<unsigned, 6>& Words() const {
        return words_;
    }

private:
    unsigned audioWord_ = 0;
    unsigned seedCounter_ = 0;
    unsigned head_ = 0;
    std::array<unsigned, 6> words_{};
    std::array<std::array<std::uint16_t, 2>, 32> history_{};
};
}
