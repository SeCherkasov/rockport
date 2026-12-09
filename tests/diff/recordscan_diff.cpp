#include <string.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор трёх обходов массива записей фиксированного размера.
//
// Все три чистые: наружу не ходят, глобалей не читают, работают только с
// переданным объектом и переданным курсором. Поэтому сверяются здесь целиком.
//
// Набор входов держит четыре вещи, и каждая закрывает свою ветку.
//
// Первое — курсор за обе границы массива. Оригинал двигает его ДО того, как
// посмотрит, и сравнивает беззнаково (`jae`), поэтому берутся: адрес перед
// первой записью (обычное начало обхода), середина, последняя запись и адрес
// за концом. Последний важен отдельно: при знаковом сравнении он дал бы ещё
// один виток.
//
// Второе — пустой массив. Счётчик ноль означает, что конец равен началу, и
// первый же шаг обязан отдать ноль.
//
// Третье — оба фильтра порознь и вместе. У `0x005DDA70` первый фильтр
// сравнивает байт `+0x8` с 2 и 3, поэтому в записи лежат 0..4; у `0x005E4770`
// он берёт бит 1 байта `+0x0`, поэтому лежат все восемь младших сочетаний.
// Метка сравнивается с полусловом без знака, и в наборе есть 0xFFFF: как
// беззнаковое оно 65 535, и совпасть с ним может только такая же метка.
//
// Четвёртое — заливка. У `0x0041DD40` источник не двигается, поэтому набор
// проверяет именно это: после заливки все записи обязаны быть одинаковыми.
// Счётчик ноль и указатель-ноль берутся отдельно, потому что сторож на них у
// оригинала стои́т в разных местах — первый до цикла, второй внутри.

namespace nfs::race {
void* NFS_THISCALL NextMatchingRecord_5dda70(void*, void*, unsigned char, int);
void* NFS_THISCALL NextMatchingEntry_5e4770(void*, void*, unsigned char, int);
}  // namespace nfs::race

namespace nfs::stl {
void* FillRecords_41dd40(void*, unsigned, const void*);
}  // namespace nfs::stl

