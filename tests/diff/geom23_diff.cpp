#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom23.cpp — четырёх подмен двадцать третьей
// полосы: два обхода строки таблицы (за наименьшим и за наибольшим числом
// выше нуля), поворот вокруг оси на угол в градусах и разбор упакованной
// записи коротких слов в четыре строки по три.
//
// Наружу полоса не зовёт вовсе. Из образа берутся ноль по 0x00890968, единица
// по 0x0089096C, градус в радианах по 0x0089551C и одна шестьдесят пять тысяч
// пятьсот тридцать шестая по 0x00890980.
//
// Что здесь надо проверить нарочно:
//
// **Полярность обоих сравнений обхода.** Порог стои́т маской 0x41 с `jne`
// (0x005DC437), то есть «строго больше нуля», и не-число порог не проходит.
// Сравнение с накопленным идёт маской 0x5 с `jp` (0x005DC444): «больше»,
// «равно» и «несравнимы» уходят одной веткой, и в дело идёт только «меньше».
// Записанное обычными `>` и `<` в C++ отвечает так же, и проверяется это
// строкой, в которой не-число стои́т и первым, и в середине, и последним.
//
// **Первый элемент строки берётся, каков бы он ни был.** Обход начинается с
// него без проверки на нуль, поэтому строка, начинающаяся с нуля или с
// отрицательного, отдаёт его же, когда ничто не побеждает. Такие строки в
// наборе есть намеренно.
//
// **Округление у поворота.** Из одиннадцати величин оригинал держит на стеке
// пять, а семь кладёт в слоты кадра и перечитывает оттуда по два-три раза.
// Слышно это только на неудобных числах: на точных двоичных значениях
// округление посреди выражения не меняет ничего.
//
// **Сдвиг, уходящий за верх.** Третья составляющая каждой строки — слово,
// сдвинутое на восемь и сложенное с другим словом, и всё это сдвинутое ещё
// на восемь. Для достаточно широкой пары это переполнение, и оно у оригинала
// есть; поэтому в наборе слов стоя́т и 0x7FFF, и 0x8000.

namespace nfs::math {

float NFS_THISCALL SmallestPositiveInRow(const void* self, int row);
float NFS_THISCALL LargestPositiveInRow(const void* self, int row);
void NFS_THISCALL AxisAngleToRows(void* result, float angle, float axisLead,
                                  float axisAcross, float axisThrough);
void NFS_THISCALL ExpandPackedFrameRows(const void* self, void* result);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareWords;
using ::nfs::diff::kQuietValueCount;
using ::nfs::diff::kQuietValues;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::Twin;

// Таблица обхода: строки по 0x194 байта с 0x90, длина строки по 0x4504.
Twin<0x4600> g_table;
Twin<0x80> g_out;
Twin<0x40> g_record;

const float kPlain[] = {0.1f,  -0.3f, 0.35f, 0.7f,   0.75f,  -2.5f,
                        1.0f,  -1.0f, 0.5f,  3.0f,   -7.5f,  0.0f,
                        0.9f,  1e-8f, 90.0f, -45.0f, 180.0f, 0.25f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

// Ответ снимается во всю ширину регистра: обход возвращает то, что осталось
// в st(0), и сужение обеих сторон скрыло бы разницу.
int CompareWide(const char* what, unsigned index, long double ours,
                long double theirs) {
    char label[80];
    snprintf(label, sizeof label, "%s[%u]", what, index);
    return CompareWords(label, &ours, &theirs, 10);
}

// ------------------------------------------------- 0x005DC3E0 и 0x005DC530

int ScanRowCase(unsigned address, const char* what,
                float NFS_THISCALL (*ours)(const void*, int)) {
    using Fn = float NFS_THISCALL(const void*, int);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    int bad = 0;
    unsigned label = 0;

    // Обычные строки: длина от одного до восьми, три разных строки таблицы,
    // и содержимое сдвигается по решётке неудобных чисел.
    for (unsigned count = 1; count <= 8; ++count) {
        for (unsigned row = 0; row < 3; ++row) {
            for (unsigned base = 0; base < kPlainCount; ++base) {
                g_table.Fill(0xcd);
                g_table.SeedWord(0x4504, count);
                for (unsigned line = 0; line < 3; ++line) {
                    for (unsigned entry = 0; entry < 8; ++entry) {
                        g_table.Seed(0x90 + line * 0x194 + entry * 4,
                                     kPlain[(base + line * 3 + entry) %
                                            kPlainCount]);
                    }
                }

                const long double mine = ours(g_table.Ours(),
                                              static_cast<int>(row));
                const long double theirs = original(g_table.Theirs(),
                                                    static_cast<int>(row));
                bad += CompareWide(what, label++, mine, theirs);
                bad += g_table.Compare(what);
            }
        }
    }

    // Особые значения по одному на прогон, и в каждом месте строки по
    // очереди: первым, в середине и последним.
    for (unsigned where = 0; where < 5; ++where) {
        for (unsigned base = 0; base < kValueCount; ++base) {
            g_table.Fill(0xcd);
            g_table.SeedWord(0x4504, 5);
            for (unsigned entry = 0; entry < 5; ++entry) {
                g_table.Seed(0x90 + entry * 4,
                             kPlain[(base + entry) % kPlainCount]);
            }
            g_table.Seed(0x90 + where * 4, kValues[base]);

            const long double mine = ours(g_table.Ours(), 0);
            const long double theirs = original(g_table.Theirs(), 0);
            bad += CompareWide(what, label++, mine, theirs);
        }
    }
    return bad;
}

int SmallestPositiveInRowCase() {
    return ScanRowCase(0x005dc3e0u, "SmallestPositiveInRow",
                       nfs::math::SmallestPositiveInRow);
}

int LargestPositiveInRowCase() {
    return ScanRowCase(0x005dc530u, "LargestPositiveInRow",
                       nfs::math::LargestPositiveInRow);
}

// ---------------------------------------------------------- 0x00493700

int AxisAngleToRowsCase() {
    using Fn = void NFS_THISCALL(void*, float, float, float, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00493700u);

    int bad = 0;
    char name[72];

    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned turn = 0; turn < 4; ++turn) {
            g_out.Fill(0x3c);
            const float angle = kPlain[(base + turn * 5) % kPlainCount];
            const float lead = kPlain[base];
            const float across = kPlain[(base + 4) % kPlainCount];
            const float through = kPlain[(base + 9) % kPlainCount];

            nfs::math::AxisAngleToRows(g_out.Ours(), angle, lead, across,
                                       through);
            original(g_out.Theirs(), angle, lead, across, through);
            snprintf(name, sizeof name, "AxisAngleToRows[%u.%u]", base, turn);
            bad += g_out.Compare(name);
        }
    }

