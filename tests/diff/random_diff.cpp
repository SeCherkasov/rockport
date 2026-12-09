#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "game/math/scalar/sine.h"

// Разборы одиннадцатой партии: генератор (обе его стороны), косинус и три
// листа. Состояние генератора — слово 0x008EC4E0 в .data образа; стенд
// пишет его перед КАЖДЫМ вызовом и сравнивает вместе с ответом, поэтому
// шаг рекуррентности сверяется, а не только остаток.
//
// Чего здесь нет и почему: MemberFor_56e340 разыменовывает рантайм-глобал
// 0x0091CF90, которого в образе нет; Adapter_466340 и CrtUnlock уходят в
// чужой хвост и в импорт.

namespace nfs::math {
unsigned RandomBelow(unsigned bound);
float RandomScaled(float scale);
}  // namespace nfs::math

namespace nfs::stl {
void* NFS_THISCALL RingNodeAt_45d380(void* head, unsigned count);
}  // namespace nfs::stl

namespace nfs::race {
void* NFS_THISCALL RecordAt_5dbed0(void* self, unsigned index);
}  // namespace nfs::race

namespace nfs::frontend {
void SetField24_515b90(void* object, unsigned value);
}  // namespace nfs::frontend

namespace {

unsigned& Seed() {
    return *reinterpret_cast<unsigned*>(0x008ec4e0);
}

const unsigned kSeeds[] = {
    0u, 1u, 0x1d872b41u, 0xffffffffu, 0x80000000u, 0xdeadbeefu,
};

// ---------------------------------------------------------- RandomBelow

int RandomBelowCase() {
    using Fn = unsigned(unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045da30);

    static const unsigned kBounds[] = {
        0u, 1u, 2u, 7u, 100u, 0x7fffffffu, 0x80000000u, 0xffffffffu,
    };

    int bad = 0;
    for (unsigned s = 0; s < sizeof(kSeeds) / sizeof(kSeeds[0]); ++s) {
        for (unsigned b = 0; b < sizeof(kBounds) / sizeof(kBounds[0]); ++b) {
            Seed() = kSeeds[s];
            const unsigned ours = nfs::math::RandomBelow(kBounds[b]);
            const unsigned ours_seed = Seed();
            Seed() = kSeeds[s];
            const unsigned theirs = original(kBounds[b]);
            const unsigned theirs_seed = Seed();
            char what[64];
            snprintf(what, sizeof(what), "below[%u,%u]", s, b);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
            bad += nfs::diff::CompareWords("below seed", &ours_seed,
                                           &theirs_seed, sizeof(ours_seed));
        }
    }
    return bad;
}

// ---------------------------------------------------------- RandomScaled

int RandomScaledCase() {
    using Fn = float(float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045da70);

    static const float kScales[] = {
        0.0f, 1.0f, -1.0f, 0.5f, 3.1415926f, 1e30f, -1e-30f, 65536.0f,
    };

    int bad = 0;
    for (unsigned s = 0; s < sizeof(kSeeds) / sizeof(kSeeds[0]); ++s) {
        for (unsigned k = 0; k < sizeof(kScales) / sizeof(kScales[0]); ++k) {
            Seed() = kSeeds[s];
            const float ours = nfs::math::RandomScaled(kScales[k]);
            const unsigned ours_seed = Seed();
            Seed() = kSeeds[s];
            const float theirs = original(kScales[k]);
            const unsigned theirs_seed = Seed();
            char what[64];
            snprintf(what, sizeof(what), "scaled[%u,%u]", s, k);
            bad += nfs::diff::CompareFloats(what, &ours, &theirs, 1);
            bad += nfs::diff::CompareWords("scaled seed", &ours_seed,
                                           &theirs_seed, sizeof(ours_seed));
        }
    }
    return bad;
}

// ---------------------------------------------------------- косинус

int CosineCase() {
    using Fn = decltype(nfs::math::CosineOfPackedAngle);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045dbf0);

    static const unsigned short kAngles[] = {
        0u, 1u, 0x2000u, 0x4000u, 0x7fffu, 0x8000u, 0xc000u, 0xc001u, 0xffffu,
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kAngles) / sizeof(kAngles[0]); ++i) {
        const float ours = static_cast<float>(nfs::math::CosineOfPackedAngle(kAngles[i]));
        const float theirs = static_cast<float>(original(kAngles[i]));
        char what[64];
        snprintf(what, sizeof(what), "cosine[%u]", i);
        bad += nfs::diff::CompareFloats(what, &ours, &theirs, 1);
    }
    return bad;
}

// ---------------------------------------------------------- кольцо

