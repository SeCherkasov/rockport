#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы полосы 0x00407940..0x0040AEC0 и таблицы углов 0x00462A10. Все шесть
// тел -- листья: ни одного вызова наружу, ни одного обращения к состоянию
// игры, только аргументы, поля объекта и константы из .rdata. Ровно тот
// случай, ради которого стенд и заведён.

namespace nfs::ai {
long double GetSpeedLimit(float first, float second, float third,
                                       float rate);
void NFS_THISCALL AIVehicleHelicopter_SetDestinationVelocity(void* self, void* source);
long double NFS_THISCALL SelectRatioByMode_409d90(void* self, int mode);
long double SignedRampWithCaps_40a560(float first, float second);
long double NFS_THISCALL AIPursuit_TimeUntilBusted(void* self);
void NFS_THISCALL AISpawnManager_GetBaseForwardVector(void* /*self*/, void* out);
}  // namespace nfs::ai

namespace nfs::dead {
void SineAndCosineQ16_462a10(int* sine, int* cosine, int angle);
}  // namespace nfs::dead

namespace {

// Особые значения проверяют ветвление, неудобные десятичные доли -- округление
// посреди выражения. Нужны оба набора: на точных двоичных числах промах
// округления не слышен по построению.
const float kMixed[] = {
    0.0f,   -0.0f,   1.0f,    -1.0f,   0.1f,     0.3f,
    -0.7f,  2.5f,    -0.35f,  11.0f,   4.4703f,  1e-30f,
    1e30f,  nfs::diff::kInf, nfs::diff::kNegInf, nfs::diff::kNaN,
};
const unsigned kMixedCount = sizeof(kMixed) / sizeof(kMixed[0]);

// Тот же набор покороче -- для тел, у которых входов три и четыре.
const float kShort[] = {
    0.0f,  -0.0f,  1.0f,   -1.0f,  0.1f,   0.3f,  -0.7f,
    2.5f,  1e30f,  nfs::diff::kInf, nfs::diff::kNaN,
};
const unsigned kShortCount = sizeof(kShort) / sizeof(kShort[0]);

// ------------------------------------------------------ 0x00407940

int RootOverClampedRateCase() {
    using Fn = long double(float, float, float, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00407940);

    int bad = 0;
    unsigned label = 0;
    for (unsigned a = 0; a < kShortCount; ++a) {
        for (unsigned b = 0; b < kShortCount; ++b) {
            for (unsigned c = 0; c < kShortCount; ++c) {
                for (unsigned d = 0; d < kShortCount; ++d) {
                    nfs::diff::ResetCoprocessor();
                    const long double ours = nfs::ai::
                        GetSpeedLimit(kShort[a], kShort[b],
                                                   kShort[c], kShort[d]);
                    nfs::diff::ResetCoprocessor();
                    const long double theirs =
                        original(kShort[a], kShort[b], kShort[c], kShort[d]);
                    bad += nfs::diff::CompareWideOne("root", label++, ours,
                                                     theirs);
                }
            }
        }
    }
    return bad;
}

// ------------------------------------------------------ 0x004098E0

int BlendScaledTripleCase() {
    using Fn = void NFS_THISCALL(void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004098e0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned a = 0; a < kShortCount; ++a) {
        for (unsigned b = 0; b < kShortCount; ++b) {
            for (unsigned c = 0; c < kShortCount; ++c) {
                float source[3] = {kShort[a], kShort[b], kShort[c]};
                float mirror[3] = {kShort[a], kShort[b], kShort[c]};

                // Объект длиннее тройки нарочно: тело трогает только
                // +0x8..+0x13, и всякий промах смещения останется заливкой у
                // одной стороны и нет у другой.
                unsigned char ours[0x30];
                unsigned char theirs[0x30];
                memset(ours, 0xa5, sizeof(ours));
                memset(theirs, 0xa5, sizeof(theirs));

                nfs::diff::ResetCoprocessor();
                nfs::ai::AIVehicleHelicopter_SetDestinationVelocity(ours, source);
                nfs::diff::ResetCoprocessor();
                original(theirs, mirror);

                char what[64];
                snprintf(what, sizeof(what), "blend[%u].object", label);
                bad += nfs::diff::CompareWords(what, ours, theirs,
                                               sizeof(ours));
                snprintf(what, sizeof(what), "blend[%u].source", label++);
                bad += nfs::diff::CompareWords(what, source, mirror,
                                               sizeof(source));
            }
        }
    }
    return bad;
}

// ------------------------------------------------------ 0x00409D90

int SelectRatioByModeCase() {
    using Fn = long double NFS_THISCALL(void*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x00409d90);

    static const unsigned char kCounts[] = {0, 1, 2, 7, 0x7f, 0x80, 0xff};

    int bad = 0;
    unsigned label = 0;
    for (unsigned n = 0; n < sizeof(kCounts) / sizeof(kCounts[0]); ++n) {
        for (unsigned v = 0; v < kMixedCount; ++v) {
            unsigned char object[0x140];
            memset(object, 0xa5, sizeof(object));
            object[0xda] = kCounts[n];
            const float step = kMixed[v];
            const float other = kMixed[(v + 3u) % kMixedCount];
            const float third = kMixed[(v + 7u) % kMixedCount];
            memcpy(object + 0xb4, &third, sizeof(float));
            memcpy(object + 0xdc, &step, sizeof(float));
            memcpy(object + 0x108, &other, sizeof(float));
            memcpy(object + 0x124, &other, sizeof(float));
            memcpy(object + 0x128, &step, sizeof(float));

            for (int mode = -1; mode <= 4; ++mode) {
                nfs::diff::ResetCoprocessor();
                const long double ours =
                    nfs::ai::SelectRatioByMode_409d90(object, mode);
                nfs::diff::ResetCoprocessor();
                const long double theirs = original(object, mode);
                bad += nfs::diff::CompareWideOne("mode", label++, ours, theirs);
            }
        }
    }
    return bad;
}

// ------------------------------------------------------ 0x0040A560

int SignedRampWithCapsCase() {
    using Fn = long double(float, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0040a560);

    int bad = 0;
    unsigned label = 0;
    for (unsigned a = 0; a < kMixedCount; ++a) {
        for (unsigned b = 0; b < kMixedCount; ++b) {
            nfs::diff::ResetCoprocessor();
            const long double ours =
                nfs::ai::SignedRampWithCaps_40a560(kMixed[a], kMixed[b]);
            nfs::diff::ResetCoprocessor();
            const long double theirs = original(kMixed[a], kMixed[b]);
            bad += nfs::diff::CompareWideOne("ramp", label++, ours, theirs);
        }
    }
    return bad;
}

// ------------------------------------------------------ 0x0040AEC0

int GateBlendTowardTargetCase() {
    using Fn = long double NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0040aec0);

