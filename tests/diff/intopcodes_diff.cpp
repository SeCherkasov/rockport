#include <string.h>

#include "case.h"
#include "twin.h"

// Разбор двенадцати целочисленных обработчиков опкодной таблицы 0x0090BC60.
//
// Все двенадцать чистые: наружу не ходят, глобалей не читают, работают только
// с переданной записью. Поэтому сверяются здесь целиком, а не прогоном.
//
// Набор входов держит три вещи. Первая — знак и границы: INT_MIN, INT_MAX,
// нули и единицы с обоими знаками, потому что все сравнения знаковые, а
// умножение и сложение переполняются. Второе — делитель: ноль (у оригинала
// свой сторож) и -1 при делимом INT_MIN сюда не идёт, потому что там
// оригинал ловит исключение сопроцессора целых, а не отвечает числом. Третье —
// счётчик: он байтовый и сравнивается с единицей знаково, поэтому берутся 0,
// 1 и дальше до восьми, и ответ при счётчике меньше двух обязан быть первым
// операндом, а не нулём.

namespace nfs::audio {
int SNDAEMSI_updatemux(void*);
int SNDAEMSI_updatedemux(void*);
int SNDAEMSI_updatemin(void*);
int SNDAEMSI_updatemin2(void*);
int SNDAEMSI_updatemax(void*);
int SNDAEMSI_updatemax2(void*);
int SNDAEMSI_updateadd(void*);
int SNDAEMSI_updateadd2(void*);
int SNDAEMSI_updatesubtract(void*);
int SNDAEMSI_updatemultiply(void*);
int SNDAEMSI_updatedivide(void*);
int RemainderPair_819fa6(void*);
}  // namespace nfs::audio

