#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x00650F10 — пересекаются ли две коробки, не поглощая друг друга.
//
// Функция чистая: обе коробки лежат в памяти стенда, наружу она уходит
// единственным вызовом 0x00650EC0, который в стенде исполняется оригиналом с
// обеих сторон.
//
// Проверяется прежде всего полярность шести сравнений. Три из них оригинал
// читает маской 0x5, три — маской 0x41, и на не-числе эти маски расходятся:
// первая уводит «несравнимы» вместе с «больше» и «равно», вторая оставляет на
// своей ветви одно «больше». Поэтому в наборе есть не-число в каждой из
// двенадцати величин по отдельности — расхождение здесь видно только так.
//
// Второе — границы: коробки берутся вплотную (касание гранью), с нулевой
// полушириной, вложенные одна в другую в обе стороны и совпадающие; последний
// случай отличает «пересекаются» от «поглощает», потому что при равенстве
// сравнение `<` у 0x00650EC0 ложно, и ни одна не считается вложенной.

namespace nfs::math {
int NFS_THISCALL BoxesCross(const void* self, const void* other);
}  // namespace nfs::math

namespace {

struct Box {
    float centre[3];
    float pad;
    float extent[3];
    float tail;
};

void Set(Box& box, float cx, float cy, float cz, float ex, float ey, float ez) {
    box.centre[0] = cx;
    box.centre[1] = cy;
    box.centre[2] = cz;
    box.pad = 0.0f;
    box.extent[0] = ex;
    box.extent[1] = ey;
    box.extent[2] = ez;
    box.tail = 0.0f;
}

int BoxesCrossCase() {
    using Fn = int NFS_THISCALL(const void*, const void*);
    Fn* const theirs = reinterpret_cast<Fn*>(0x00650f10u);

    // Значения: ноль и единицы для касания гранью, доли для обычного
    // перекрытия, крупное число для полного поглощения, не-число и
    // бесконечности для полярности.
    const float kCoords[] = {0.0f,          1.0f,   2.0f,  -1.5f,
                             0.5f,          10.0f,  0.25f, 3.0f};
    const float kExtents[] = {0.0f, 0.5f, 1.0f, 2.0f, 8.0f, 0.125f};

    int mismatches = 0;

    for (unsigned a = 0; a < sizeof kCoords / sizeof kCoords[0]; ++a) {
        for (unsigned b = 0; b < sizeof kExtents / sizeof kExtents[0]; ++b) {
            for (unsigned c = 0; c < sizeof kCoords / sizeof kCoords[0]; ++c) {
                for (unsigned e = 0; e < sizeof kExtents / sizeof kExtents[0];
                     ++e) {
                    Box first;
                    Box second;
                    Set(first, kCoords[a], kCoords[(a + 3) % 8],
                        kCoords[(a + 5) % 8], kExtents[b],
                        kExtents[(b + 1) % 6], kExtents[(b + 2) % 6]);
                    Set(second, kCoords[c], kCoords[(c + 2) % 8],
                        kCoords[(c + 6) % 8], kExtents[e],
                        kExtents[(e + 3) % 6], kExtents[(e + 4) % 6]);

                    const int ours = nfs::math::BoxesCross(&first, &second);
                    const int them = theirs(&first, &second);
                    mismatches += nfs::diff::CompareWords("сетка", &ours, &them,
                                                          sizeof ours);
                }
            }
        }
    }

    // Не-число и бесконечность — по одной величине за раз, чтобы расхождение
    // указывало на конкретное сравнение, а не на всю функцию.
    const float kOdd[] = {nfs::diff::kNaN, nfs::diff::kSignallingNaN,
                          nfs::diff::kInf, nfs::diff::kNegInf,
                          nfs::diff::kNegZero};
    for (unsigned which = 0; which < 12; ++which) {
        for (unsigned odd = 0; odd < sizeof kOdd / sizeof kOdd[0]; ++odd) {
            Box first;
            Box second;
            Set(first, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
            Set(second, 1.5f, 0.5f, -0.5f, 0.75f, 2.0f, 0.25f);

            float* const fields[12] = {
                &first.centre[0],  &first.centre[1],  &first.centre[2],
                &first.extent[0],  &first.extent[1],  &first.extent[2],
                &second.centre[0], &second.centre[1], &second.centre[2],
                &second.extent[0], &second.extent[1], &second.extent[2]};
            *fields[which] = kOdd[odd];

            const int ours = nfs::math::BoxesCross(&first, &second);
            const int them = theirs(&first, &second);
            mismatches +=
                nfs::diff::CompareWords("особое", &ours, &them, sizeof ours);
        }
    }

    // Совпадающие коробки, вложенные в обе стороны и касающиеся гранью.
    const float kPairs[][12] = {
        {0, 0, 0, 1, 1, 1, 0, 0, 0, 1, 1, 1},
        {0, 0, 0, 2, 2, 2, 0, 0, 0, 1, 1, 1},
        {0, 0, 0, 1, 1, 1, 0, 0, 0, 2, 2, 2},
        {0, 0, 0, 1, 1, 1, 2, 0, 0, 1, 1, 1},
        {0, 0, 0, 1, 1, 1, 2.5f, 0, 0, 1, 1, 1},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    };
    for (unsigned index = 0; index < sizeof kPairs / sizeof kPairs[0];
         ++index) {
        const float* p = kPairs[index];
        Box first;
        Box second;
        Set(first, p[0], p[1], p[2], p[3], p[4], p[5]);
        Set(second, p[6], p[7], p[8], p[9], p[10], p[11]);
        const int ours = nfs::math::BoxesCross(&first, &second);
        const int them = theirs(&first, &second);
        mismatches +=
            nfs::diff::CompareWords("граница", &ours, &them, sizeof ours);
    }

    return mismatches;
}

}  // namespace

NFS_DIFF_CASE(0x00650f10, "BoxesCross", BoxesCrossCase);