int RingNodeAtCase() {
    using Fn = void* NFS_THISCALL(void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045d380);

    // Узлы — по слову «следующий»; head в нулевом слоте. Кольцо из трёх
    // узлов и вырожденное «head сам на себя».
    void* ring[4];
    ring[0] = &ring[1];
    ring[1] = &ring[2];
    ring[2] = &ring[3];
    ring[3] = &ring[0];
    void* lone[1];
    lone[0] = &lone[0];

    static const unsigned kCounts[] = {0u, 1u, 2u, 3u, 4u, 5u, 100u};

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kCounts) / sizeof(kCounts[0]); ++i) {
        void* const ours = nfs::stl::RingNodeAt_45d380(ring, kCounts[i]);
        void* const theirs = original(ring, kCounts[i]);
        const unsigned off_a = static_cast<unsigned>(
            reinterpret_cast<char*>(ours) - reinterpret_cast<char*>(ring));
        const unsigned off_b = static_cast<unsigned>(
            reinterpret_cast<char*>(theirs) - reinterpret_cast<char*>(ring));
        char what[64];
        snprintf(what, sizeof(what), "ring[%u]", i);
        bad += nfs::diff::CompareWords(what, &off_a, &off_b, sizeof(off_a));

        void* const ours_l = nfs::stl::RingNodeAt_45d380(lone, kCounts[i]);
        void* const theirs_l = original(lone, kCounts[i]);
        const unsigned loff_a = static_cast<unsigned>(
            reinterpret_cast<char*>(ours_l) - reinterpret_cast<char*>(lone));
        const unsigned loff_b = static_cast<unsigned>(
            reinterpret_cast<char*>(theirs_l) - reinterpret_cast<char*>(lone));
        snprintf(what, sizeof(what), "ring lone[%u]", i);
        bad += nfs::diff::CompareWords(what, &loff_a, &loff_b, sizeof(loff_a));
    }
    return bad;
}

// ---------------------------------------------------------- запись по индексу

int RecordAtCase() {
    using Fn = void* NFS_THISCALL(void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x005dbed0);

    static const unsigned kIndexes[] = {0u, 1u, 5u, 1000u, 0x1000000u};

    int bad = 0;
    char base[4];
    for (unsigned i = 0; i < sizeof(kIndexes) / sizeof(kIndexes[0]); ++i) {
        void* const ours = nfs::race::RecordAt_5dbed0(base, kIndexes[i]);
        void* const theirs = original(base, kIndexes[i]);
        const unsigned off_a =
            static_cast<unsigned>(reinterpret_cast<char*>(ours) - base);
        const unsigned off_b =
            static_cast<unsigned>(reinterpret_cast<char*>(theirs) - base);
        char what[64];
        snprintf(what, sizeof(what), "record[%u]", i);
        bad += nfs::diff::CompareWords(what, &off_a, &off_b, sizeof(off_a));
    }
    return bad;
}

// ---------------------------------------------------------- поле +0x24

int SetField24Case() {
    using Fn = void(void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x00515b90);

    // (начальное +0x24, начальное +0x1C, записываемое значение)
    static const unsigned kRuns[][3] = {
        {5u, 0u, 5u},                  // не меняется — биты не трогаются
        {5u, 0u, 6u},                  // меняется — биты поднимаются
        {0u, 0xffffffffu, 1u},         // биты уже стоят
        {7u, 0x2400000u, 7u},          // равное значение при поднятых битах
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kRuns) / sizeof(kRuns[0]); ++i) {
        unsigned char ours_obj[0x30], theirs_obj[0x30];
        memset(ours_obj, 0x5a, sizeof(ours_obj));
        memset(theirs_obj, 0x5a, sizeof(theirs_obj));
        memcpy(ours_obj + 0x24, &kRuns[i][0], 4);
        memcpy(theirs_obj + 0x24, &kRuns[i][0], 4);
        memcpy(ours_obj + 0x1c, &kRuns[i][1], 4);
        memcpy(theirs_obj + 0x1c, &kRuns[i][1], 4);

        nfs::frontend::SetField24_515b90(ours_obj, kRuns[i][2]);
        original(theirs_obj, kRuns[i][2]);
        char what[64];
        snprintf(what, sizeof(what), "field24[%u]", i);
        bad += nfs::diff::CompareWords(what, ours_obj, theirs_obj,
                                       sizeof(ours_obj));
    }
    // Нулевой объект: обе стороны обязаны выйти, не тронув память.
    nfs::frontend::SetField24_515b90(nullptr, 1u);
    original(nullptr, 1u);
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0045da30, "RandomBelow", RandomBelowCase);
NFS_DIFF_CASE(0x0045da70, "RandomScaled", RandomScaledCase);
NFS_DIFF_CASE(0x0045dbf0, "CosineOfPackedAngle", CosineCase);
NFS_DIFF_CASE(0x0045d380, "RingNodeAt_45d380", RingNodeAtCase);
NFS_DIFF_CASE(0x005dbed0, "RecordAt_5dbed0", RecordAtCase);
NFS_DIFF_CASE(0x00515b90, "SetField24_515b90", SetField24Case);