namespace {

using Fn = int(void*);

const int kInts[] = {0,          1,           -1,        2,
                     -2,         7,           -7,        0x7fffffff,
                     static_cast<int>(0x80000000u), 100, -100, 3};

// Пара: два слова подряд. Запись: байт счётчика, полуслово, а дальше слова.
struct Pair {
    int first;
    int second;
};

struct Record {
    unsigned char count;
    unsigned char pad;
    short mark;
    int slots[10];
};

int ComparePair(const char* what, Fn* ours, unsigned address) {
    Fn* const theirs = reinterpret_cast<Fn*>(address);
    int mismatches = 0;
    for (unsigned a = 0; a < sizeof kInts / sizeof kInts[0]; ++a) {
        for (unsigned b = 0; b < sizeof kInts / sizeof kInts[0]; ++b) {
            // Деление наименьшего слова на -1 оригинал не переживает: `idiv`
            // поднимает переполнение, а сторож у него только на ноль. Пара
            // выброшена из набора, а не обойдена в коде.
            if (kInts[a] == static_cast<int>(0x80000000u) && kInts[b] == -1) {
                continue;
            }
            Pair ourPair = {kInts[a], kInts[b]};
            Pair theirPair = {kInts[a], kInts[b]};
            const int ourAnswer = ours(&ourPair);
            const int theirAnswer = theirs(&theirPair);
            mismatches += nfs::diff::CompareWords(what, &ourAnswer,
                                                 &theirAnswer, sizeof ourAnswer);
            mismatches += nfs::diff::CompareWords(what, &ourPair, &theirPair,
                                                 sizeof ourPair);
        }
    }
    return mismatches;
}

void FillRecord(Record& record, unsigned char count, short mark, unsigned seed) {
    memset(&record, 0, sizeof record);
    record.count = count;
    record.mark = mark;
    for (unsigned index = 0; index < 10; ++index) {
        record.slots[index] = kInts[(seed + index) % 12];
    }
}

int CompareCounted(const char* what, Fn* ours, unsigned address) {
    Fn* const theirs = reinterpret_cast<Fn*>(address);
    int mismatches = 0;
    for (unsigned count = 0; count <= 8; ++count) {
        for (unsigned seed = 0; seed < 12; ++seed) {
            Record ourRecord;
            Record theirRecord;
            FillRecord(ourRecord, static_cast<unsigned char>(count), 0, seed);
            FillRecord(theirRecord, static_cast<unsigned char>(count), 0, seed);
            const int ourAnswer = ours(&ourRecord);
            const int theirAnswer = theirs(&theirRecord);
            mismatches += nfs::diff::CompareWords(what, &ourAnswer,
                                                 &theirAnswer, sizeof ourAnswer);
            mismatches += nfs::diff::CompareWords(what, &ourRecord,
                                                 &theirRecord, sizeof ourRecord);
        }
    }
    return mismatches;
}

// У двух последних запись длиннее и есть своё состояние: индекс приходит
// словом по +0x04, а помеченный слот -- полусловом по +0x02. Поэтому набор
// гоняет индексы за обе границы и метку в том числе отрицательную, а
// сравнивается вся запись, а не только ответ.
int CompareIndexed(const char* what, Fn* ours, unsigned address) {
    Fn* const theirs = reinterpret_cast<Fn*>(address);
    int mismatches = 0;
    const short marks[] = {0, 1, 2, 5, -1};
    for (unsigned count = 0; count <= 6; ++count) {
        for (int index = -2; index <= 8; ++index) {
            for (unsigned m = 0; m < sizeof marks / sizeof marks[0]; ++m) {
                Record ourRecord;
                Record theirRecord;
                FillRecord(ourRecord, static_cast<unsigned char>(count),
                           marks[m], count + 1);
                FillRecord(theirRecord, static_cast<unsigned char>(count),
                           marks[m], count + 1);
                ourRecord.slots[0] = index;
                theirRecord.slots[0] = index;
                const int ourAnswer = ours(&ourRecord);
                const int theirAnswer = theirs(&theirRecord);
                mismatches += nfs::diff::CompareWords(
                    what, &ourAnswer, &theirAnswer, sizeof ourAnswer);
                mismatches += nfs::diff::CompareWords(
                    what, &ourRecord, &theirRecord, sizeof ourRecord);
            }
        }
    }
    return mismatches;
}

int IntOpcodesCase() {
    int mismatches = 0;
    mismatches += ComparePair("add", nfs::audio::SNDAEMSI_updateadd2, 0x00819f73u);
    mismatches +=
        ComparePair("sub", nfs::audio::SNDAEMSI_updatesubtract, 0x00819f7du);
    mismatches +=
        ComparePair("mul", nfs::audio::SNDAEMSI_updatemultiply, 0x00819f87u);
    mismatches +=
        ComparePair("div", nfs::audio::SNDAEMSI_updatedivide, 0x00819f92u);
    mismatches +=
        ComparePair("mod", nfs::audio::RemainderPair_819fa6, 0x00819fa6u);
    mismatches +=
        ComparePair("min2", nfs::audio::SNDAEMSI_updatemin2, 0x00819ec5u);
    mismatches +=
        ComparePair("max2", nfs::audio::SNDAEMSI_updatemax2, 0x00819efbu);
    mismatches +=
        CompareCounted("sum", nfs::audio::SNDAEMSI_updateadd, 0x00819f57u);
    mismatches += CompareCounted("minN", nfs::audio::SNDAEMSI_updatemin,
                                 0x00819e9fu);
    mismatches += CompareCounted("maxN", nfs::audio::SNDAEMSI_updatemax,
                                 0x00819ed5u);
    mismatches +=
        CompareIndexed("pick", nfs::audio::SNDAEMSI_updatemux, 0x00819e57u);
    mismatches += CompareIndexed(
        "store", nfs::audio::SNDAEMSI_updatedemux, 0x00819e71u);
    return mismatches;
}

}  // namespace

NFS_DIFF_CASE(0x00819e57, "IntOpcodes_819e57", IntOpcodesCase);
