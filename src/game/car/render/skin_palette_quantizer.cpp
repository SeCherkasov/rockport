#include "game/car/render/skin_palette_quantizer.h"
#include <algorithm>
#include <bit>
#include <cstdlib>
#include <limits>

namespace nfs::car {
void SkinPaletteQuantizer::Initialize(const unsigned* picture, int lengthBytes,
                                      int networkCount, int sampleFactor) {
    picture_ = picture;
    length_ = lengthBytes;
    factor_ = sampleFactor;
    count = networkCount;
    for (int i = 0; i < count; ++i) {
        credit_[i] = 0;
        debt_[i] = 65536u / unsigned(count);
        std::fill_n(rows[i], 4, (i << 12) / count);
    }
}

int SkinPaletteQuantizer::Contest(const int (&channels)[4]) {
    int nearest = 0, biased = 0;
    int best = std::numeric_limits<int>::max(), bestBiased = best;
    for (int i = 0; i < count; ++i) {
        int distance = 0;
        for (unsigned c = 0; c < 4; ++c) distance += std::abs(rows[i][c] - channels[c]);
        if (distance < best) { best = distance; nearest = i; }
        distance -= std::bit_cast<int>(credit_[i]) >> 12;
        if (distance < bestBiased) { bestBiased = distance; biased = i; }
        const int moved = std::bit_cast<int>(debt_[i]) >> 10;
        credit_[i] += unsigned(moved) << 10;
        debt_[i] -= unsigned(moved);
    }
    debt_[nearest] += 64;
    credit_[nearest] -= 65536;
    return biased;
}

void SkinPaletteQuantizer::Learn() {
    if (count <= 0 || factor_ <= 0) return;
    const int pixels = length_ / (factor_ * 4);
    const int cycle = std::max(1, pixels / 100);
    const int decay = (factor_ - 1) / 3 + 30;
    int stride = 503;
    for (int prime : {499,491,487}) {
        if (length_ % prime) { stride = prime; break; }
    }
    int weight = 1024, radius = (count >> 3) << 6, offset = 0;
    for (int seen = 0; seen < pixels; ++seen) {
        const unsigned pixel = picture_[offset];
        int channels[4];
        for (unsigned c = 0; c < 4; ++c) channels[c] = int((pixel >> (8*c)) & 255) << 4;
        const int winner = Contest(channels);
        for (unsigned c = 0; c < 4; ++c)
            rows[winner][c] -= (rows[winner][c] - channels[c]) * weight / 1024;
        const int reach = radius >> 6, span = reach * reach;
        for (int d = 1; d < reach; ++d) {
            const int influence = weight * (((span - d*d) << 8) / span);
            for (int i : {winner+d, winner-d}) {
                if (i < 0 || i >= count) continue;
                for (unsigned c = 0; c < 4; ++c)
                    rows[i][c] -= (rows[i][c] - channels[c]) * influence / 262144;
            }
        }
        offset = (offset + stride) % (length_ / 4);
        if ((seen+1) % cycle == 0) {
            weight -= weight / decay;
            radius -= radius / 30;
        }
    }
}

void SkinPaletteQuantizer::BuildIndex() {
    int last = 0, previous = 0;
    for (int i = 0; i < count; ++i) {
        int best = i;
        for (int j = i+1; j < count; ++j)
            if (rows[j][1] < rows[best][1]) best = j;
        if (i != best) std::swap(rows[i], rows[best]);
        const int key = rows[i][1];
        if (key != last) {
            index_[last] = (previous+i) >> 1;
            std::fill(index_+last+1, index_+key, i);
            last = key;
            previous = i;
        }
    }
    index_[last] = (count+previous-1) >> 1;
    std::fill(index_+last+1, index_+256, count-1);
}

int SkinPaletteQuantizer::Search(int blue, int green, int red, int alpha) const {
    int up = index_[green], down = up-1, best = 1024, result = -1;
    auto compare = [&](int i) {
        const auto& row = rows[i];
        const int distance = std::abs(row[0]-blue) + std::abs(row[1]-green)
                           + std::abs(row[2]-red) + std::abs(row[3]-alpha);
        if (distance < best) { best = distance; result = row[4]; }
    };
    while (up < count || down >= 0) {
        if (up < count) {
            if (rows[up][1]-green >= best) up = count;
            else compare(up++);
        }
        if (down >= 0) {
            if (green-rows[down][1] >= best) down = -1;
            else compare(down--);
        }
    }
    return result;
}
}