    // Порог у первого поля 0.03, у второго 0.05: обе стороны каждого из них
    // должны попасть в набор, иначе половина тела не проверяется.
    static const float kGates[] = {
        0.0f,   -0.0f,  0.02f,  0.03f,   0.04f,  0.05f,
        0.06f,  1.0f,   5.0f,   -1.0f,   1e30f,
        nfs::diff::kInf, nfs::diff::kNaN,
    };
    static const unsigned kGateCount = sizeof(kGates) / sizeof(kGates[0]);

    int bad = 0;
    unsigned label = 0;
    for (unsigned g = 0; g < kGateCount; ++g) {
        for (unsigned h = 0; h < kGateCount; ++h) {
            for (unsigned t = 0; t < kShortCount; ++t) {
                unsigned char object[0x120];
                memset(object, 0xa5, sizeof(object));
                memcpy(object + 0xdc, &kGates[g], sizeof(float));
                memcpy(object + 0xfc, &kGates[h], sizeof(float));
                memcpy(object + 0x110, &kShort[t], sizeof(float));

                nfs::diff::ResetCoprocessor();
                const long double ours =
                    nfs::ai::AIPursuit_TimeUntilBusted(object);
                nfs::diff::ResetCoprocessor();
                const long double theirs = original(object);
                bad += nfs::diff::CompareWideOne("gate", label++, ours, theirs);
            }
        }
    }
    return bad;
}

// ------------------------------------------------------ 0x00462A10

