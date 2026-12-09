#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom12.cpp — десяти подмен двенадцатой полосы:
// вектор, скрещенный со строками матрицы; строка из четырёх, проведённая
// через четыре на четыре; пересечение отрезков сверху; площадь кольца точек;
// кольцо отсчётов со скользящим средним; кватернион в строки и он же в
// столбцы; сброс трёх блоков времени; трапециевидное окно и поворот строк
// вокруг второй оси.
//
// Наружу полоса не зовёт вовсе: синус и косинус берутся инструкцией, а всё
// остальное — арифметика над переданной памятью. Зато в ней плотно и то, и
// другое, чего механические проверки не видят, — маски `fnstsw` и округления
// посреди выражения.
//
// Масок здесь двенадцать, и они четырёх разных видов, каждый разобран по
// своему адресу:
//
//   * `test ah,0x44` с `jp` (0x007229BE) — на своей ветке остаётся ОДНО
//     «равно»: у «больше», «меньше» и «несравнимы» чётность маски одна и та
//     же. Это `определитель == 0`, и не-число сквозь него проходит;
//   * `test ah,0x5` с `jnp` (0x00722A02, 0x00722A36) — уходит только строгое
//     «меньше», «несравнимы» остаётся. Обычное `x < 0`;
//   * `test ah,0x41` с `je` (0x00722A0F, 0x00722A43) — уходит только строгое
//     «больше». Обычное `x > 1`;
//   * `test ah,0x41` с `jp` (0x004B4881, 0x004B48BC, 0x00573493) — «больше»
//     уходит вместе с «несравнимы»: это `!(x <= y)`, а не `x > y`;
//   * `test ah,0x1` с `jne` (0x0057345E) — «несравнимы» уходит вместе с
//     «меньше»: обычное `x >= y`;
//   * `test ah,0x5` с `jp` (0x0057343D, 0x005734A8) — «несравнимы» уходит
//     вместе с «больше» и «равно»: `!(x < y)` у второго и `x < y` у первого,
//     потому что переход у них противоположный.
//
// Округлений посреди выражения девять, и каждое — `fst`/`fstp` в слот, из
// которого читает то, что ниже: 0x00722996 (пробег первого отрезка),
// 0x007229D0 (боковая разность), 0x007229DC (обратный определитель),
// 0x00767F15 (удвоенная третья), 0x00767F32 и 0x00767F4B (два её
// произведения), 0x00767F99 и 0x005C62FD (единица без первого квадрата),
// 0x0057341D (половина ширины окна).
//
// Ответ у двух тел шире объявленного типа: `bGetPolyArea` кончает на
// `fmul` и `ret`, `TrapezoidWindow` — на `fdiv` и `ret 0x10`, и ни та, ни
// другая ответ не округляет. Сверяются они во всю ширину регистра.

