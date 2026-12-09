#include "case.h"
#include "core/original.h"
#include "game/math/matrices/matrix.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom11.cpp — десяти подмен одиннадцатой полосы:
// чтение таблицы с ключом позади значения, точка в четырёхугольнике сверху,
// распаковка восьми полей, два поворота строк, произведение матриц через
// буфер, собственный синус игры, моменты коробки, рост коробки по шару и шаг
// трёх зажатых полей.
//
// Полоса наружу не зовёт вовсе: синус и косинус берутся инструкцией. Зато в
// ней плотно и то, и другое, чего механические проверки не видят, — маски
// `fnstsw` и округления посреди выражения.
//
// Масок здесь двадцать одна, и они трёх разных видов. У `test ah,0x41` с `jp`
// исход «несравнимы» уходит вместе с «больше»; у `test ah,0x5` с `jp` — туда
// же, но вместе с «больше» и «равно»; у `test ah,0x1` с `jne` он уходит с
// «меньше». Каждая разобрана по своему адресу, а не по виду сравнения.
//
// Округлений посреди выражения девять, и все — `fstp` в слот с последующим
// `fld` из него: 0x005CE136 и 0x005CE167 (две боковые разности
// четырёхугольника), 0x006E8F69, 0x006E8F81, 0x006E8F8F, 0x006E8FA7 и
// 0x006E8FBE (квадрат стороны, два момента и два взвешенных), 0x0045FC78 и
// 0x0045FC83 с 0x0045FC8C, 0x0045FC97, 0x0045FCA2 (пять из шести граней
// коробки — шестая, `belowFirst`, остаётся широкой намеренно: оригинал держит
// её в регистре от начала и до сравнения).
//
// Ответ у двух тел шире объявленного типа: `InterpolateTrailingKeyTable`
// кончает на `fadd` и `ret`, `SineByPolynomial` — на `fmul` и `ret`, и ни та,
// ни другая ответ не округляет. Сверяются они во всю ширину регистра.