int SineAndCosineCase() {
    using Fn = void(int*, int*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x00462a10);

    int bad = 0;
    // Полный оборот подряд, потому что он дёшев: 65 536 углов закрывают все
    // 512 отсчётов таблицы, обе границы каждого из них и сторожевой отсчёт по
    // индексу 512, до которого добирается сосед последнего.
    for (int angle = 0; angle < 0x10000; ++angle) {
        int ourSine = 0x5a5a5a5a;
        int ourCosine = 0x5a5a5a5a;
        int theirSine = 0x5a5a5a5a;
        int theirCosine = 0x5a5a5a5a;
        nfs::dead::SineAndCosineQ16_462a10(&ourSine, &ourCosine, angle);
        original(&theirSine, &theirCosine, angle);
        if (ourSine != theirSine || ourCosine != theirCosine) {
            char what[64];
            snprintf(what, sizeof(what), "angle[0x%04x]", angle);
            int ours[2] = {ourSine, ourCosine};
            int theirs[2] = {theirSine, theirCosine};
            bad += nfs::diff::CompareWords(what, ours, theirs, sizeof(ours));
        }
    }
    // И тот же вопрос за пределами оборота: тело берёт младшие шестнадцать
    // бит, поэтому отрицательный угол и угол за 0x10000 обязаны отвечать тем
    // же, чем отвечает их остаток.
    static const int kOutside[] = {
        -1, -0x4000, -0x10000, 0x10000, 0x12345, 0x7fffffff,
        static_cast<int>(0x80000000u), -0x7fffffff,
    };
    for (unsigned i = 0; i < sizeof(kOutside) / sizeof(kOutside[0]); ++i) {
        int ours[2] = {0x5a5a5a5a, 0x5a5a5a5a};
        int theirs[2] = {0x5a5a5a5a, 0x5a5a5a5a};
        nfs::dead::SineAndCosineQ16_462a10(&ours[0], &ours[1], kOutside[i]);
        original(&theirs[0], &theirs[1], kOutside[i]);
        char what[64];
        snprintf(what, sizeof(what), "angle.outside[%u]", i);
        bad += nfs::diff::CompareWords(what, ours, theirs, sizeof(ours));
    }
    return bad;
}

// ------------------------------------------------------ 0x0040B140

int PublishOrientedTripleCase() {
    using Fn = void NFS_STDCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0040b140);

    // Обе глобали лежат за сырым концом .data, поэтому страницу под них
    // приходится открывать: без этого проверилась бы одна ветвь из двух, и
    // ответ выглядел бы зелёным.
    if (!nfs::diff::MakeWritable(0x00919658u, 4) ||
        !nfs::diff::MakeWritable(0x00919690u, 4)) {
        printf("  AISpawnManager_GetBaseForwardVector: глобали не открылись\n");
        return 1;
    }

    unsigned char object[0x60];
    memset(object, 0xa5, sizeof(object));
    *reinterpret_cast<void**>(0x00919690u) = object;

    int bad = 0;
    unsigned label = 0;
    for (unsigned flag = 0; flag < 2; ++flag) {
        *reinterpret_cast<unsigned char*>(0x00919658u) =
            static_cast<unsigned char>(flag);
        for (unsigned a = 0; a < kMixedCount; ++a) {
            const float first = kMixed[a];
            const float second = kMixed[(a + 5u) % kMixedCount];
            const float third = kMixed[(a + 9u) % kMixedCount];
            memcpy(object + 0x50, &first, sizeof(float));
            memcpy(object + 0x54, &second, sizeof(float));
            memcpy(object + 0x58, &third, sizeof(float));

            unsigned char ours[0x20];
            unsigned char theirs[0x20];
            memset(ours, 0x5a, sizeof(ours));
            memset(theirs, 0x5a, sizeof(theirs));

            nfs::diff::ResetCoprocessor();
            nfs::ai::AISpawnManager_GetBaseForwardVector(nullptr, ours);
            nfs::diff::ResetCoprocessor();
            original(theirs);

            char what[64];
            snprintf(what, sizeof(what), "oriented[%u]", label++);
            bad += nfs::diff::CompareWords(what, ours, theirs, sizeof(ours));
        }
    }
    *reinterpret_cast<unsigned char*>(0x00919658u) = 0;
    *reinterpret_cast<void**>(0x00919690u) = nullptr;
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00407940, "GetSpeedLimit",
              RootOverClampedRateCase);
NFS_DIFF_CASE(0x004098e0, "AIVehicleHelicopter_SetDestinationVelocity", BlendScaledTripleCase);
NFS_DIFF_CASE(0x00409d90, "SelectRatioByMode_409d90", SelectRatioByModeCase);
NFS_DIFF_CASE(0x0040a560, "SignedRampWithCaps_40a560", SignedRampWithCapsCase);
NFS_DIFF_CASE(0x0040aec0, "AIPursuit_TimeUntilBusted",
              GateBlendTowardTargetCase);
NFS_DIFF_CASE(0x00462a10, "SineAndCosineQ16_462a10", SineAndCosineCase);
NFS_DIFF_CASE(0x0040b140, "AISpawnManager_GetBaseForwardVector",
              PublishOrientedTripleCase);
