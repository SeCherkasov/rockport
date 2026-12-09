#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x004B0120 -- cPathLine::Update, шаг пути по участкам.
//
// Тело общее для музыки (уровень пандуса в SFXObj_PFEATrax), турбины и
// компрессии двигателя. 27 сентября 2026 в нём нашёлся промах смещения:
// конец участка читался по +0x30+i*4 вместо +0x34+i*4, то есть интерполяция
// шла к концу предыдущего участка. Ни одна механическая проверка его не
// видела -- смещение поля сверяет только стенд.
//
// Раскладка объекта (по оригиналу): +0x00 пройдено, +0x04+i*4 длина участка,
// +0x1C+i*4 начало, +0x34+i*4 конец, +0x4C+i байт «начало от конца
// предыдущего», +0x54+i*4 форма, +0x6C число участков, +0x70 текущий,
// +0x74 значение пути, +0x78 байт «путь пройден».
//
// Формы: 1 и 2 -- квадратичные, 5 -- через таблицу 0x004E42A0 (она читает
// только образ), прочие -- прямая. Шаг и длина берутся из особых значений и
// неудобных долей: округление посреди цепочки иначе не слышно.

namespace nfs::audio {
void NFS_THISCALL StepStages_4b0120(void* self, float step);
}  // namespace nfs::audio

namespace {

using StepFn = void NFS_THISCALL(void*, float);

const float kSteps[] = {
    0.0f,  nfs::diff::kNegZero, 0.1f,  0.3f, 0.7f, 1.0f, 2.5f, -0.35f,
    11.0f, 1e-30f,              1e30f, nfs::diff::kInf, nfs::diff::kNaN,
};
const unsigned kStepCount = sizeof(kSteps) / sizeof(kSteps[0]);

const float kLengths[] = {1.0f, 0.3f, 2.5f, 0.0f, 4.4703f};
const unsigned kLengthCount = sizeof(kLengths) / sizeof(kLengths[0]);

const int kShapes[] = {0, 1, 2, 5, 3};
const unsigned kShapeCount = sizeof(kShapes) / sizeof(kShapes[0]);

void Put(unsigned char* object, unsigned offset, float value) {
    memcpy(object + offset, &value, sizeof value);
}

void PutWord(unsigned char* object, unsigned offset, unsigned value) {
    memcpy(object + offset, &value, sizeof value);
}

void Build(unsigned char* object, unsigned count, unsigned index, int shape,
           float length, float done, unsigned char carry) {
    memset(object, 0xa5, 0x80);
    Put(object, 0x0, done);
    for (unsigned i = 0; i < 6; ++i) {
        Put(object, 0x04 + i * 4, i == index ? length : 1.5f + 0.1f * i);
        Put(object, 0x1c + i * 4, -0.7f + 0.3f * i);
        Put(object, 0x34 + i * 4, 3.3f - 0.9f * i);
        PutWord(object, 0x54 + i * 4,
                static_cast<unsigned>(i == index ? shape : 0));
    }
    for (unsigned i = 0; i < 8; ++i) {
        object[0x4c + i] = carry;
    }
    PutWord(object, 0x6c, count);
    PutWord(object, 0x70, index);
    Put(object, 0x74, 0.25f);
    object[0x78] = 0;
}

int PathLineCase() {
    StepFn* const original = nfs::OriginalAt<StepFn>(0x004b0120);

    int bad = 0;
    unsigned label = 0;
    for (unsigned count = 1; count <= 3; ++count) {
        for (unsigned index = 0; index < count; ++index) {
            for (unsigned s = 0; s < kShapeCount; ++s) {
                for (unsigned l = 0; l < kLengthCount; ++l) {
                    for (unsigned t = 0; t < kStepCount; ++t) {
                        for (unsigned char carry = 0; carry < 2; ++carry) {
                            unsigned char ours[0x80];
                            unsigned char theirs[0x80];
                            const float done = 0.1f * static_cast<float>(l);
                            Build(ours, count, index, kShapes[s],
                                  kLengths[l], done, carry);
                            Build(theirs, count, index, kShapes[s],
                                  kLengths[l], done, carry);

                            nfs::diff::ResetCoprocessor();
                            nfs::audio::StepStages_4b0120(ours, kSteps[t]);
                            nfs::diff::ResetCoprocessor();
                            original(theirs, kSteps[t]);

                            char what[64];
                            snprintf(what, sizeof(what), "pathline[%u]",
                                     label++);
                            bad += nfs::diff::CompareWords(what, ours, theirs,
                                                           sizeof(ours));
                        }
                    }
                }
            }
        }
    }

    // A finished path (+0x78 set) and an empty one (+0x6C zero).
    for (unsigned finished = 0; finished < 2; ++finished) {
        unsigned char ours[0x80];
        unsigned char theirs[0x80];
        Build(ours, finished ? 2u : 0u, 0, 1, 1.0f, 0.5f, 0);
        Build(theirs, finished ? 2u : 0u, 0, 1, 1.0f, 0.5f, 0);
        ours[0x78] = static_cast<unsigned char>(finished);
        theirs[0x78] = static_cast<unsigned char>(finished);
        nfs::diff::ResetCoprocessor();
        nfs::audio::StepStages_4b0120(ours, 0.3f);
        nfs::diff::ResetCoprocessor();
        original(theirs, 0.3f);
        bad += nfs::diff::CompareWords("pathline.stopped", ours, theirs,
                                       sizeof(ours));
    }
    return bad;
}

NFS_DIFF_CASE(0x004b0120, "cPathLine::Update", PathLineCase);

}  // namespace