namespace nfs::math {

long double NFS_THISCALL InterpolateTrailingKeyTable(const void* self,
                                                     float key);
bool PointInsideQuadXZ(const float* point, const float* first,
                       const float* second, const float* third,
                       const float* fourth);
void NFS_THISCALL UnpackSignedAndUnsignedQuads(const void* self, float* result);
void TurnRowsAboutFirstAxis(const void* source, float turns, void* result);
void TurnRowsAboutThirdAxis(const void* source, float turns, void* result);
long double SineByPolynomial(float angle);
float* ComputeBoxInertia(float* result, float mass, float halfFirst,
                         float halfSecond, float halfThird, const float* scale);
void GrowBoxBySphere(float* low, float* high, const float* centre,
                     float radius);
void NFS_THISCALL AdvanceThreeClamped(void* self, float step);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareBool;
using ::nfs::diff::Constant;
using ::nfs::diff::kInf;
using ::nfs::diff::kNaN;
using ::nfs::diff::kNegInf;
using ::nfs::diff::kNegZero;
using ::nfs::diff::kQuietValueCount;
using ::nfs::diff::kQuietValues;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::Twin;

Twin<0x200> g_object;
Twin<0x200> g_blockA;
Twin<0x200> g_blockB;
Twin<0x200> g_out;

const unsigned kArray = 0x80;

void ResetAll() {
    g_object.Fill(0xcd);
    g_blockA.Fill(0xa5);
    g_blockB.Fill(0x5a);
    g_out.Fill(0x3c);
}

template <unsigned Size>
float* Array(Twin<Size>& block, bool ours) {
    return reinterpret_cast<float*>(
        static_cast<char*>(ours ? block.Ours() : block.Theirs()) + kArray);
}

// Ответ снимается во всю ширину регистра сопроцессора, а не в ширину типа:
// оригинал кончает на `fadd` или `fmul`, и что осталось в st(0), то и есть
// ответ. Сузив обе стороны до float, стенд округлит нашу сам и погасит ровно
// то расхождение, ради которого спрашивает. Значащих байт у `long double` на
// i386 десять, остальные два — набивка до выравнивания.
int CompareWide(const char* what, unsigned index, long double ours,
                long double theirs) {
    char label[80];
    snprintf(label, sizeof label, "%s[%u]", what, index);
    return ::nfs::diff::CompareWords(label, &ours, &theirs, 10);
}

using WideThisFloat = long double NFS_THISCALL(const void*, float);
using WideFloat = long double(float);

// Обычные числа: там, где на входе не-число делает ответом не-число всё,
// ветка ниже не проверяется вовсе.
const float kPlain[] = {0.0f,  1.0f,  -1.0f,   0.5f,   -0.25f, 3.0f,
                        -7.5f, 100.0f, 1e-8f,  1e8f,   0.1f,   -0.3f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

// ---------------------------------------------------------- 0x00653850

// Таблица: пара «значение, ключ», значение первым. Указатель по +0x00, число
// пар по +0x04.
const float kTablePlain[] = {
    1.0f, 0.0f, 3.0f, 1.0f, -2.0f, 2.0f, 0.5f, 3.0f, 7.0f, 4.0f,
};
// Ключи почти совпадают: разность уходит под миллионную, и берётся плоская
// ветка вместо деления.
const float kTableTight[] = {
    1.0f, 0.0f, 3.0f, 1e-8f, -2.0f, 2e-8f, 0.5f, 3e-8f, 7.0f, 4e-8f,
};
// Не-число среди ключей: обе маски в шаге поиска спрашиваются именно им.
const float kTableWild[] = {
    1.0f, 0.0f, 3.0f, kNaN, -2.0f, 2.0f, 0.5f, kInf, 7.0f, 4.0f,
};
const float* const kTables[] = {kTablePlain, kTableTight, kTableWild};
const unsigned kTableCount = sizeof(kTables) / sizeof(kTables[0]);

int InterpolateTrailingKeyTableCase() {
    WideThisFloat* const original =
        nfs::OriginalAt<WideThisFloat>(0x00653850);

    const float keys[] = {-1.0f, 0.0f,  0.5f,   1.0f,  1.5f,  2.0f,
                          2.5f,  3.0f,  3.5f,   4.0f,  4.5f,  1e-8f,
                          2e-8f, 5e-8f, kNaN,   kInf,  kNegInf, kNegZero,
                          1e30f, -1e30f};

    int bad = 0;
    unsigned label = 0;
    for (unsigned t = 0; t < kTableCount; ++t) {
        for (int count = 0; count <= 5; ++count) {
            for (unsigned k = 0; k < sizeof(keys) / sizeof(keys[0]); ++k) {
                ResetAll();
                g_object.SeedPointer(0x00, g_object, kArray);
                g_object.SeedWord(0x04, static_cast<unsigned>(count));
                for (unsigned i = 0; i < 10; ++i) {
                    g_object.Seed(kArray + i * 4, kTables[t][i]);
                }

                const long double left = nfs::math::InterpolateTrailingKeyTable(
                    g_object.Ours(), keys[k]);
                const long double right = original(g_object.Theirs(), keys[k]);

                bad += CompareWide("InterpolateTrailingKeyTable", label, left,
                                   right);
                char name[64];
                snprintf(name, sizeof name, "InterpolateTrailingKeyTable[%u]",
                         label++);
                bad += g_object.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x005CE120

int PointInsideQuadXZCase() {
    using Fn = bool(const float*, const float*, const float*, const float*,
                    const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005ce120);

    // Пять точек по три слова подряд в одном блоке: читаются только первое и
    // третье, второе обязано остаться заливкой.
    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        ResetAll();
        for (unsigned p = 0; p < 5; ++p) {
            for (unsigned w = 0; w < 3; ++w) {
                g_blockA.Seed(kArray + (p * 4 + w) * 4,
                              kQuietValues[(base + p * 3 + w * 7) %
                                           kQuietValueCount]);
            }
        }
        const float* const a = Array(g_blockA, true);
        const bool ours = nfs::math::PointInsideQuadXZ(a, a + 4, a + 8, a + 12,
                                                       a + 16);
        const float* const b = Array(g_blockA, false);
        const bool theirs = original(b, b + 4, b + 8, b + 12, b + 16);
        bad += CompareBool("PointInsideQuadXZ", label++, ours, theirs);
    }

    // Настоящий четырёхугольник: точка внутри, снаружи и на каждой стороне.
    // Без него все четыре поворота считаются на мусоре и первый же отвечает
    // «снаружи», а остальные три остаются непройденными.
    const float corners[] = {
        -1.0f, 0.0f, -1.0f,   1.0f, 0.0f, -1.0f,
         1.0f, 0.0f,  1.0f,  -1.0f, 0.0f,  1.0f,
    };
    const float probes[] = {
        0.0f,  0.0f,  0.0f,   2.0f, 0.0f,  0.0f,    -2.0f, 0.0f, 0.0f,
        0.0f,  0.0f,  2.0f,   0.0f, 0.0f, -2.0f,     1.0f, 0.0f, 0.0f,
        -1.0f, 0.0f,  0.0f,   0.0f, 0.0f,  1.0f,     1.0f, 0.0f, 1.0f,
        1e-9f, 0.0f,  1.0f,   kNaN, 0.0f,  0.0f,     0.0f, 0.0f, kNaN,
        kInf,  0.0f,  0.0f,   1e30f, 0.0f, 1e30f,
    };
    for (unsigned p = 0; p * 3 < sizeof(probes) / sizeof(probes[0]); ++p) {
        for (unsigned turn = 0; turn < 2; ++turn) {
            ResetAll();
            for (unsigned w = 0; w < 3; ++w) {
                g_blockA.Seed(kArray + w * 4, probes[p * 3 + w]);
            }
            for (unsigned c = 0; c < 4; ++c) {
                // Второй обход — тот же четырёхугольник, обойдённый в другую
                // сторону: знак всех четырёх поворотов меняется разом.
                const unsigned from = turn == 0 ? c : 3 - c;
                for (unsigned w = 0; w < 3; ++w) {
                    g_blockA.Seed(kArray + ((c + 1) * 4 + w) * 4,
                                  corners[from * 3 + w]);
                }
            }
            const float* const a = Array(g_blockA, true);
            const bool ours =
                nfs::math::PointInsideQuadXZ(a, a + 4, a + 8, a + 12, a + 16);
            const float* const b = Array(g_blockA, false);
            const bool theirs = original(b, b + 4, b + 8, b + 12, b + 16);
            bad += CompareBool("PointInsideQuadXZ", label++, ours, theirs);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00496CC0

int UnpackSignedAndUnsignedQuadsCase() {
    using Fn = void NFS_THISCALL(const void*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00496cc0);

    const unsigned short words[] = {0, 1, 0x7fff, 0x8000, 0xffff, 0x4000,
                                    0x1234, 0xabcd};

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < sizeof(words) / sizeof(words[0]); ++base) {
        ResetAll();
        for (unsigned i = 0; i < 8; ++i) {
            g_object.SeedShort(i * 2, static_cast<short>(
                words[(base + i * 3) % (sizeof(words) / sizeof(words[0]))]));
        }

        nfs::math::UnpackSignedAndUnsignedQuads(g_object.Ours(),
                                                Array(g_blockA, true));
        original(g_object.Theirs(), Array(g_blockA, false));

        char name[64];
        snprintf(name, sizeof name, "UnpackSignedAndUnsignedQuads[%u]",
                 label++);
        bad += g_blockA.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- повороты строк

// Оба поворота устроены одинаково: четыре строки по шестнадцать байт, два
// слова каждой переносятся как есть. Проверяются они и порознь, и на месте —
// оригинал держит переносимую составляющую в регистре именно ради этого.
int TurnRowsCase(unsigned address, const char* what,
                 void (*ours)(const void*, float, void*)) {
    using Fn = void(const void*, float, void*);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    const float turns[] = {0.0f,   0.25f, 0.5f,  1.0f,  -0.25f, 0.125f,
                           1e-8f,  1e8f,  kNaN,  kInf,  kNegZero, 0.3333f};

    int bad = 0;
    unsigned label = 0;
    for (unsigned t = 0; t < sizeof(turns) / sizeof(turns[0]); ++t) {
        for (unsigned base = 0; base < kPlainCount; ++base) {
            for (unsigned inPlace = 0; inPlace < 2; ++inPlace) {
                ResetAll();
                for (unsigned i = 0; i < 16; ++i) {
                    g_blockA.Seed(kArray + i * 4,
                                  kPlain[(base + i * 5) % kPlainCount]);
                }

                if (inPlace != 0) {
                    ours(Array(g_blockA, true), turns[t],
                         Array(g_blockA, true));
                    original(Array(g_blockA, false), turns[t],
                             Array(g_blockA, false));
                    char name[64];
                    snprintf(name, sizeof name, "%s[%u]", what, label++);
                    bad += g_blockA.Compare(name);
                } else {
                    ours(Array(g_blockA, true), turns[t], Array(g_out, true));
                    original(Array(g_blockA, false), turns[t],
                             Array(g_out, false));
                    char name[64];
                    snprintf(name, sizeof name, "%s[%u]", what, label++);
                    bad += g_out.Compare(name);
                    bad += g_blockA.Compare(name);
                }
            }
        }
    }
    return bad;
}

int TurnRowsAboutFirstAxisCase() {
    return TurnRowsCase(0x005c6ae0, "TurnRowsAboutFirstAxis",
                        &nfs::math::TurnRowsAboutFirstAxis);
}

int TurnRowsAboutThirdAxisCase() {
    return TurnRowsCase(0x005c6c80, "TurnRowsAboutThirdAxis",
                        &nfs::math::TurnRowsAboutThirdAxis);
}

// ---------------------------------------------------------- 0x005CAB00

int MultiplyMatricesBufferedCase() {
    using Fn = void(const void*, const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005cab00);

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kPlainCount; ++base) {
        // Три расположения: приёмник свой, приёмник совпадает с левым и с
        // правым. Ради последних двух оригинал и считает в буфер.
        for (unsigned where = 0; where < 3; ++where) {
            ResetAll();
            for (unsigned i = 0; i < 16; ++i) {
                g_blockA.Seed(kArray + i * 4,
                              kPlain[(base + i * 5) % kPlainCount]);
                g_blockB.Seed(kArray + i * 4,
                              kPlain[(base + i * 7 + 3) % kPlainCount]);
            }

            char name[64];
            snprintf(name, sizeof name, "MultiplyMatricesBuffered[%u]",
                     label++);
            if (where == 0) {
                nfs::math::MultiplyMatricesBuffered(
                    Array(g_blockA, true), Array(g_blockB, true),
                    Array(g_out, true));
                original(Array(g_blockA, false), Array(g_blockB, false),
                         Array(g_out, false));
                bad += g_out.Compare(name);
            } else if (where == 1) {
                nfs::math::MultiplyMatricesBuffered(
                    Array(g_blockA, true), Array(g_blockB, true),
                    Array(g_blockA, true));
                original(Array(g_blockA, false), Array(g_blockB, false),
                         Array(g_blockA, false));
            } else {
                nfs::math::MultiplyMatricesBuffered(
                    Array(g_blockA, true), Array(g_blockB, true),
                    Array(g_blockB, true));
                original(Array(g_blockA, false), Array(g_blockB, false),
                         Array(g_blockB, false));
            }
            bad += g_blockA.Compare(name);
            bad += g_blockB.Compare(name);
        }
    }

    // Особые значения отдельным заходом: в произведении четырёх слагаемых
    // одно не-число решает всё, и обычные наборы про него не спрашивают.
    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        ResetAll();
        for (unsigned i = 0; i < 16; ++i) {
            g_blockA.Seed(kArray + i * 4,
                          kQuietValues[(base + i * 5) % kQuietValueCount]);
            g_blockB.Seed(kArray + i * 4,
                          kQuietValues[(base + i * 7 + 3) % kQuietValueCount]);
        }
        nfs::math::MultiplyMatricesBuffered(Array(g_blockA, true),
                                            Array(g_blockB, true),
                                            Array(g_out, true));
        original(Array(g_blockA, false), Array(g_blockB, false),
                 Array(g_out, false));
        char name[64];
        snprintf(name, sizeof name, "MultiplyMatricesBuffered[%u]", label++);
        bad += g_out.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x006BDA80

int SineByPolynomialCase() {
    WideFloat* const original = nfs::OriginalAt<WideFloat>(0x006bda80);

    // Углы по обе стороны от каждой границы свёртки: полный оборот, половина
    // и четверть. Не-число сюда не идёт: второй цикл оригинала на нём не
    // кончается, и это его собственное свойство, а не оплошность.
    const float angles[] = {
        0.0f,      kNegZero,  1e-8f,     -1e-8f,    0.5f,      1.0f,
        1.5707963f, 1.5707964f, 3.1415925f, 3.1415927f, 3.1415929f, 4.712389f,
        6.2831851f, 6.2831853f, 6.2831855f, 7.0f,      -0.5f,     -1.0f,
        -3.1415927f, -6.2831853f, -7.0f,   12.566371f, 100.0f,   -100.0f,
    };

    int bad = 0;
    unsigned label = 0;
    for (unsigned a = 0; a < sizeof(angles) / sizeof(angles[0]); ++a) {
        const long double left = nfs::math::SineByPolynomial(angles[a]);
        const long double right = original(angles[a]);
        bad += CompareWide("SineByPolynomial", label++, left, right);
    }
    return bad;
}

// ---------------------------------------------------------- 0x006E8F50

int ComputeBoxInertiaCase() {
    using Fn = float*(float*, float, float, float, float, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x006e8f50);

    const float sides[] = {0.0f,   1.0f,   0.5f,    1e-8f, 1e8f,
                           -1.0f,  0.1f,   1.7320508f, kNaN, kInf};
    const unsigned kSideCount = sizeof(sides) / sizeof(sides[0]);

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kSideCount; ++base) {
        for (unsigned m = 0; m < kSideCount; ++m) {
            ResetAll();
            for (unsigned i = 0; i < 3; ++i) {
                g_blockB.Seed(kArray + i * 4, sides[(base + i * 3) % kSideCount]);
            }

            float* const ours = nfs::math::ComputeBoxInertia(
                Array(g_out, true), sides[m], sides[base],
                sides[(base + 1) % kSideCount], sides[(base + 2) % kSideCount],
                Array(g_blockB, true));
            float* const theirs = original(
                Array(g_out, false), sides[m], sides[base],
                sides[(base + 1) % kSideCount], sides[(base + 2) % kSideCount],
                Array(g_blockB, false));

            char name[64];
            snprintf(name, sizeof name, "ComputeBoxInertia[%u]", label++);
            if (ours != Array(g_out, true) || theirs != Array(g_out, false)) {
                printf("    %s: ответом должен быть приёмник\n", name);
                ++bad;
            }
            bad += g_out.Compare(name);
            bad += g_blockB.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0045FC60

int GrowBoxBySphereCase() {
    using Fn = void(float*, float*, const float*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045fc60);

    // Радиус и середина подобраны так, чтобы разность и сумма не ложились в
    // float точно: пять граней из шести оригинал округляет в слот, а шестую
    // держит широкой, и различить это можно только такими числами.
    const float radii[] = {0.0f,  1.0f,   1e-8f, 1e8f,   0.1f,
                           -1.0f, kNaN,   kInf,  3.3333333f};
    const float centres[] = {0.0f, 1.0f, -1.0f, 1e-8f, 1e8f, 0.1f,
                             kNaN, kInf, 7.7777777f};
    const unsigned kRadiusCount = sizeof(radii) / sizeof(radii[0]);
    const unsigned kCentreCount = sizeof(centres) / sizeof(centres[0]);

    int bad = 0;
    unsigned label = 0;
    for (unsigned r = 0; r < kRadiusCount; ++r) {
        for (unsigned c = 0; c < kCentreCount; ++c) {
            for (unsigned b = 0; b < kCentreCount; ++b) {
                ResetAll();
                for (unsigned i = 0; i < 3; ++i) {
                    g_blockA.Seed(kArray + i * 4,
                                  centres[(b + i) % kCentreCount]);
                    g_blockB.Seed(kArray + i * 4,
                                  centres[(b + i * 2 + 1) % kCentreCount]);
                    g_object.Seed(kArray + i * 4,
                                  centres[(c + i * 3) % kCentreCount]);
                }

                nfs::math::GrowBoxBySphere(Array(g_blockA, true),
                                           Array(g_blockB, true),
                                           Array(g_object, true), radii[r]);
                original(Array(g_blockA, false), Array(g_blockB, false),
                         Array(g_object, false), radii[r]);

                char name[64];
                snprintf(name, sizeof name, "GrowBoxBySphere[%u]", label++);
                bad += g_blockA.Compare(name);
                bad += g_blockB.Compare(name);
                bad += g_object.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00603EB0

int AdvanceThreeClampedCase() {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00603eb0);

    // Сумма проверяется на верхнюю границу ШИРОКОЙ, а на нижнюю и в дело —
    // округлённой: `fst` на 0x00603EB7 кладёт копию в слот, не снимая
    // широкое значение со стека. Шаги подобраны так, чтобы сумма садилась
    // на единицу почти точно.
    const float fields[] = {0.0f,  1.0f,   0.5f,   0.99999994f, 1.0000001f,
                            -1.0f, 1e-8f,  0.9999999f, kNaN,    kInf,
                            kNegZero, 0.44f};
    const float steps[] = {0.0f,  1e-8f,  0.01f,   -0.01f,  1.0f,
                           -1.0f, 0.5f,   1e-30f,  kNaN,    kInf,
                           5.9604645e-8f, 0.55999994f};
    const unsigned kFieldCount = sizeof(fields) / sizeof(fields[0]);
    const unsigned kStepCount = sizeof(steps) / sizeof(steps[0]);

    int bad = 0;
    unsigned label = 0;
    for (unsigned f = 0; f < kFieldCount; ++f) {
        for (unsigned s = 0; s < kStepCount; ++s) {
            ResetAll();
            for (unsigned i = 0; i < 3; ++i) {
                g_object.Seed(i * 4, fields[(f + i * 4) % kFieldCount]);
            }

            nfs::math::AdvanceThreeClamped(g_object.Ours(), steps[s]);
            original(g_object.Theirs(), steps[s]);

            char name[64];
            snprintf(name, sizeof name, "AdvanceThreeClamped[%u]", label++);
            bad += g_object.Compare(name);
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00653850, "InterpolateTrailingKeyTable",
              InterpolateTrailingKeyTableCase);
NFS_DIFF_CASE(0x005ce120, "PointInsideQuadXZ", PointInsideQuadXZCase);
NFS_DIFF_CASE(0x00496cc0, "UnpackSignedAndUnsignedQuads",
              UnpackSignedAndUnsignedQuadsCase);
NFS_DIFF_CASE(0x005c6ae0, "TurnRowsAboutFirstAxis", TurnRowsAboutFirstAxisCase);
NFS_DIFF_CASE(0x005c6c80, "TurnRowsAboutThirdAxis", TurnRowsAboutThirdAxisCase);
NFS_DIFF_CASE(0x005cab00, "MultiplyMatricesBuffered",
              MultiplyMatricesBufferedCase);
NFS_DIFF_CASE(0x006bda80, "SineByPolynomial", SineByPolynomialCase);
NFS_DIFF_CASE(0x006e8f50, "ComputeBoxInertia", ComputeBoxInertiaCase);
NFS_DIFF_CASE(0x0045fc60, "GrowBoxBySphere", GrowBoxBySphereCase);
NFS_DIFF_CASE(0x00603eb0, "AdvanceThreeClamped", AdvanceThreeClampedCase);