namespace nfs::math {

void CrossVectorWithRows(void* result, const void* vector, const void* rows);
void CarryFourThroughMatrix(const void* source, const void* matrix,
                            void* destination);
bool SegmentsCrossXY(const void* firstStart, const void* firstEnd,
                     const void* secondStart, const void* secondEnd);
long double bGetPolyArea(const void* points, int count);
void NFS_THISCALL PushRingSampleAndAverage(void* self, const void* sample);
void QuaternionToRows(const void* quaternion, void* result);
void NFS_THISCALL ResetTimingBlocks(void* self);
void QuaternionToColumns(const void* quaternion, void* result);
long double NFS_STDCALL TrapezoidWindow(float value, float centre,
                                        float width, float);
void TurnRowsAboutSecondAxis(const void* source, float turns, void* result);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareBool;
using ::nfs::diff::kInf;
using ::nfs::diff::kNaN;
using ::nfs::diff::kNegInf;
using ::nfs::diff::kNegZero;
using ::nfs::diff::kQuietValueCount;
using ::nfs::diff::kQuietValues;
using ::nfs::diff::MakeWritable;
using ::nfs::diff::Twin;

Twin<0x200> g_self;
Twin<0x200> g_first;
Twin<0x200> g_second;
Twin<0x200> g_out;

const unsigned kArray = 0x80;

void ResetAll() {
    g_self.Fill(0xcd);
    g_first.Fill(0xa5);
    g_second.Fill(0x5a);
    g_out.Fill(0x3c);
}

template <unsigned Size>
float* Array(Twin<Size>& block, bool ours) {
    return reinterpret_cast<float*>(
        static_cast<char*>(ours ? block.Ours() : block.Theirs()) + kArray);
}

template <unsigned Size>
char* Base(Twin<Size>& block, bool ours) {
    return static_cast<char*>(ours ? block.Ours() : block.Theirs()) + kArray;
}

// Ответ снимается во всю ширину регистра сопроцессора, а не в ширину типа:
// оригинал кончает на `fmul` или `fdiv`, и что осталось в st(0), то и есть
// ответ. Сузив обе стороны до float, стенд округлит нашу сам и погасит ровно
// то расхождение, ради которого спрашивает. Значащих байт у `long double` на
// i386 десять, остальные два — набивка до выравнивания.
int CompareWide(const char* what, unsigned index, long double ours,
                long double theirs) {
    char label[80];
    snprintf(label, sizeof label, "%s[%u]", what, index);
    return ::nfs::diff::CompareWords(label, &ours, &theirs, 10);
}

using WideArea = long double(const void*, int);
using WideWindow = long double NFS_STDCALL(float, float, float, float);

// Обычные числа: там, где на входе не-число делает ответом не-число всё,
// ветка ниже не проверяется вовсе.
const float kPlain[] = {0.0f,   1.0f,   -1.0f, 0.5f,  -0.25f, 3.0f,
                        -7.5f,  100.0f, 1e-8f, 1e8f,  0.1f,   -0.3f,
                        1e-30f, 1e30f,  0.75f, -2.5f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

// ---------------------------------------------------------- 0x006BDFA0

// Строки лежат с шагом шестнадцать: 0x00,0x04,0x08 / 0x10,0x14,0x18 /
// 0x20,0x24,0x28. Приёмник размечен так же и вправе делить блок с любым из
// двух источников — все девять ячеек считаются до первой записи.
int CrossVectorWithRowsCase() {
    using Fn = void(void*, const void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x006bdfa0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        for (unsigned place = 0; place < 3; ++place) {
            ResetAll();
            for (unsigned i = 0; i < 3; ++i) {
                g_first.Seed(kArray + i * 4,
                             kQuietValues[(base + i * 5) % kQuietValueCount]);
            }
            for (unsigned row = 0; row < 3; ++row) {
                for (unsigned i = 0; i < 3; ++i) {
                    g_second.Seed(kArray + row * 0x10 + i * 4,
                                  kQuietValues[(base + row * 3 + i * 7) %
                                               kQuietValueCount]);
                }
            }

            for (unsigned side = 0; side < 2; ++side) {
                const bool ours = side == 0;
                void* vector = Base(g_first, ours);
                void* rows = Base(g_second, ours);
                void* result = place == 0   ? static_cast<void*>(
                                                  Base(g_out, ours))
                               : place == 1 ? rows
                                            : vector;
                if (ours) {
                    nfs::math::CrossVectorWithRows(result, vector, rows);
                } else {
                    original(result, vector, rows);
                }
            }

            char name[64];
            snprintf(name, sizeof name, "CrossVectorWithRows[%u]", label++);
            bad += g_out.Compare(name);
            bad += g_first.Compare(name);
            bad += g_second.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x005C6000

// У оригинала два пути, и они не одно и то же. Равные указатели — путь с
// буфером: все три величины считаются, и только потом ложатся. Неравные —
// путь без буфера: первая ложится раньше, чем прочитан источник для второй,
// и при частичном наложении (приёмник на слово или два дальше источника)
// вторая считается по уже переписанному.
int CarryFourThroughMatrixCase() {
    using Fn = void(const void*, const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005c6000);

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        for (unsigned place = 0; place < 4; ++place) {
            ResetAll();
            for (unsigned i = 0; i < 4; ++i) {
                g_first.Seed(kArray + i * 4,
                             kQuietValues[(base + i * 5) % kQuietValueCount]);
            }
            for (unsigned i = 0; i < 16; ++i) {
                g_second.Seed(kArray + i * 4,
                              kQuietValues[(base + i * 3) % kQuietValueCount]);
            }

            for (unsigned side = 0; side < 2; ++side) {
                const bool ours = side == 0;
                char* const source = Base(g_first, ours);
                void* const matrix = Base(g_second, ours);
                void* destination =
                    place == 0 ? static_cast<void*>(Base(g_out, ours))
                               : static_cast<void*>(source + (place - 1) * 4);
                if (ours) {
                    nfs::math::CarryFourThroughMatrix(source, matrix,
                                                      destination);
                } else {
                    original(source, matrix, destination);
                }
            }

            char name[64];
            snprintf(name, sizeof name, "CarryFourThroughMatrix[%u]", label++);
            bad += g_out.Compare(name);
            bad += g_first.Compare(name);
            bad += g_second.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00722980

// Четыре конца, по два слова у каждого; третье слово точки не читается вовсе
// и обязано остаться заливкой. Определитель нулевой — отрезки параллельны, и
// это отдельная ветка; не-число проходит сквозь все четыре сравнения.
int SegmentsCrossXYCase() {
    using Fn = bool(const void*, const void*, const void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00722980);

    int bad = 0;
    unsigned label = 0;

    // Настоящие отрезки: пересекающиеся, параллельные, лежащие один на
    // другом и расходящиеся. Без них деление не достигается ни разу.
    const float known[][8] = {
        {-1.0f, 0.0f, 1.0f, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f},
        {-1.0f, 0.0f, 1.0f, 0.0f, -1.0f, 1.0f, 1.0f, 1.0f},
        {-1.0f, 0.0f, 1.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f},
        {0.0f, 0.0f, 1.0f, 1.0f, 2.0f, 0.0f, 3.0f, 1.0f},
        {0.0f, 0.0f, 1.0f, 0.0f, 0.5f, 0.0f, 0.5f, 1.0f},
        {0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 2.0f, 0.0f},
        {0.0f, 0.0f, 2.0f, 2.0f, 0.0f, 2.0f, 2.0f, 0.0f},
        {0.1f, 0.3f, 0.7f, -0.2f, 0.2f, -0.4f, 0.9f, 0.6f},
        {1e-8f, 1e-8f, 2e-8f, 3e-8f, 1e-8f, 3e-8f, 2e-8f, 1e-8f},
        {1e30f, 1e30f, -1e30f, -1e30f, 1e30f, -1e30f, -1e30f, 1e30f},
    };
    for (unsigned k = 0; k < sizeof(known) / sizeof(known[0]); ++k) {
        ResetAll();
        for (unsigned p = 0; p < 4; ++p) {
            g_first.Seed(kArray + p * 12 + 0, known[k][p * 2 + 0]);
            g_first.Seed(kArray + p * 12 + 4, known[k][p * 2 + 1]);
        }
        char* const a = Base(g_first, true);
        const bool ours =
            nfs::math::SegmentsCrossXY(a, a + 12, a + 24, a + 36);
        char* const b = Base(g_first, false);
        const bool theirs = original(b, b + 12, b + 24, b + 36);
        bad += CompareBool("SegmentsCrossXY", label++, ours, theirs);
        bad += g_first.Compare("SegmentsCrossXY");
    }

    // Концом в бок: параметр выходит ровно на единицу, и разница в одну
    // восьмую миллиардной между широким счётом и округлённым решает ответ.
    // Координаты нарочно десятичные — на точных числах граница берётся
    // одинаково обеими сторонами.
    const float touching[][8] = {
        {0.1f, 0.1f, 1.1f, 0.1f, 0.5f, 0.9f, 0.5f, 0.1f},
        {0.1f, 0.1f, 1.1f, 0.1f, 0.5f, 0.1f, 0.5f, 0.9f},
        {0.1f, 0.3f, 0.7f, 0.3f, 0.1f, 0.3f, 0.1f, 1.3f},
        {0.1f, 0.3f, 0.7f, 0.3f, 0.7f, 0.3f, 0.7f, 1.3f},
        {0.3f, 0.7f, 0.9f, 0.1f, 0.3f, 0.7f, 0.9f, 0.1f},
        {0.1f, 0.1f, 0.9f, 0.9f, 0.9f, 0.9f, 0.1f, 1.7f},
        {0.1f, 0.1f, 0.9f, 0.9f, 0.1f, 0.1f, 1.7f, 0.1f},
        {1e-8f, 0.1f, 1e8f, 0.1f, 0.3f, 0.1f, 0.3f, 0.7f},
        {0.7f, 1e-8f, 0.7f, 1e8f, 0.1f, 0.3f, 1.3f, 0.3f},
    };
    for (unsigned k = 0; k < sizeof(touching) / sizeof(touching[0]); ++k) {
        for (unsigned turn = 0; turn < 4; ++turn) {
            ResetAll();
            // Те же четыре конца, переставленные по кругу: у каждого из
            // четырёх сравнений своя ветка, и попадает на границу то одно,
            // то другое.
            for (unsigned p = 0; p < 4; ++p) {
                const unsigned from = (p + turn) % 4;
                g_first.Seed(kArray + p * 12 + 0, touching[k][from * 2 + 0]);
                g_first.Seed(kArray + p * 12 + 4, touching[k][from * 2 + 1]);
            }
            char* const a = Base(g_first, true);
            const bool ours =
                nfs::math::SegmentsCrossXY(a, a + 12, a + 24, a + 36);
            char* const b = Base(g_first, false);
            const bool theirs = original(b, b + 12, b + 24, b + 36);
            bad += CompareBool("SegmentsCrossXY", label++, ours, theirs);
            bad += g_first.Compare("SegmentsCrossXY");
        }
    }

    // Особые значения по всем восьми словам разом.
    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        ResetAll();
        for (unsigned p = 0; p < 4; ++p) {
            g_first.Seed(kArray + p * 12 + 0,
                         kQuietValues[(base + p * 3) % kQuietValueCount]);
            g_first.Seed(kArray + p * 12 + 4,
                         kQuietValues[(base + p * 3 + 7) % kQuietValueCount]);
        }
        char* const a = Base(g_first, true);
        const bool ours =
            nfs::math::SegmentsCrossXY(a, a + 12, a + 24, a + 36);
        char* const b = Base(g_first, false);
        const bool theirs = original(b, b + 12, b + 24, b + 36);
        bad += CompareBool("SegmentsCrossXY", label++, ours, theirs);
        bad += g_first.Compare("SegmentsCrossXY");
    }
    return bad;
}

// ---------------------------------------------------------- 0x004600E0

// Оригинал разворачивает обход по четыре, поэтому у числа точек существенны
// и остаток от четырёх, и переход через границу разворота. Ноль и
// отрицательное до деления не доходят вовсе.
int SignedPolygonAreaCase() {
    WideArea* const original = nfs::OriginalAt<WideArea>(0x004600e0);
    WideArea* const mine = &nfs::math::bGetPolyArea;

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        for (int count = -1; count <= 9; ++count) {
            ResetAll();
            for (unsigned i = 0; i < 20; ++i) {
                g_first.Seed(kArray + i * 4,
                             kQuietValues[(base + i * 3) % kQuietValueCount]);
            }
            const long double ours = mine(Base(g_first, true), count);
            const long double theirs = original(Base(g_first, false), count);
            bad += CompareWide("bGetPolyArea", label++, ours, theirs);
            bad += g_first.Compare("bGetPolyArea");
        }
    }

    // Настоящие кольца: квадрат по часовой и против, вырожденное в отрезок.
    const float square[] = {0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f};
    const float reversed[] = {0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f};
    const float line[] = {0.0f, 0.0f, 1.0f, 1.0f, 2.0f, 2.0f, 3.0f, 3.0f};
    // Доли, которых нет в двоичном виде: только на них сумма набирает биты
    // ниже двадцать четвёртого, и только тогда слышно, округлён ответ или
    // нет. На точных числах обе стороны сходятся при любой ширине.
    const float tenths[] = {0.1f, 0.3f, 0.7f,  -0.2f,
                            0.9f, 0.6f, -0.4f, 0.15f};
    const float mixed[] = {1e-8f, 3.3333333f, 1e8f,  0.1f,
                           -7.7f, 0.123457f,  0.37f, -1e8f};
    const float* const rings[] = {square, reversed, line, tenths, mixed};
    for (unsigned r = 0; r < sizeof rings / sizeof rings[0]; ++r) {
        for (int count = 1; count <= 4; ++count) {
            ResetAll();
            for (unsigned i = 0; i < 8; ++i) {
                g_first.Seed(kArray + i * 4, rings[r][i]);
            }
            const long double ours = mine(Base(g_first, true), count);
            const long double theirs = original(Base(g_first, false), count);
            bad += CompareWide("bGetPolyArea", label++, ours, theirs);
            bad += g_first.Compare("bGetPolyArea");
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00478B70

// Объект: вместимость по +0x05, заполнение по +0x06, курсор по +0x07,
// кольцо по +0x08, сумма по +0x10..0x18, среднее по +0x20..0x28. Отсчёт
// кольца — шестнадцать байт, из них читаются три слова. Оба байтовых
// сравнения беззнаковые, поэтому вместимость выше 0x7f существенна.
int PushRingSampleAndAverageCase() {
    using Fn = void NFS_THISCALL(void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00478b70);

    const unsigned char capacities[] = {0, 1, 2, 4, 0x80, 0xff};
    const unsigned char cursors[] = {0, 1, 3};

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        for (unsigned c = 0; c < sizeof capacities; ++c) {
            for (unsigned k = 0; k < sizeof cursors; ++k) {
                ResetAll();
                g_self.SeedByte(0x05, capacities[c]);
                g_self.SeedByte(0x06, static_cast<unsigned char>(
                                          capacities[c] > 2 ? 2 : 0));
                g_self.SeedByte(0x07, cursors[k]);
                g_self.SeedPointer(0x08, g_first, kArray);
                for (unsigned i = 0; i < 3; ++i) {
                    g_self.Seed(0x10 + i * 4,
                                kQuietValues[(base + i) % kQuietValueCount]);
                    g_self.Seed(0x20 + i * 4, 0.0f);
                }
                // Четыре отсчёта кольца по шестнадцать байт.
                for (unsigned s = 0; s < 4; ++s) {
                    for (unsigned i = 0; i < 4; ++i) {
                        g_first.Seed(kArray + s * 0x10 + i * 4,
                                     kQuietValues[(base + s * 3 + i * 5) %
                                                  kQuietValueCount]);
                    }
                }
                for (unsigned i = 0; i < 3; ++i) {
                    g_second.Seed(kArray + i * 4,
                                  kQuietValues[(base + i * 7) %
                                               kQuietValueCount]);
                }

                nfs::math::PushRingSampleAndAverage(g_self.Ours(),
                                                    Base(g_second, true));
                original(g_self.Theirs(), Base(g_second, false));

                char name[64];
                snprintf(name, sizeof name, "PushRingSampleAndAverage[%u]",
                         label++);
                bad += g_self.Compare(name);
                bad += g_first.Compare(name);
                bad += g_second.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00767F00
// ---------------------------------------------------------- 0x005C6270

// Обе кватернионные раскладки пишут девять слов подряд, без набивки между
// строками, и обе вправе делить блок с источником: последнее чтение
// кватерниона стои́т выше первой записи.
int QuaternionCase(const char* what, unsigned address,
                   void (*mine)(const void*, void*)) {
    using Fn = void(const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        for (unsigned place = 0; place < 2; ++place) {
            ResetAll();
            for (unsigned i = 0; i < 4; ++i) {
                g_first.Seed(kArray + i * 4,
                             kQuietValues[(base + i * 5) % kQuietValueCount]);
            }

            for (unsigned side = 0; side < 2; ++side) {
                const bool ours = side == 0;
                void* const quaternion = Base(g_first, ours);
                void* const result = place == 0
                                         ? static_cast<void*>(Base(g_out, ours))
                                         : quaternion;
                if (ours) {
                    mine(quaternion, result);
                } else {
                    original(quaternion, result);
                }
            }

            char name[64];
            snprintf(name, sizeof name, "%s[%u]", what, label++);
            bad += g_out.Compare(name);
            bad += g_first.Compare(name);
        }
    }

    // Настоящие кватернионы: единичный, повороты на четверть вокруг каждой
    // оси и один общего вида. Через мусор ветки те же, но значения тут
    // сходятся с точностью до последнего бита, и расхождение видно яснее.
    const float known[][4] = {
        {0.0f, 0.0f, 0.0f, 1.0f},
        {0.70710678f, 0.0f, 0.0f, 0.70710678f},
        {0.0f, 0.70710678f, 0.0f, 0.70710678f},
        {0.0f, 0.0f, 0.70710678f, 0.70710678f},
        {0.5f, 0.5f, 0.5f, 0.5f},
        {0.1f, -0.3f, 0.7f, -0.64031242f},
        {1e-8f, 1e8f, -1e-8f, 3.0f},
        // Пары, у которых два произведения почти равны: ячейки 0x0c и 0x1c
        // считаются разностью, и одна младшая цифра в округлённом операнде
        // становится там всей разницей.
        {0.3f, 0.7f, 0.6f, 0.35f},
        {0.3f, -0.7f, 0.6f, 0.35f},
        {0.1f, 0.7f, 0.35f, 0.2f},
        {0.9f, 0.11f, 0.33f, 0.3f},
        {0.7f, 0.3f, -0.35f, 0.6f},
        {0.123f, 0.456f, 0.789f, 0.0711f},
    };
    for (unsigned k = 0; k < sizeof(known) / sizeof(known[0]); ++k) {
        ResetAll();
        for (unsigned i = 0; i < 4; ++i) { g_first.Seed(kArray + i * 4, known[k][i]); }
        mine(Base(g_first, true), Base(g_out, true));
        original(Base(g_first, false), Base(g_out, false));
        char name[64];
        snprintf(name, sizeof name, "%s[%u]", what, label++);
        bad += g_out.Compare(name);
        bad += g_first.Compare(name);
    }

    // Решётка из долей, которых нет в двоичном виде: только на таких числах
    // округление посреди выражения вообще слышно. Точные значения выше
    // проходят обе стороны одинаково при любой ошибке в округлении.
    const float grid[] = {0.1f, 0.3f, 0.7f,  -0.11f, 0.9f,
                          1.7f, 0.6f, 0.35f, -0.23f, 0.123f};
    const unsigned gridCount = sizeof grid / sizeof grid[0];
    for (unsigned start = 0; start < gridCount; ++start) {
        for (unsigned step = 1; step < 5; ++step) {
            ResetAll();
            for (unsigned i = 0; i < 4; ++i) {
                g_first.Seed(kArray + i * 4,
                             grid[(start + i * step) % gridCount]);
            }
            mine(Base(g_first, true), Base(g_out, true));
            original(Base(g_first, false), Base(g_out, false));
            char name[64];
            snprintf(name, sizeof name, "%s[%u]", what, label++);
            bad += g_out.Compare(name);
            bad += g_first.Compare(name);
        }
    }
    return bad;
}

int QuaternionToRowsCase() {
    return QuaternionCase("QuaternionToRows", 0x00767f00,
                          &nfs::math::QuaternionToRows);
}

int QuaternionToColumnsCase() {
    return QuaternionCase("QuaternionToColumns", 0x005c6270,
                          &nfs::math::QuaternionToColumns);
}

// ---------------------------------------------------------- 0x004B4830

// Объект: настройки по +0x18 (читаются +0x60 и +0x64), держатель по +0x90,
// а запись — по +0x08 от него (читаются +0x00 и +0x08 целыми и +0x0c
// вещественным). Отрицательный счёт миллисекунд читается беззнаковым, то
// есть к нему прибавляется 2^32; шаг, вышедший не больше нуля, заменяется
// сотой долей секунды, и сравнение идёт по ШИРОКОМУ шагу, а не по тому, что
// уже легло в поле.
int ResetTimingBlocksCase() {
    using Fn = void NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004b4830);

    if (MakeWritable(0x009142dc, 0x10)) {
        *reinterpret_cast<unsigned*>(0x009142dc) = 0x12345678u;
    }

    const int steps[] = {0, 1, -1, 10, 1000, -1000, 0x7fffffff,
                         static_cast<int>(0x80000000u)};
    const int spans[] = {0, 1, -1, 5000, static_cast<int>(0x80000000u)};

    int bad = 0;
    unsigned label = 0;
    for (unsigned s = 0; s < sizeof steps / sizeof steps[0]; ++s) {
        for (unsigned p = 0; p < sizeof spans / sizeof spans[0]; ++p) {
            for (unsigned base = 0; base < kQuietValueCount; ++base) {
                ResetAll();
                // Настройки и держатель лежат в одном блоке, запись — в
                // другом: держатель обязан быть отдельным указателем.
                g_self.SeedPointer(0x18, g_first, kArray);
                g_self.SeedPointer(0x90, g_first, kArray + 0x40);
                g_first.SeedPointer(kArray + 0x48, g_second, kArray);

                g_first.Seed(kArray + 0x60,
                             kQuietValues[base % kQuietValueCount]);
                g_first.Seed(kArray + 0x64,
                             kQuietValues[(base + 5) % kQuietValueCount]);

                g_second.SeedWord(kArray + 0x00,
                                  static_cast<unsigned>(steps[s]));
                g_second.SeedWord(kArray + 0x08,
                                  static_cast<unsigned>(spans[p]));
                g_second.Seed(kArray + 0x0c,
                              kQuietValues[(base + 9) % kQuietValueCount]);

                nfs::math::ResetTimingBlocks(g_self.Ours());
                original(g_self.Theirs());

                char name[64];
                snprintf(name, sizeof name, "ResetTimingBlocks[%u]", label++);
                bad += g_self.Compare(name);
                bad += g_first.Compare(name);
                bad += g_second.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00573410

// Трапеция: ноль вне полосы, единица на площадке и прямой скат между. Шесть
// сравнений подряд, и три из шести разбираются по-разному — это и есть та
// пара «маска и условие», которую нельзя назначать телу целиком.
int TrapezoidWindowCase() {
    WideWindow* const original = nfs::OriginalAt<WideWindow>(0x00573410);
    WideWindow* const mine = &nfs::math::TrapezoidWindow;

    // Ширина подобрана так, чтобы половина не была представима точно: тогда
    // округление половины видно на самом ответе.
    const float widths[] = {0.0f,  1.0f,  3.0f,   0.1f,  1e-8f,
                            1e8f,  -1.0f, 7.7777777f, kInf, kNaN};
    const float centres[] = {0.0f, 1.0f, -2.5f, 100.0f, kNegZero, kInf, kNaN};

    int bad = 0;
    unsigned label = 0;
    for (unsigned w = 0; w < sizeof widths / sizeof widths[0]; ++w) {
        for (unsigned c = 0; c < sizeof centres / sizeof centres[0]; ++c) {
            for (unsigned v = 0; v < kPlainCount; ++v) {
                const long double ours =
                    mine(kPlain[v], centres[c], widths[w], 0.0f);
                const long double theirs =
                    original(kPlain[v], centres[c], widths[w], 0.0f);
                bad += CompareWide("TrapezoidWindow", label++, ours, theirs);
            }
            for (unsigned v = 0; v < kQuietValueCount; ++v) {
                const long double ours =
                    mine(kQuietValues[v], centres[c], widths[w], 1.0f);
                const long double theirs =
                    original(kQuietValues[v], centres[c], widths[w], 1.0f);
                bad += CompareWide("TrapezoidWindow", label++, ours, theirs);
            }
        }
    }

    // Скат снаружи площадки достигается только при ширине заметно больше
    // трёх: площадка занимает полторы единицы в каждую сторону.
    const float wide[] = {8.0f, 20.0f, 3.0000001f, 3.0f, 2.9999998f};
    for (unsigned w = 0; w < sizeof wide / sizeof wide[0]; ++w) {
        for (int step = -60; step <= 60; ++step) {
            const float value = static_cast<float>(step) * 0.25f;
            const long double ours = mine(value, 0.0f, wide[w], 0.0f);
            const long double theirs = original(value, 0.0f, wide[w], 0.0f);
            bad += CompareWide("TrapezoidWindow", label++, ours, theirs);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x005C6BB0

// Четыре строки по шестнадцать байт: первое и третье слово смешиваются,
// второе и четвёртое переносятся целыми словами. Приёмник вправе делить
// блок с источником — переносимое слово берётся в местное до записи.
int TurnRowsAboutSecondAxisCase() {
    using Fn = void(const void*, float, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005c6bb0);

    const float turns[] = {0.0f,   0.25f,  0.5f,   1.0f,  -0.25f, 0.125f,
                           1e-8f,  1e8f,   0.3333333f, kNaN, kInf, kNegZero};

    int bad = 0;
    unsigned label = 0;
    for (unsigned t = 0; t < sizeof turns / sizeof turns[0]; ++t) {
        for (unsigned base = 0; base < kQuietValueCount; ++base) {
            for (unsigned place = 0; place < 2; ++place) {
                ResetAll();
                for (unsigned i = 0; i < 16; ++i) {
                    g_first.Seed(kArray + i * 4,
                                 kQuietValues[(base + i * 3) %
                                              kQuietValueCount]);
                }

                for (unsigned side = 0; side < 2; ++side) {
                    const bool ours = side == 0;
                    void* const source = Base(g_first, ours);
                    void* const result =
                        place == 0 ? static_cast<void*>(Base(g_out, ours))
                                   : source;
                    if (ours) {
                        nfs::math::TurnRowsAboutSecondAxis(source, turns[t],
                                                           result);
                    } else {
                        original(source, turns[t], result);
                    }
                }

                char name[64];
                snprintf(name, sizeof name, "TurnRowsAboutSecondAxis[%u]",
                         label++);
                bad += g_out.Compare(name);
                bad += g_first.Compare(name);
            }
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x006bdfa0, "CrossVectorWithRows", CrossVectorWithRowsCase);
NFS_DIFF_CASE(0x005c6000, "CarryFourThroughMatrix", CarryFourThroughMatrixCase);
NFS_DIFF_CASE(0x00722980, "SegmentsCrossXY", SegmentsCrossXYCase);
NFS_DIFF_CASE(0x004600e0, "bGetPolyArea", SignedPolygonAreaCase);
NFS_DIFF_CASE(0x00478b70, "PushRingSampleAndAverage",
              PushRingSampleAndAverageCase);
NFS_DIFF_CASE(0x00767f00, "QuaternionToRows", QuaternionToRowsCase);
NFS_DIFF_CASE(0x004b4830, "ResetTimingBlocks", ResetTimingBlocksCase);
NFS_DIFF_CASE(0x005c6270, "QuaternionToColumns", QuaternionToColumnsCase);
NFS_DIFF_CASE(0x00573410, "TrapezoidWindow", TrapezoidWindowCase);
NFS_DIFF_CASE(0x005c6bb0, "TurnRowsAboutSecondAxis",
              TurnRowsAboutSecondAxisCase);
