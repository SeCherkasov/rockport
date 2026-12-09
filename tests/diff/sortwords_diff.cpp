#include <stdio.h>

#include "case.h"
#include "core/original.h"

// Разборы для сортирующей полосы src/game/world/legacy/controller.cpp.
//
// Обе функции чистые: работают только с переданным отрезком четырёхбайтовых
// знаковых элементов, наружу образа не ходят и глобалей не читают. Каждая
// зовёт по одному помощнику внутри образа — медиану трёх у 0x0072E570 и
// просеивание у 0x0072E750, — и оба помощника разложены в стенде вместе со
// всем остальным.
//
// Сверять их стоит именно стендом. Сортировка ломается тихо: перевёрнутое
// сравнение или сдвинутая на элемент граница дают массив, который выглядит
// упорядоченным на удобных входах и рассыпается на равных элементах. Ни одна
// механическая проверка этого не видит — операнд `ret` сходится, адреса
// сходятся, границы записи сходятся.
//
// Отсюда и набор входов. Равные элементы здесь главное: разбиение растит
// вокруг опоры **прогон равных** и меняет их местами, а не оставляет на
// месте, поэтому массив из одного значения, массив из двух значений и массив
// с длинным плато проходят по веткам, которых случайные числа не задевают.
// Рядом с ними — уже упорядоченный, обратный, пила и длины от двух до
// двенадцати: у разбиения три места, где граница считается от середины, и
// чётность длины их различает.
//
// Куча подаётся только настоящая: 0x0072E750 снимает вершину и просеивает
// остаток, и на массиве, кучей не являющемся, обе стороны уходят читать за
// границу одинаково неверно. Убывающий массив — куча по построению, массив из
// равных — тоже, а остальные собираются просеиванием здесь же.

namespace nfs::world {
struct Pivot {
    int* first;
    int* second;
};
Pivot* Partition_72e570(Pivot* result, int* first, int* last);
void PopHeap_72e750(int* first, int* last);
}  // namespace nfs::world

