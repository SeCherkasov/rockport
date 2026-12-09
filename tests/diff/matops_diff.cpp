#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"

// Разборы для src/game/math/legacy/matops.cpp.

namespace nfs::math {

void ChangeBasis(float* result, const float* source);
bool PointInsideTriangle(const float* point, const float* first,
                         const float* second, const float* third);

}  // namespace nfs::math

namespace {

using ChangeBasisFn = void(float*, const float*);
using InsideFn = bool(const float*, const float*, const float*, const float*);

// Четыре набора: целые по возрастанию (по ним сразу видно, какое поле откуда
// пришло), отрицательные с половинками, набор с нулями и повторами и набор
// без всякого порядка.
void Seeds(float out[4][16]) {
    for (int index = 0; index < 16; ++index) {
        out[0][index] = static_cast<float>(index + 1);
        out[1][index] = -static_cast<float>(index + 1) * 0.5f;
        out[2][index] = (index % 3 == 0)
                            ? 0.0f
                            : static_cast<float>(index * 17 % 7) - 3.0f;
        out[3][index] =
            static_cast<float>((index * 2654435761u) % 1000) / 7.0f - 71.0f;
    }
}

// Смена основы. Ответ может быть той самой матрицей, из которой он делается,
// и один из трёх вызывающих так и делает, поэтому проверяются все положения
// ответа относительно источника: раздельные буферы, вызов на месте и все
// четырнадцать частичных наложений между ними. Оригинал переживает каждое из
// них по-своему — тем, в каком порядке читает строки, — и наша реализация
// обязана переживать их так же.
int ChangeBasisCase() {
    ChangeBasisFn* const original =
        nfs::OriginalAt<ChangeBasisFn>(0x0045e1a0);

    float seeds[4][16];
    Seeds(seeds);

    int bad = 0;
    for (int seed = 0; seed < 4; ++seed) {
        for (unsigned shift = 0; shift <= 16; ++shift) {
            float ours[32];
            float theirs[32];
            memset(ours, 0, sizeof ours);
            memset(theirs, 0, sizeof theirs);
            memcpy(ours, seeds[seed], sizeof seeds[seed]);
            memcpy(theirs, seeds[seed], sizeof seeds[seed]);

            original(theirs + shift, theirs);
            nfs::math::ChangeBasis(ours + shift, ours);

            char what[64];
            snprintf(what, sizeof what, "набор %d, сдвиг ответа %u", seed,
                     shift);
            bad += nfs::diff::CompareFloats(what, ours, theirs, 32);
        }
    }
    return bad;
}

// Точка против треугольника. Здесь важны не столько обычные положения,
// сколько края: точка ровно на стороне даёт поворот в нуль, а координата,
// которой нет, даёт сравнение, не отвечающее ни «да», ни «нет». Оригинал
// уходит с обоих на один и тот же выход, и путать их нельзя.
int PointInsideTriangleCase() {
    InsideFn* const original = nfs::OriginalAt<InsideFn>(0x005ce080);

    const float notANumber = __builtin_nanf("");

    const float first[3] = {0.0f, 0.0f, 0.0f};
    const float second[3] = {4.0f, 0.0f, 0.0f};
    const float third[3] = {0.0f, 0.0f, 4.0f};

    const float points[][3] = {
        {1.0f, 0.0f, 1.0f},              // внутри
        {3.0f, 0.0f, 3.0f},              // снаружи
        {0.0f, 0.0f, 0.0f},              // в углу
        {2.0f, 0.0f, 0.0f},              // на стороне
        {2.0f, 0.0f, 2.0f},              // на длинной стороне
        {-1.0f, 0.0f, -1.0f},            // снаружи с другой стороны
        {notANumber, 0.0f, 1.0f},        // нет ведущей координаты
        {1.0f, 0.0f, notANumber},        // нет поперечной
        {notANumber, 0.0f, notANumber},  // нет обеих
    };

    int bad = 0;
    for (unsigned index = 0; index < sizeof points / sizeof points[0];
         ++index) {
        const bool theirs = original(points[index], first, second, third);
        const bool ours =
            nfs::math::PointInsideTriangle(points[index], first, second, third);
        if (ours == theirs) { continue; }
        printf("    точка %u (%g, %g): оригинал %s, наша %s\n", index,
               static_cast<double>(points[index][0]),
               static_cast<double>(points[index][2]),
               theirs ? "внутри" : "снаружи", ours ? "внутри" : "снаружи");
        ++bad;
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0045e1a0, "ChangeBasis", ChangeBasisCase);
NFS_DIFF_CASE(0x005ce080, "PointInsideTriangle", PointInsideTriangleCase);

// ------------------------------------------------------------------------
// Остальные функции того же файла. Каждую из них во время поиска чёрного мира
// я подозревал по очереди и снимал подозрение чтением дизассемблера — тем
// самым способом, который на ChangeBasis трижды подряд не сработал. Здесь они
// проверены иначе.

namespace nfs::math {

void NFS_THISCALL AccumulateScaledMatrix(float* self, float scale,
                                         const float* other);
void NFS_THISCALL TransformArray(const float* matrix, int count,
                                 const float* source, float* result);
void NFS_THISCALL PrepareThreeStepBlocks(void* self);
void AddScaledToEach(int count, const float* source, const float* value,
                     float* result);
bool PointInsideOutline(const float* point, int count, const unsigned* indices,
                        const void* vertices);
void ClosestPointOnLine(const float* point, const void* line, float* result);
void NFS_THISCALL GrowBoxByPoint(float* self, const float* point);
void NFS_THISCALL UnpackNormalAndTangent(const unsigned short* self,
                                         float* result);
void NFS_THISCALL UnpackByteIntoSlot(const unsigned char* self, unsigned index,
                                     float* result);
void UnpackColour(unsigned packed, float* result);
void NFS_THISCALL OpenRecordWindow(void* self, const void* base,
                                   unsigned index, const void* header);

}  // namespace nfs::math

namespace {

// Ряд значений, через которые стоит прогнать всё подряд: обычные, ноль,
// отрицательные, очень большое и то, которого нет.
const float kInteresting[] = {1.0f,   -1.0f,      0.0f, -0.0f,
                              0.5f,   -1234.5f,   1e30f, 1e-30f,
                              __builtin_nanf(""), __builtin_inff()};
constexpr unsigned kInterestingCount =
    sizeof kInteresting / sizeof kInteresting[0];

// Заполнить блок значениями из ряда, начиная с заданного места.
void Fill(float* out, unsigned count, unsigned seed) {
    for (unsigned index = 0; index < count; ++index) {
        out[index] = kInteresting[(seed + index * 3) % kInterestingCount];
    }
}

int AccumulateScaledMatrixCase() {
    using Fn = void NFS_THISCALL(float*, float, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00493f50);

    int bad = 0;
    for (unsigned seed = 0; seed < kInterestingCount; ++seed) {
        float ours[16];
        float theirs[16];
        float other[16];
        Fill(ours, 16, seed);
        Fill(other, 16, seed + 5);
        memcpy(theirs, ours, sizeof ours);

        const float scale = kInteresting[seed];
        original(theirs, scale, other);
        nfs::math::AccumulateScaledMatrix(ours, scale, other);

        char what[48];
        snprintf(what, sizeof what, "набор %u", seed);
        bad += nfs::diff::CompareFloats(what, ours, theirs, 16);
    }
    return bad;
}

int TransformArrayCase() {
    using Fn = void NFS_THISCALL(const float*, int, const float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004933e0);

    int bad = 0;
    for (unsigned seed = 0; seed < kInterestingCount; ++seed) {
        // Ноль записей проверяется отдельно: у оригинала это ранний выход, и
        // цикл там снизу, а не сверху.
        for (int count = 0; count <= 3; ++count) {
            float matrix[16];
            float source[9];
            float ours[12];
            float theirs[12];
            Fill(matrix, 16, seed);
            Fill(source, 9, seed + 2);
            memset(ours, 0, sizeof ours);
            memset(theirs, 0, sizeof theirs);

            original(matrix, count, source, theirs);
            nfs::math::TransformArray(matrix, count, source, ours);

            char what[64];
            snprintf(what, sizeof what, "набор %u, записей %d", seed, count);
            bad += nfs::diff::CompareFloats(what, ours, theirs, 12);
        }
    }
    return bad;
}

int PrepareThreeStepBlocksCase() {
    using Fn = void NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00472340);

    int bad = 0;
    for (unsigned seed = 0; seed < kInterestingCount; ++seed) {
        float ours[64];
        float theirs[64];
        Fill(ours, 64, seed);
        memcpy(theirs, ours, sizeof ours);

        original(theirs);
        nfs::math::PrepareThreeStepBlocks(ours);

        char what[48];
        snprintf(what, sizeof what, "набор %u", seed);
        bad += nfs::diff::CompareFloats(what, ours, theirs, 64);
    }
    return bad;
}

int AddScaledToEachCase() {
    using Fn = void(int, const float*, const float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005c72d0);

    int bad = 0;
    for (unsigned seed = 0; seed < kInterestingCount; ++seed) {
        for (int count = 0; count <= 3; ++count) {
            float source[12];
            float value[4];
            float ours[12];
            float theirs[12];
            Fill(source, 12, seed);
            Fill(value, 4, seed + 4);
            // Один из наборов делается так, чтобы четвёртые поля совпали:
            // это другая ветка, и без этого она не проверяется вовсе.
            if (seed % 3 == 0) {
                source[3] = value[3];
                source[7] = value[3];
                source[11] = value[3];
            }
            memset(ours, 0, sizeof ours);
            memset(theirs, 0, sizeof theirs);

            original(count, source, value, theirs);
            nfs::math::AddScaledToEach(count, source, value, ours);

            char what[64];
            snprintf(what, sizeof what, "набор %u, записей %d", seed, count);
            bad += nfs::diff::CompareFloats(what, ours, theirs, 12);
        }
    }
    return bad;
}

int PointInsideOutlineCase() {
    using Fn = bool(const float*, int, const unsigned*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005cfc00);

    // Четыре угла по шестнадцать байт. Обход задаётся указателями, поэтому
    // проверяются оба направления: у выпуклого контура одно из них означает
    // «внутри», другое — «снаружи» для всех точек сразу.
    float vertices[4 * 4];
    memset(vertices, 0, sizeof vertices);
    const float corners[4][2] = {{0.0f, 0.0f}, {4.0f, 0.0f},
                                 {4.0f, 4.0f}, {0.0f, 4.0f}};
    for (unsigned index = 0; index < 4; ++index) {
        vertices[index * 4 + 0] = corners[index][0];
        vertices[index * 4 + 2] = corners[index][1];
    }

    const unsigned forward[4] = {0, 1, 2, 3};
    const unsigned backward[4] = {3, 2, 1, 0};

    const float notANumber = __builtin_nanf("");
    const float points[][3] = {
        {2.0f, 0.0f, 2.0f}, {5.0f, 0.0f, 2.0f}, {0.0f, 0.0f, 0.0f},
        {2.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, -1.0f}, {notANumber, 0.0f, 2.0f},
        {2.0f, 0.0f, notANumber},
    };

    int bad = 0;
    for (unsigned turn = 0; turn < 2; ++turn) {
        const unsigned* indices = turn == 0 ? forward : backward;
        for (unsigned index = 0;
             index < sizeof points / sizeof points[0]; ++index) {
            const bool theirs = original(points[index], 4, indices, vertices);
            const bool ours =
                nfs::math::PointInsideOutline(points[index], 4, indices,
                                              vertices);
            if (ours == theirs) { continue; }
            printf("    обход %u, точка %u: оригинал %s, наша %s\n", turn,
                   index, theirs ? "внутри" : "снаружи",
                   ours ? "внутри" : "снаружи");
            ++bad;
        }
    }
    return bad;
}

int ClosestPointOnLineCase() {
    using Fn = void(const float*, const void*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00767990);

    int bad = 0;
    for (unsigned seed = 0; seed < kInterestingCount; ++seed) {
        float line[8];
        float point[4];
        float ours[4];
        float theirs[4];
        Fill(line, 8, seed);
        Fill(point, 4, seed + 6);
        // Вырожденная линия — оба конца в одной точке: деление на ноль, и
        // ответ есть у обеих сторон, только надо, чтобы он был один и тот же.
        if (seed % 4 == 0) {
            for (unsigned index = 0; index < 4; ++index) {
                line[4 + index] = line[index];
            }
        }
        memset(ours, 0, sizeof ours);
        memset(theirs, 0, sizeof theirs);

        original(point, line, theirs);
        nfs::math::ClosestPointOnLine(point, line, ours);

        char what[48];
        snprintf(what, sizeof what, "набор %u", seed);
        bad += nfs::diff::CompareFloats(what, ours, theirs, 4);
    }
    return bad;
}

int GrowBoxByPointCase() {
    using Fn = void NFS_THISCALL(float*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x006c93a0);

    int bad = 0;
    for (unsigned seed = 0; seed < kInterestingCount; ++seed) {
        float ours[6];
        float theirs[6];
        float point[3];
        Fill(ours, 6, seed);
        Fill(point, 3, seed + 7);
        memcpy(theirs, ours, sizeof ours);

        original(theirs, point);
        nfs::math::GrowBoxByPoint(ours, point);

        char what[48];
        snprintf(what, sizeof what, "набор %u", seed);
        bad += nfs::diff::CompareFloats(what, ours, theirs, 6);
    }
    return bad;
}

int UnpackNormalAndTangentCase() {
    using Fn = void NFS_THISCALL(const unsigned short*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00494820);

    const unsigned short words[][6] = {
        {0, 0, 0, 0, 0, 0},
        {0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff},
        {0x8000, 0x7fff, 1, 0x1234, 0xabcd, 0x00ff},
    };

    int bad = 0;
    for (unsigned index = 0; index < sizeof words / sizeof words[0]; ++index) {
        float ours[6];
        float theirs[6];
        memset(ours, 0, sizeof ours);
        memset(theirs, 0, sizeof theirs);

        original(words[index], theirs);
        nfs::math::UnpackNormalAndTangent(words[index], ours);

        char what[48];
        snprintf(what, sizeof what, "набор %u", index);
        bad += nfs::diff::CompareFloats(what, ours, theirs, 6);
    }
    return bad;
}

int UnpackByteIntoSlotCase() {
    using Fn = void NFS_THISCALL(const unsigned char*, unsigned, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00494c70);

    const unsigned char bytes[][2] = {{0, 0}, {255, 255}, {1, 254}, {128, 127}};

    int bad = 0;
    for (unsigned index = 0; index < sizeof bytes / sizeof bytes[0]; ++index) {
        // Четвёртый номер слота проверяется наравне с тремя названными: у
        // оригинала он попадает в ту же ветку, что и третий.
        for (unsigned slot = 0; slot < 4; ++slot) {
            float ours[4];
            float theirs[4];
            memset(ours, 0, sizeof ours);
            memset(theirs, 0, sizeof theirs);

            original(bytes[index], slot, theirs);
            nfs::math::UnpackByteIntoSlot(bytes[index], slot, ours);

            char what[64];
            snprintf(what, sizeof what, "набор %u, слот %u", index, slot);
            bad += nfs::diff::CompareFloats(what, ours, theirs, 4);
        }
    }
    return bad;
}

int UnpackColourCase() {
    using Fn = void(unsigned, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004fe540);

    const unsigned packed[] = {0u, 0xffffffffu, 0x01020304u, 0x80402010u,
                               0x000000ffu, 0xff000000u};

    int bad = 0;
    for (unsigned index = 0; index < sizeof packed / sizeof packed[0];
         ++index) {
        float ours[4];
        float theirs[4];
        memset(ours, 0, sizeof ours);
        memset(theirs, 0, sizeof theirs);

        original(packed[index], theirs);
        nfs::math::UnpackColour(packed[index], ours);

        char what[48];
        snprintf(what, sizeof what, "%08x", packed[index]);
        bad += nfs::diff::CompareFloats(what, ours, theirs, 4);
    }
    return bad;
}

int OpenRecordWindowCase() {
    using Fn = void NFS_THISCALL(void*, const void*, unsigned, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004a7e60);

    int bad = 0;
    for (unsigned seed = 0; seed < kInterestingCount; ++seed) {
        // Таблица записей по 0x70 байт: нужны те, что под номерами index+1 и
        // index+2, поэтому шесть с запасом.
        float table[6 * 0x70 / 4];
        unsigned header[4] = {0x11111111u + seed, 0x22222222u, 0x33333333u,
                              0x44444444u};
        float ours[32];
        float theirs[32];
        Fill(table, sizeof table / sizeof table[0], seed);
        memset(ours, 0, sizeof ours);
        memset(theirs, 0, sizeof theirs);

        original(theirs, table, 1, header);
        nfs::math::OpenRecordWindow(ours, table, 1, header);

        char what[48];
        snprintf(what, sizeof what, "набор %u", seed);
        bad += nfs::diff::CompareWords(what, ours, theirs, sizeof ours);
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00493f50, "AccumulateScaledMatrix", AccumulateScaledMatrixCase);
NFS_DIFF_CASE(0x004933e0, "TransformArray", TransformArrayCase);
NFS_DIFF_CASE(0x00472340, "PrepareThreeStepBlocks", PrepareThreeStepBlocksCase);
NFS_DIFF_CASE(0x005c72d0, "AddScaledToEach", AddScaledToEachCase);
NFS_DIFF_CASE(0x005cfc00, "PointInsideOutline", PointInsideOutlineCase);
NFS_DIFF_CASE(0x00767990, "ClosestPointOnLine", ClosestPointOnLineCase);
NFS_DIFF_CASE(0x006c93a0, "GrowBoxByPoint", GrowBoxByPointCase);
NFS_DIFF_CASE(0x00494820, "UnpackNormalAndTangent", UnpackNormalAndTangentCase);
NFS_DIFF_CASE(0x00494c70, "UnpackByteIntoSlot", UnpackByteIntoSlotCase);
NFS_DIFF_CASE(0x004fe540, "UnpackColour", UnpackColourCase);
NFS_DIFF_CASE(0x004a7e60, "OpenRecordWindow", OpenRecordWindowCase);
