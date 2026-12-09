#include <stdio.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x004E1070 — запись в девятнадцать байт, развёрнутая в цепочку из
// шестнадцати пар.
//
// Оригинал читает коэффициенты по 0x008EFE10, 0x008EFE20 и 0x008EFE30,
// наша реализация хранит их у декодера. Стенд подготавливает только объект
// и записи: указатель на таблицу записей по 0x24 и
// место под цепочку с 0x2c по 0xb4; номер записи тело кладёт по 0xac.
//
// Проверяется три вещи.
//
// Распаковка первых четырёх байт: старший полубайт берётся как есть, а
// следующий байт — знаковый и сдвинутый на восемь. Знак виден только на
// байтах со взведённым старшим битом, поэтому решётка идёт по всему диапазону,
// а не по малым числам.
//
// Выбор пары множителей и строки таблицы: младшие полубайты нулевого и второго
// байта, шестнадцать значений каждый. Прогоняются все двести пятьдесят шесть
// сочетаний.
//
// И главное — форма шага. MSVC развернул обход на пять, и пять шагов не
// одинаковы: первый собирает ведущую половину одним порядком, второй другим, а
// три последних собирают вторую половину третьим. В точной арифметике разницы
// нет, в младшем бите есть, и потому в подмене выписаны три формы. Заодно
// вторая половина пары считается по НЕокруглённой ведущей: та кладётся во
// float и тут же берётся со стека во всю ширину.

namespace nfs::math {
void NFS_THISCALL ExpandPackedChain(void* self, int place);
}  // namespace nfs::math

namespace {

using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = void NFS_THISCALL(void*, int);

// 0x000 объект, 0x100 таблица записей (по 0x13 байта).
Twin<0x200> g_arena;

int Run(const char* what, unsigned label, int place) {
    char name[80];
    snprintf(name, sizeof(name), "%s[%u]", what, label);

    ResetCoprocessor();
    nfs::math::ExpandPackedChain(g_arena.Ours(), place);
    ResetCoprocessor();
    nfs::OriginalAt<Fn>(0x004e1070u)(g_arena.Theirs(), place);
    return g_arena.Compare(name);
}

// Тела записей: пятнадцать байт после первых четырёх, по два полубайта на шаг.
const unsigned char kBodies[][15] = {
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
     0x00, 0x00, 0x00},
    {0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
     0xff, 0xff, 0xff},
    {0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef, 0x02, 0x46, 0x8a, 0xce,
     0x13, 0x57, 0x9b},
    {0xf0, 0x0f, 0x81, 0x18, 0x7e, 0xe7, 0x3c, 0xc3, 0x5a, 0xa5, 0x69, 0x96,
     0x24, 0x42, 0xdb},
};
const unsigned kBodyCount = sizeof(kBodies) / sizeof(kBodies[0]);

void SeedRecord(unsigned index, unsigned char b0, unsigned char b1,
                unsigned char b2, unsigned char b3, const unsigned char* body) {
    const unsigned base = 0x100 + index * 0x13;
    g_arena.SeedByte(base + 0, b0);
    g_arena.SeedByte(base + 1, b1);
    g_arena.SeedByte(base + 2, b2);
    g_arena.SeedByte(base + 3, b3);
    for (unsigned i = 0; i < 15; ++i) {
        g_arena.SeedByte(base + 4 + i, body[i]);
    }
}

void Prepare() {
    g_arena.Fill(0xa5);
    g_arena.SeedPointer(0x24, g_arena, 0x100);
}

int ExpandPackedChainCase() {
    int bad = 0;
    unsigned label = 0;

    // Все двести пятьдесят шесть сочетаний «пара множителей, строка таблицы»
    // на двух телах.
    for (unsigned turn = 0; turn < 16; ++turn) {
        for (unsigned row = 0; row < 16; ++row) {
            for (unsigned b = 0; b < 2; ++b) {
                Prepare();
                SeedRecord(0, static_cast<unsigned char>(0x50 | turn), 0x00,
                           static_cast<unsigned char>(0xa0 | row), 0x00,
                           kBodies[b + 2]);
                bad += Run("пара и строка", label++, 0);
            }
        }
    }

    // Знаковый байт и старший полубайт: весь диапазон обоих.
    static const unsigned char kSigned[] = {0x00, 0x01, 0x7f, 0x80,
                                            0x81, 0xc0, 0xff, 0x40};
    const unsigned kSignedCount = sizeof(kSigned) / sizeof(kSigned[0]);
    for (unsigned high = 0; high < 16; ++high) {
        for (unsigned s = 0; s < kSignedCount; ++s) {
            for (unsigned b = 0; b < kBodyCount; ++b) {
                Prepare();
                SeedRecord(
                    0, static_cast<unsigned char>((high << 4) | 0x3), kSigned[s],
                    static_cast<unsigned char>(((15 - high) << 4) | 0x9),
                    kSigned[kSignedCount - 1 - s], kBodies[b]);
                bad += Run("знак и полубайт", label++, 0);
            }
        }
    }

    // Номер записи: место читается со сдвигом на 0x13, и таблица держит три.
    for (int place = 0; place < 3; ++place) {
        for (unsigned b = 0; b < kBodyCount; ++b) {
            Prepare();
            SeedRecord(0, 0x17, 0x40, 0x29, 0xc0, kBodies[b]);
            SeedRecord(1, 0xb3, 0x81, 0x6c, 0x7f, kBodies[(b + 1) % kBodyCount]);
            SeedRecord(2, 0x0f, 0xff, 0xf0, 0x01, kBodies[(b + 2) % kBodyCount]);
            bad += Run("номер записи", label++, place);
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x004e1070, "ExpandPackedChain", ExpandPackedChainCase);