namespace {

using ScanFn = void* NFS_THISCALL(void*, void*, unsigned char, int);
using FillFn = void*(void*, unsigned, const void*);

const unsigned kRecordBytes = 0x14;
const unsigned kRecords = 6;

// Объект-владелец: массив описан парой «счётчик, база». Смещения у двух
// обходов разные, поэтому объект держит обе пары, а какую читать — решает
// сама функция.
struct Owner {
    unsigned char head[0xc0];
};

struct Bank {
    unsigned char bytes[kRecords * kRecordBytes];
};

void FillBank(Bank& bank, unsigned seed) {
    for (unsigned index = 0; index < kRecords; ++index) {
        unsigned char* const record = bank.bytes + index * kRecordBytes;
        for (unsigned k = 0; k < kRecordBytes; ++k) {
            record[k] = static_cast<unsigned char>(seed * 7 + index * 3 + k);
        }
        // Байт вида у первого обхода и битовое поле у второго ставятся
        // осмысленными, а не случайными: иначе первый фильтр почти всегда
        // отказывает и вторая ветка не проверяется вовсе.
        record[0x8] = static_cast<unsigned char>((seed + index) % 5);
        record[0x0] = static_cast<unsigned char>((seed + index) % 8);
        const unsigned short label =
            static_cast<unsigned short>((index + seed) % 4 == 3 ? 0xffff
                                                                : index + 1);
        memcpy(record + 0xa, &label, sizeof label);
        memcpy(record + 0x2, &label, sizeof label);
    }
}

int CompareScan(const char* what, ScanFn* ours, unsigned address,
                unsigned countAt, unsigned baseAt) {
    ScanFn* const theirs = reinterpret_cast<ScanFn*>(address);
    const int labels[] = {0, 1, 2, 4, 0xffff, 7};
    int mismatches = 0;

    for (unsigned count = 0; count <= kRecords; ++count) {
        for (unsigned seed = 0; seed < 4; ++seed) {
            Bank ourBank;
            Bank theirBank;
            FillBank(ourBank, seed);
            FillBank(theirBank, seed);

            Owner ourOwner;
            Owner theirOwner;
            memset(&ourOwner, 0, sizeof ourOwner);
            memset(&theirOwner, 0, sizeof theirOwner);
            unsigned char* const ourBase = ourBank.bytes;
            unsigned char* const theirBase = theirBank.bytes;
            memcpy(ourOwner.head + countAt, &count, sizeof count);
            memcpy(theirOwner.head + countAt, &count, sizeof count);
            memcpy(ourOwner.head + baseAt, &ourBase, sizeof ourBase);
            memcpy(theirOwner.head + baseAt, &theirBase, sizeof theirBase);

            for (int step = -1; step <= static_cast<int>(kRecords); ++step) {
                unsigned char* const ourCursor =
                    ourBase + step * static_cast<int>(kRecordBytes);
                unsigned char* const theirCursor =
                    theirBase + step * static_cast<int>(kRecordBytes);
                for (unsigned f = 0; f < 2; ++f) {
                    for (unsigned l = 0;
                         l < sizeof labels / sizeof labels[0]; ++l) {
                        void* const ourAnswer = ours(
                            &ourOwner, ourCursor,
                            static_cast<unsigned char>(f), labels[l]);
                        void* const theirAnswer = theirs(
                            &theirOwner, theirCursor,
                            static_cast<unsigned char>(f), labels[l]);
                        // Указатели у двух сторон разные по построению —
                        // массивы лежат в разных местах, — поэтому
                        // сравнивается смещение от базы, а «ничего не нашёл»
                        // отдельным значением.
                        const int ourOffset =
                            ourAnswer == 0
                                ? -1
                                : static_cast<int>(
                                      static_cast<unsigned char*>(ourAnswer) -
                                      ourBase);
                        const int theirOffset =
                            theirAnswer == 0
                                ? -1
                                : static_cast<int>(
                                      static_cast<unsigned char*>(theirAnswer) -
                                      theirBase);
                        mismatches += nfs::diff::CompareWords(
                            what, &ourOffset, &theirOffset, sizeof ourOffset);
                    }
                }
            }
            mismatches += nfs::diff::CompareWords(what, &ourBank, &theirBank,
                                                  sizeof ourBank);
        }
    }
    return mismatches;
}

int CompareFill(const char* what) {
    FillFn* const theirs = reinterpret_cast<FillFn*>(0x0041dd40u);
    int mismatches = 0;
    for (unsigned count = 0; count <= 5; ++count) {
        unsigned char source[0x1c];
        for (unsigned k = 0; k < sizeof source; ++k) {
            source[k] = static_cast<unsigned char>(0xa0 + k + count);
        }
        unsigned char ours[0x1c * 6];
        unsigned char theirs_[0x1c * 6];
        memset(ours, 0x5a, sizeof ours);
        memset(theirs_, 0x5a, sizeof theirs_);
        void* const ourEnd =
            nfs::stl::FillRecords_41dd40(ours, count, source);
        void* const theirEnd = theirs(theirs_, count, source);
        mismatches +=
            nfs::diff::CompareWords(what, ours, theirs_, sizeof ours);
        // Указатели сами по себе разные -- буферы у сторон свои, -- поэтому
        // сверяется смещение от начала буфера. Ответ у нулевого счётчика
        // указателем не является вовсе: оригинал оставляет там сам счётчик,
        // то есть ноль, и сравнивать его с базой нельзя. Часовой отделяет
        // этот случай от настоящего смещения.
        const int ourOffset =
            ourEnd == nullptr ? -1
                              : static_cast<int>(
                                    static_cast<unsigned char*>(ourEnd) - ours);
        const int theirOffset =
            theirEnd == nullptr
                ? -1
                : static_cast<int>(static_cast<unsigned char*>(theirEnd) -
                                   theirs_);
        mismatches += nfs::diff::CompareWords(what, &ourOffset, &theirOffset,
                                              sizeof ourOffset);
    }
    // Счётчик ноль при указателе-ноль: сторож стои́т до цикла, писать некуда,
    // и обе стороны обязаны просто вернуться.
    unsigned char source[0x1c];
    memset(source, 0x11, sizeof source);
    void* const ourNull = nfs::stl::FillRecords_41dd40(0, 0, source);
    void* const theirNull = theirs(0, 0, source);
    mismatches +=
        nfs::diff::CompareWords(what, &ourNull, &theirNull, sizeof ourNull);
    return mismatches;
}

int RecordScanCase() {
    int mismatches = 0;
    mismatches += CompareScan("NextMatchingRecord_5dda70",
                              nfs::race::NextMatchingRecord_5dda70,
                              0x005dda70u, 0xa4u, 0xa8u);
    mismatches += CompareScan("NextMatchingEntry_5e4770",
                              nfs::race::NextMatchingEntry_5e4770,
                              0x005e4770u, 0xacu, 0xb0u);
    mismatches += CompareFill("FillRecords_41dd40");
    return mismatches;
}

}  // namespace

NFS_DIFF_CASE(0x005dda70, "RecordScan", RecordScanCase);
