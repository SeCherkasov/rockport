#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x00824889 — рекурсивная линия смешивания, четыре отвода за виток.
//
// Функция чистая: она читает четыре поля объекта, входной массив и кольцо, а
// пишет в выход и в то же кольцо. Ни игрового состояния, ни импортов ей не
// нужно, поэтому сверяется здесь целиком, а не прогоном.
//
// Проверяется три вещи разом. Первая — ширины: у первых двух отводов выход
// считается по широкому значению, а состояние округляется, у последних двух
// округлено и то и другое; на удобных числах эта разница не слышна, поэтому в
// наборе есть десятичные доли и почти равные пары. Вторая — порядок: состояние
// пишется 2, 0, 3, 1 уже после того, как прочитано для всех четырёх выходов.
// Третья — граница цикла: `count` перебирается от нуля, включая не кратные
// четырём, потому что оригинал крутит виток целиком и на них выходит за конец.

namespace nfs::audio {
void MixFeedbackTaps_824889(void* self, int count, const float* input,
                            float* output);
void ApplyResonator_824b00(void* self, int count, const float* input,
                           float* output);
}  // namespace nfs::audio

namespace {

struct Line {
    unsigned char head[0x1c];
    float* block;      // +0x1c
    unsigned char gap[0x24 - 0x20];
    int position;      // +0x24
    unsigned char pad[0x2c - 0x28];
    float feedback;    // +0x2c
    float forward;     // +0x30
};

int MixFeedbackCase() {
    using Fn = void(void*, int, const float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00824889);

    // Пары коэффициентов: нулевые, единичные, обычные, отрицательные и такие,
    // на которых рекурсия расходится, — расхождение ширины растёт с витками.
    static const float kPairs[][2] = {
        {0.0f, 0.0f},   {1.0f, 1.0f},    {0.5f, 0.5f},
        {0.9f, 0.1f},   {0.1f, 0.9f},    {-0.7f, 0.3f},
        {0.35f, -0.65f}, {0.999f, 0.001f}, {1.0009765625f, 0.7f},
        {0.3f, 0.7f},
    };

    // Вход: десятичные доли, почти равные пары и особые значения вперемешку.
    static const float kFeed[] = {
        0.1f,  -0.3f,  0.7f,   0.35f,
        1e-30f, -1e-30f, 0.30000001f, 0.3f,
        1.0f,  -1.0f,  0.0f,   -0.0f,
        16777216.0f, 16777217.0f, 1e-45f, 123.456f,
        0.0009765625f, -0.7f, 2.5f, -0.125f,
    };

    int bad = 0;
    for (unsigned p = 0; p < sizeof(kPairs) / sizeof(kPairs[0]); ++p) {
        for (int count = 0; count <= 16; ++count) {
            // Кольцо длиннее выхода: виток пишет по четыре, и на не кратном
            // четырём `count` оригинал заходит за конец — запас это ловит, а
            // не прячет.
            float ourRing[32];
            float theirRing[32];
            float ourOut[32];
            float theirOut[32];
            float feed[32];

            for (unsigned i = 0; i < 32; ++i) {
                ourRing[i] = theirRing[i] = kFeed[i % (sizeof(kFeed) / sizeof(kFeed[0]))];
                feed[i] = kFeed[(i + 7) % (sizeof(kFeed) / sizeof(kFeed[0]))];
            }
            memset(ourOut, 0xa5, sizeof(ourOut));
            memcpy(theirOut, ourOut, sizeof(ourOut));

            Line ours;
            Line theirs;
            memset(&ours, 0, sizeof(ours));
            memset(&theirs, 0, sizeof(theirs));
            ours.block = ourRing;
            theirs.block = theirRing;
            ours.position = theirs.position = 4;
            ours.feedback = theirs.feedback = kPairs[p][0];
            ours.forward = theirs.forward = kPairs[p][1];

            nfs::diff::ResetCoprocessor();
            nfs::audio::MixFeedbackTaps_824889(&ours, count, feed, ourOut);
            nfs::diff::ResetCoprocessor();
            original(&theirs, count, feed, theirOut);

            char what[64];
            snprintf(what, sizeof(what), "mix[%u,%d].out", p, count);
            bad += nfs::diff::CompareWords(what, ourOut, theirOut, sizeof(ourOut));
            snprintf(what, sizeof(what), "mix[%u,%d].ring", p, count);
            bad += nfs::diff::CompareWords(what, ourRing, theirRing, sizeof(ourRing));
            // Указатель на кольцо в сравнение не идёт: у двух сторон это по
            // построению разные буферы. Всё остальное поле объекта --
            // позиция и коэффициенты -- сверяется.
            ours.block = nullptr;
            theirs.block = nullptr;
            snprintf(what, sizeof(what), "mix[%u,%d].self", p, count);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
        }
    }
    return bad;
}

// ---------------------------------------------------------------- резонатор

struct Pole {
    unsigned char head[0x1c];
    int span;          // +0x1c
    float floor;       // +0x20
    float ceiling;     // +0x24
    float radius;      // +0x28
    float cosine;      // +0x2c
    float gain;        // +0x30
    unsigned char gap[0x38 - 0x34];
    float previous;    // +0x38
    float older;       // +0x3c
};

int ResonatorCase() {
    using Fn = void(void*, int, const float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00824b00);

    // Затвор берётся с обеих сторон: набор нарочно содержит и проходящие
    // тройки, и заваленные каждой из трёх проверок по отдельности, и
    // не-числовые — на них оригинал уходит в обход, и всякая запись через
    // отрицание отправила бы их в фильтр.
    const float nan = __builtin_nanf("");
    const float inf = __builtin_inff();
    static const struct { int span; float floor, ceiling, radius, cosine, gain; }
    kSetups[] = {
        {  64,  1.0f,   1.0f,  0.9f,   0.5f,   1.0f},   // проходит
        { 256,  4.0f,   8.0f,  0.99f,  0.7f,   0.5f},   // проходит
        {   0,  1.0f,   1.0f,  0.9f,   0.5f,   1.0f},   // валит первую
        { 128,  0.0f,   1.0f,  0.9f,   0.5f,   1.0f},   // валит вторую
        { 128, 90.0f,   1.0f,  0.9f,   0.5f,   1.0f},   // валит третью
        { 128, -1.0f,   1.0f,  0.9f,   0.5f,   1.0f},   // отрицательный пол
        { 128,  1.0f,    nan,  0.9f,   0.5f,   1.0f},   // не-число в первой
        { 128,   nan,   1.0f,  0.9f,   0.5f,   1.0f},   // не-число во второй
        { 128,  1.0f,   1.0f,   nan,   0.5f,   1.0f},   // не-число в теле
        { 128,  1.0f,   1.0f,  0.9f,    inf,   1.0f},   // бесконечность
        {  -8,  1.0f,   1.0f,  0.9f,   0.5f,   1.0f},   // отрицательная длина
        { 512,  0.1f,   0.3f,  0.35f,  0.7f,   0.9f},   // десятичные доли
        {1024,  1e-30f, 1e-30f, 0.999f, 0.9999f, 1.0f}, // почти денормальный
    };

    static const float kFeed[] = {
        0.1f,  -0.3f,  0.7f,   0.35f,   1e-30f, -1e-30f,
        0.30000001f,   0.3f,   1.0f,   -1.0f,   0.0f,   -0.0f,
        16777216.0f,   16777217.0f,     1e-45f,  123.456f,
    };

    int bad = 0;
    for (unsigned p = 0; p < sizeof(kSetups) / sizeof(kSetups[0]); ++p) {
        for (int count = 0; count <= 12; ++count) {
            float feed[16];
            float ourOut[16];
            float theirOut[16];
            for (unsigned i = 0; i < 16; ++i) {
                feed[i] = kFeed[(i + p) % (sizeof(kFeed) / sizeof(kFeed[0]))];
            }
            memset(ourOut, 0xa5, sizeof(ourOut));
            memcpy(theirOut, ourOut, sizeof(ourOut));

            Pole ours;
            Pole theirs;
            memset(&ours, 0, sizeof(ours));
            ours.span = kSetups[p].span;
            ours.floor = kSetups[p].floor;
            ours.ceiling = kSetups[p].ceiling;
            ours.radius = kSetups[p].radius;
            ours.cosine = kSetups[p].cosine;
            ours.gain = kSetups[p].gain;
            ours.previous = 0.25f;
            ours.older = -0.125f;
            memcpy(&theirs, &ours, sizeof(ours));

            nfs::diff::ResetCoprocessor();
            nfs::audio::ApplyResonator_824b00(&ours, count, feed, ourOut);
            nfs::diff::ResetCoprocessor();
            original(&theirs, count, feed, theirOut);

            char what[64];
            snprintf(what, sizeof(what), "pole[%u,%d].out", p, count);
            bad += nfs::diff::CompareWords(what, ourOut, theirOut, sizeof(ourOut));
            snprintf(what, sizeof(what), "pole[%u,%d].self", p, count);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00824889, "MixFeedbackTaps_824889", MixFeedbackCase);
NFS_DIFF_CASE(0x00824b00, "ApplyResonator_824b00", ResonatorCase);