    // Угол ровно нуль — короткий путь, где четвёртый столбец не трогается
    // вовсе, а заливка обязана остаться заливкой.
    for (unsigned base = 0; base < kPlainCount; ++base) {
        g_out.Fill(0x3c);
        nfs::math::AxisAngleToRows(g_out.Ours(), 0.0f, kPlain[base],
                                   kPlain[(base + 4) % kPlainCount],
                                   kPlain[(base + 9) % kPlainCount]);
        original(g_out.Theirs(), 0.0f, kPlain[base],
                 kPlain[(base + 4) % kPlainCount],
                 kPlain[(base + 9) % kPlainCount]);
        snprintf(name, sizeof name, "AxisAngleToRows.zero[%u]", base);
        bad += g_out.Compare(name);
    }

    // Особые значения: угол уходит на длинный путь и на нуле оси даёт
    // деление на нуль, а не-число в угле обязано пройти сравнение мимо.
    for (unsigned slot = 0; slot < 4; ++slot) {
        for (unsigned base = 0; base < kQuietValueCount; ++base) {
            g_out.Fill(0x3c);
            float parts[4];
            for (unsigned p = 0; p < 4; ++p) {
                parts[p] = kPlain[(base + p * 3) % kPlainCount];
            }
            parts[slot] = kQuietValues[base];

            nfs::math::AxisAngleToRows(g_out.Ours(), parts[0], parts[1],
                                       parts[2], parts[3]);
            original(g_out.Theirs(), parts[0], parts[1], parts[2], parts[3]);
            snprintf(name, sizeof name, "AxisAngleToRows.special[%u.%u]", slot,
                     base);
            bad += g_out.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00721B70

int ExpandPackedFrameRowsCase() {
    using Fn = void NFS_THISCALL(const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00721b70u);

    const short kWords[] = {0,      1,      -1,     0x7fff,
                            static_cast<short>(0x8000), 0x0100, -0x0100,
                            0x1234, -0x4321, 0x00ff, 0x7f00,
                            static_cast<short>(0xff01)};
    const unsigned kWordCount = sizeof(kWords) / sizeof(kWords[0]);

    int bad = 0;
    char name[72];

    for (unsigned base = 0; base < kWordCount; ++base) {
        for (unsigned step = 1; step < 5; ++step) {
            g_record.Fill(0xa5);
            g_out.Fill(0x3c);
            for (unsigned word = 0; word < 16; ++word) {
                g_record.SeedShort(word * 2,
                                   kWords[(base + word * step) % kWordCount]);
            }
            nfs::math::ExpandPackedFrameRows(g_record.Ours(), g_out.Ours());
            original(g_record.Theirs(), g_out.Theirs());
            snprintf(name, sizeof name, "ExpandPackedFrameRows[%u.%u]", base,
                     step);
            bad += g_out.Compare(name);
            bad += g_record.Compare(name);
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x005dc3e0, "SmallestPositiveInRow", SmallestPositiveInRowCase);
NFS_DIFF_CASE(0x005dc530, "LargestPositiveInRow", LargestPositiveInRowCase);
NFS_DIFF_CASE(0x00493700, "AxisAngleToRows", AxisAngleToRowsCase);
NFS_DIFF_CASE(0x00721b70, "ExpandPackedFrameRows", ExpandPackedFrameRowsCase);