namespace {

using PartitionFn = nfs::world::Pivot*(nfs::world::Pivot*, int*, int*);
using RangeFn = void(int*, int*);

const int kMaxCount = 12;

// Один образец: длина и элементы. Значения нарочно тесные -- на широком
// разбросе равных не бывает, а вся тонкость разбиения в них.
struct Sample {
    int count;
    int values[kMaxCount];
};

const Sample kSamples[] = {
    {2, {0, 0}},
    {2, {1, 0}},
    {2, {0, 1}},
    {3, {1, 1, 1}},
    {3, {2, 1, 3}},
    {3, {3, 1, 2}},
    {4, {1, 1, 0, 0}},
    {4, {0, 1, 0, 1}},
    {5, {2, 2, 2, 2, 2}},
    {5, {1, 2, 1, 2, 1}},
    {5, {5, 4, 3, 2, 1}},
    {5, {1, 2, 3, 4, 5}},
    {6, {3, 1, 3, 1, 3, 1}},
    {6, {0, 0, 0, 1, 0, 0}},
    {7, {4, 4, 4, 1, 4, 4, 4}},
    {7, {1, 7, 2, 6, 3, 5, 4}},
    {8, {2, 2, 1, 1, 3, 3, 2, 2}},
    {8, {-1, 0, -1, 0, -1, 0, -1, 0}},
    {9, {9, 8, 7, 6, 5, 4, 3, 2, 1}},
    {9, {1, 1, 1, 1, 1, 1, 1, 1, 1}},
    {10, {5, 3, 5, 3, 5, 3, 5, 3, 5, 3}},
    {11, {0, 1, 2, 1, 0, 1, 2, 1, 0, 1, 2}},
    {12, {6, 6, 6, 6, 5, 5, 5, 5, 4, 4, 4, 4}},
    {12, {1, 12, 2, 11, 3, 10, 4, 9, 5, 8, 6, 7}},
};

const unsigned kSampleCount = sizeof kSamples / sizeof kSamples[0];

// Просеивание вниз -- ровно то, чем стандартная библиотека делает кучу.
// Написано здесь, а не взято у подмены, чтобы вход не зависел от того, что
// проверяется.
void SiftDown(int* data, int hole, int count) {
    const int value = data[hole];
    for (;;) {
        int child = 2 * hole + 1;
        if (child >= count) {
            break;
        }
        if (child + 1 < count && data[child] < data[child + 1]) {
            ++child;
        }
        if (!(value < data[child])) {
            break;
        }
        data[hole] = data[child];
        hole = child;
    }
    data[hole] = value;
}

void MakeHeap(int* data, int count) {
    for (int hole = count / 2 - 1; hole >= 0; --hole) {
        SiftDown(data, hole, count);
    }
}

int PartitionCase() {
    PartitionFn* const theirs =
        reinterpret_cast<PartitionFn*>(0x0072e570u);
    int bad = 0;
    for (unsigned s = 0; s < kSampleCount; ++s) {
        const Sample& sample = kSamples[s];
        int ourData[kMaxCount];
        int theirData[kMaxCount];
        for (int i = 0; i < sample.count; ++i) {
            ourData[i] = sample.values[i];
            theirData[i] = sample.values[i];
        }

        nfs::world::Pivot ourPivot = {nullptr, nullptr};
        nfs::world::Pivot theirPivot = {nullptr, nullptr};
        nfs::world::Pivot* const ourAnswer = nfs::world::Partition_72e570(
            &ourPivot, ourData, ourData + sample.count);
        nfs::world::Pivot* const theirAnswer =
            theirs(&theirPivot, theirData, theirData + sample.count);

        // Указатели сравнивать как байты нельзя -- буферы разные. Сравнивается
        // то, что от них остаётся осмысленным: смещение в элементах.
        const int ourLow = static_cast<int>(ourPivot.first - ourData);
        const int ourHigh = static_cast<int>(ourPivot.second - ourData);
        const int theirLow = static_cast<int>(theirPivot.first - theirData);
        const int theirHigh = static_cast<int>(theirPivot.second - theirData);
        const int ourSlot[2] = {ourLow, ourHigh};
        const int theirSlot[2] = {theirLow, theirHigh};

        bad += nfs::diff::CompareWords("partition/bounds", ourSlot, theirSlot,
                                       sizeof ourSlot);
        bad += nfs::diff::CompareWords(
            "partition/data", ourData, theirData,
            static_cast<unsigned>(sample.count) * sizeof(int));
        if (ourAnswer != &ourPivot || theirAnswer != &theirPivot) {
            printf("    partition/result: слот-ответ не тот, что передан\n");
            ++bad;
        }
    }
    return bad;
}

int PopHeapCase() {
    RangeFn* const theirs = reinterpret_cast<RangeFn*>(0x0072e750u);
    int bad = 0;
    for (unsigned s = 0; s < kSampleCount; ++s) {
        const Sample& sample = kSamples[s];
        if (sample.count < 2) {
            continue;
        }
        int ourData[kMaxCount];
        int theirData[kMaxCount];
        for (int i = 0; i < sample.count; ++i) {
            ourData[i] = sample.values[i];
        }
        MakeHeap(ourData, sample.count);
        for (int i = 0; i < sample.count; ++i) {
            theirData[i] = ourData[i];
        }

        nfs::world::PopHeap_72e750(ourData, ourData + sample.count);
        theirs(theirData, theirData + sample.count);

        bad += nfs::diff::CompareWords(
            "popheap/data", ourData, theirData,
            static_cast<unsigned>(sample.count) * sizeof(int));
    }
    return bad;
}

NFS_DIFF_CASE(0x0072e570, "Partition_72e570", PartitionCase);
NFS_DIFF_CASE(0x0072e750, "PopHeap_72e750", PopHeapCase);

}  // namespace
