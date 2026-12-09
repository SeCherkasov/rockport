#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom16.cpp — восьми подмен шестнадцатой полосы:
// расстояние до головы двух списков, разворот объекта в четыре строки,
// кватернион в аффинную, разлив одного числа по спадающему трапу, две
// прогулки по дереву четвертей (байтовая и словная), квадрат расстояния до
// пролёта и коробка вокруг массива точек.
//
// Наружу полоса не зовёт вовсе, и потому годится стенду целиком. Из образа
// она берёт две головы списков (0x00919694 и 0x00919704) и семнадцать
// вещественных констант — потолок 100000 по 0x00892FA4, половина по
// 0x008933D4, ноль и единица по 0x00890968 и 0x0089096C и шестнадцать весов
// трапа по 0x008C5D64..0x008C5D9C и 0x008B2AEC.
//
// Масок `fnstsw` здесь двадцать одна, и разбирается каждая по своему адресу:
//
//   * `test ah,0x5` с `jnp` (0x004BA0C4) — уходит строгое «меньше»,
//     «несравнимы» остаётся: потолок берёт себе и не-число;
//   * `test ah,0x5` с `jp` (0x004BA131, 0x0073D5FE, 0x0073D605, 0x0073D622,
//     0x0073D6FF, 0x0073D706, 0x0073D723, 0x00762827, 0x007671E7,
//     0x00767212, 0x00767241) — уходят «больше», «равно» и «несравнимы»
//     разом, остаётся строгое «меньше»: обычное `x < y`, и не-число по нему
//     НЕ идёт;
//   * `test ah,0x41` с `jne` (0x0073D59D, 0x0073D5BB, 0x0073D69D,
//     0x0073D6BB, 0x0076285B, 0x007671FC, 0x0076722A, 0x00767257) —
//     «несравнимы» уходит вместе с «меньше» и «равно»: обычные `x > y` и
//     `!(x > y)`.
//
// Округлений посреди выражения двадцать четыре: 0x004BA129 (копия второго
// расстояния, положенная рядом с широким), 0x00620121..0x00620141 (строка
// векторного произведения), 0x006201A0..0x006201C4 (оттянутая назад строка),
// 0x005AFF65..0x005AFFA3 (восемь произведений кватерниона из девяти),
// 0x0073D5EC и 0x0073D6ED (середина вниз у обеих прогулок — в отличие от
// середины поперёк, которая сравнивается широкой), 0x007627E1, 0x007627F4,
// 0x00762815 и 0x00762889 (пролёт, доля вдоль него и одна из двух разностей).
//
// Ответ у двух тел шире объявленного: `NearestLeadingEntryDistance` отдаёт
// то, что оставил `fsqrt`, а `SquaredDistanceToSpanXZ` кончает на `faddp` по
// всем трём своим путям. Сверяются они во всю ширину регистра.

namespace nfs::math {

long double NearestLeadingEntryDistance(const void* point);
void NFS_THISCALL SpreadFrameFromObject(const void* self, void* result,
                                        unsigned char wanted,
                                        unsigned char drawnBack);
void NFS_THISCALL FEQuaternion_GetMatrix(const void* self, void* result);
void SpreadValueDownRamp(void* source, void* destination);
int NFS_THISCALL ProbeByteCellTree(const void* self, float across, float down);
int NFS_THISCALL ProbeWordCellTree(const void* self, float across, float down);
long double NFS_THISCALL SquaredDistanceToSpanXZ(const void* self,
                                                 const void* point);
void BoundPointArray(const void* points, unsigned count, void* lowest,
                     void* highest);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareInt;
using ::nfs::diff::kInf;
using ::nfs::diff::kNaN;
using ::nfs::diff::kNegInf;
using ::nfs::diff::kNegZero;
using ::nfs::diff::kQuietValueCount;
using ::nfs::diff::kQuietValues;
using ::nfs::diff::MakeWritable;
using ::nfs::diff::Twin;

Twin<0x100> g_self;
Twin<0x100> g_a;
Twin<0x100> g_b;
Twin<0x100> g_c;
Twin<0x140> g_out;

void ResetAll() {
    g_self.Fill(0xcd);
    g_a.Fill(0xa5);
    g_b.Fill(0x5a);
    g_c.Fill(0x93);
    g_out.Fill(0x3c);
}

// Ответ снимается во всю ширину регистра сопроцессора, а не в ширину типа:
// оригинал кончает на `fsqrt` или `faddp`, и что осталось в st(0), то и есть
// ответ. Значащих байт у `long double` на i386 десять, остальные два — набивка.
int CompareWide(const char* what, unsigned index, long double ours,
                long double theirs) {
    char label[80];
    snprintf(label, sizeof label, "%s[%u]", what, index);
    return ::nfs::diff::CompareWords(label, &ours, &theirs, 10);
}

// Обычные числа: на точных двоичных значениях округление посреди выражения
// не слышно по построению, и половина находок стенда приходит отсюда.
const float kPlain[] = {0.0f,   1.0f,   -1.0f, 0.5f,  -0.25f, 3.0f,
                        -7.5f,  100.0f, 1e-8f, 1e8f,  0.1f,   -0.3f,
                        0.35f,  0.7f,   0.75f, -2.5f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

template <unsigned Size>
float* Floats(Twin<Size>& block, bool ours) {
    return reinterpret_cast<float*>(ours ? block.Ours() : block.Theirs());
}

// ---------------------------------------------------------- 0x004BA050

// Голова списка кольцевая: она указывает сама на себя у пустого списка, а у
// непустого — на поле связи первой записи, лежащее на четыре байта дальше её
// начала. Ноль и четвёрка проверяются оригиналом отдельно.
void SeedList(unsigned head, unsigned kind, void* entry, void* object) {
    unsigned value = 0;
    if (kind == 0) {
        value = head;
    } else if (kind == 1) {
        value = 0;
    } else if (kind == 2) {
        value = 4;
    } else {
        void** const slot = reinterpret_cast<void**>(
            static_cast<char*>(entry) + 0x1c);
        *slot = object;
        value = reinterpret_cast<unsigned>(entry) + 4u;
    }
    *reinterpret_cast<unsigned*>(head) = value;
}

int NearestLeadingEntryDistanceCase() {
    using Fn = long double(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004ba050);

    // Обе головы лежат на одной странице, но открывается каждая своя: у
    // стенда сырых байт `.data` хватает не до всякого адреса.
    MakeWritable(0x00919694, 4);
    MakeWritable(0x00919704, 4);

    int bad = 0;
    unsigned label = 0;
    for (unsigned firstKind = 0; firstKind < 4; ++firstKind) {
        for (unsigned secondKind = 0; secondKind < 4; ++secondKind) {
            for (unsigned base = 0; base < kQuietValueCount; ++base) {
                ResetAll();
                for (unsigned f = 0; f < 3; ++f) {
                    g_self.Seed(f * 4,
                                kQuietValues[(base + f) % kQuietValueCount]);
                    g_b.Seed(0x40 + f * 4,
                             kQuietValues[(base + 4 + f * 3) %
                                          kQuietValueCount]);
                    g_out.Seed(0x40 + f * 4,
                               kQuietValues[(base + 9 + f * 5) %
                                            kQuietValueCount]);
                }

                SeedList(0x00919694, firstKind, g_a.Ours(), g_b.Ours());
                SeedList(0x00919704, secondKind, g_c.Ours(), g_out.Ours());
                const long double ours =
                    nfs::math::NearestLeadingEntryDistance(g_self.Ours());

                SeedList(0x00919694, firstKind, g_a.Theirs(), g_b.Theirs());
                SeedList(0x00919704, secondKind, g_c.Theirs(), g_out.Theirs());
                const long double theirs = original(g_self.Theirs());

                char name[80];
                snprintf(name, sizeof name, "NearestLeadingEntryDistance[%u]",
                         label);
                bad += CompareWide("NearestLeadingEntryDistance", label++,
                                   ours, theirs);
                bad += g_self.Compare(name);
                bad += g_b.Compare(name);
                bad += g_out.Compare(name);
            }
        }
    }

    // Те же два живых списка на десятичных долях: корень из такой суммы
    // иррационален, и широкий ответ расходится с округлённым в первом же
    // разряде, которого у float нет.
    for (unsigned base = 0; base < kPlainCount; ++base) {
        ResetAll();
        for (unsigned f = 0; f < 3; ++f) {
            g_self.Seed(f * 4, kPlain[(base + f) % kPlainCount]);
            g_b.Seed(0x40 + f * 4, kPlain[(base + 4 + f * 3) % kPlainCount]);
            g_out.Seed(0x40 + f * 4, kPlain[(base + 9 + f * 5) % kPlainCount]);
        }

        SeedList(0x00919694, 3, g_a.Ours(), g_b.Ours());
        SeedList(0x00919704, 3, g_c.Ours(), g_out.Ours());
        const long double ours =
            nfs::math::NearestLeadingEntryDistance(g_self.Ours());

        SeedList(0x00919694, 3, g_a.Theirs(), g_b.Theirs());
        SeedList(0x00919704, 3, g_c.Theirs(), g_out.Theirs());
        const long double theirs = original(g_self.Theirs());

        char name[80];
        snprintf(name, sizeof name, "NearestLeadingEntryDistance[%u]", label);
        bad += CompareWide("NearestLeadingEntryDistance", label++, ours,
                           theirs);
        bad += g_self.Compare(name);
        bad += g_b.Compare(name);
        bad += g_out.Compare(name);
    }

    *reinterpret_cast<unsigned*>(0x00919694) = 0x00919694u;
    *reinterpret_cast<unsigned*>(0x00919704) = 0x00919704u;
    return bad;
}

// ---------------------------------------------------------- 0x006200F0

int SpreadFrameFromObjectCase() {
    using Fn = void NFS_THISCALL(const void*, void*, unsigned char,
                                 unsigned char);
    Fn* const original = nfs::OriginalAt<Fn>(0x006200f0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned flag = 0; flag < 2; ++flag) {
        for (unsigned wanted = 0; wanted < 2; ++wanted) {
            for (unsigned drawn = 0; drawn < 2; ++drawn) {
                for (unsigned base = 0; base < kQuietValueCount; ++base) {
                    ResetAll();
                    g_self.SeedWord(0x10, flag ? 0x00100000u : 0u);
                    g_self.Seed(0x14,
                                kQuietValues[(base + 2) % kQuietValueCount]);
                    for (unsigned f = 0; f < 3; ++f) {
                        g_self.Seed(f * 4,
                                    kQuietValues[(base + f) %
                                                 kQuietValueCount]);
                        g_self.Seed(0x20 + f * 4,
                                    kQuietValues[(base + 5 + f * 3) %
                                                 kQuietValueCount]);
                        g_self.Seed(0x30 + f * 4,
                                    kQuietValues[(base + 11 + f * 4) %
                                                 kQuietValueCount]);
                    }

                    nfs::math::SpreadFrameFromObject(
                        g_self.Ours(), g_out.Ours(),
                        static_cast<unsigned char>(wanted),
                        static_cast<unsigned char>(drawn));
                    original(g_self.Theirs(), g_out.Theirs(),
                             static_cast<unsigned char>(wanted),
                             static_cast<unsigned char>(drawn));

                    char name[64];
                    snprintf(name, sizeof name, "SpreadFrameFromObject[%u]",
                             label++);
                    bad += g_self.Compare(name);
                    bad += g_out.Compare(name);
                }
            }
        }
    }

    // Десятичные доли и вызов на месте: оригинал читает объект и пишет ответ
    // вперемешку, и наложение здесь — не мнимая опасность.
    for (unsigned place = 0; place < 2; ++place) {
        for (unsigned base = 0; base < kPlainCount; ++base) {
            ResetAll();
            g_self.SeedWord(0x10, 0x00100000u);
            g_self.Seed(0x14, kPlain[(base + 2) % kPlainCount]);
            for (unsigned f = 0; f < 3; ++f) {
                g_self.Seed(f * 4, kPlain[(base + f) % kPlainCount]);
                g_self.Seed(0x20 + f * 4,
                            kPlain[(base + 5 + f * 3) % kPlainCount]);
                g_self.Seed(0x30 + f * 4,
                            kPlain[(base + 11 + f * 4) % kPlainCount]);
            }

            void* const oursResult = place ? g_self.Ours() : g_out.Ours();
            void* const theirsResult = place ? g_self.Theirs() : g_out.Theirs();
            nfs::math::SpreadFrameFromObject(g_self.Ours(), oursResult, 1, 1);
            original(g_self.Theirs(), theirsResult, 1, 1);

            char name[64];
            snprintf(name, sizeof name, "SpreadFrameFromObject[%u]", label++);
            bad += g_self.Compare(name);
            bad += g_out.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x005AFF50

int QuaternionSelfToAffineSummedCase() {
    using Fn = void NFS_THISCALL(const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005aff50);

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        for (unsigned step = 1; step <= 5; ++step) {
            ResetAll();
            for (unsigned f = 0; f < 4; ++f) {
                g_self.Seed(f * 4,
                            kQuietValues[(base + f * step) % kQuietValueCount]);
            }

            nfs::math::FEQuaternion_GetMatrix(g_self.Ours(),
                                                    g_out.Ours());
            original(g_self.Theirs(), g_out.Theirs());

            char name[64];
            snprintf(name, sizeof name, "FEQuaternion_GetMatrix[%u]",
                     label++);
            bad += g_self.Compare(name);
            bad += g_out.Compare(name);
        }
    }

    for (unsigned place = 0; place < 2; ++place) {
        for (unsigned base = 0; base < kPlainCount; ++base) {
            for (unsigned step = 1; step <= 3; ++step) {
                ResetAll();
                for (unsigned f = 0; f < 4; ++f) {
                    g_self.Seed(f * 4,
                                kPlain[(base + f * step) % kPlainCount]);
                }

                void* const oursResult = place ? g_self.Ours() : g_out.Ours();
                void* const theirsResult =
                    place ? g_self.Theirs() : g_out.Theirs();
                nfs::math::FEQuaternion_GetMatrix(g_self.Ours(),
                                                        oursResult);
                original(g_self.Theirs(), theirsResult);

                char name[64];
                snprintf(name, sizeof name, "FEQuaternion_GetMatrix[%u]",
                         label++);
                bad += g_self.Compare(name);
                bad += g_out.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x008226B4

int SpreadValueDownRampCase() {
    using Fn = void(void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x008226b4);

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        for (unsigned fill = 0; fill < kQuietValueCount; fill += 3) {
            ResetAll();
            g_a.Seed(0x00, kQuietValues[base]);
            for (unsigned slot = 0; slot < 16; ++slot) {
                g_out.Seed(slot * 4,
                           kQuietValues[(fill + slot) % kQuietValueCount]);
            }

            nfs::math::SpreadValueDownRamp(g_a.Ours(), g_out.Ours());
            original(g_a.Theirs(), g_out.Theirs());

            char name[64];
            snprintf(name, sizeof name, "SpreadValueDownRamp[%u]", label++);
            bad += g_a.Compare(name);
            bad += g_out.Compare(name);
        }
    }

    // Источник внутри приёмника: оригинал перечитывает его перед каждым из
    // шестнадцати шагов и гасит только в конце.
    const unsigned kInside[] = {0x00, 0x20, 0x3c};
    for (unsigned place = 0; place < 3; ++place) {
        for (unsigned base = 0; base < kPlainCount; ++base) {
            ResetAll();
            for (unsigned slot = 0; slot < 16; ++slot) {
                g_out.Seed(slot * 4, kPlain[(base + slot) % kPlainCount]);
            }

            char* const oursSource =
                static_cast<char*>(g_out.Ours()) + kInside[place];
            char* const theirsSource =
                static_cast<char*>(g_out.Theirs()) + kInside[place];
            nfs::math::SpreadValueDownRamp(oursSource, g_out.Ours());
            original(theirsSource, g_out.Theirs());

            char name[64];
            snprintf(name, sizeof name, "SpreadValueDownRamp[%u]", label++);
            bad += g_out.Compare(name);
        }
    }

    // И он же врозь, на десятичных долях.
    for (unsigned base = 0; base < kPlainCount; ++base) {
        ResetAll();
        g_a.Seed(0x00, kPlain[base]);
        for (unsigned slot = 0; slot < 16; ++slot) {
            g_out.Seed(slot * 4, kPlain[(base + slot * 3) % kPlainCount]);
        }

        nfs::math::SpreadValueDownRamp(g_a.Ours(), g_out.Ours());
        original(g_a.Theirs(), g_out.Theirs());

        char name[64];
        snprintf(name, sizeof name, "SpreadValueDownRamp[%u]", label++);
        bad += g_a.Compare(name);
        bad += g_out.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x0073D560

// Дерево четвертей: узел — четыре ссылки подряд, ссылка ноль в первой из них
// кончает прогулку, и ответом становится вторая. Здесь оно на два яруса:
// корень уводит в лист по трём четвертям и в ветку по одной.
void SeedByteTree(Twin<0x100>& block, bool empty) {
    static const unsigned char kRoot[4] = {1, 2, 3, 4};
    static const unsigned char kBranch[4] = {5, 6, 7, 8};
    for (unsigned byte = 0; byte < 0x40; ++byte) { block.SeedByte(byte, 0); }
    if (empty) {
        block.SeedByte(0x01, 0x99);
        return;
    }
    for (unsigned q = 0; q < 4; ++q) { block.SeedByte(q, kRoot[q]); }
    for (unsigned q = 0; q < 4; ++q) { block.SeedByte(2 * 4 + q, kBranch[q]); }
    static const unsigned char kAnswer[9] = {0,    0x11, 0x22, 0x33, 0x44,
                                             0x55, 0x66, 0x77, 0x88};
    for (unsigned node = 1; node <= 8; ++node) {
        if (node == 2) { continue; }
        block.SeedByte(node * 4 + 1, kAnswer[node]);
    }
}

void SeedWordTree(Twin<0x100>& block, bool empty) {
    static const short kRoot[4] = {1, 2, 3, 4};
    static const short kBranch[4] = {5, 6, 7, 8};
    for (unsigned byte = 0; byte < 0x80; ++byte) { block.SeedByte(byte, 0); }
    if (empty) {
        block.SeedShort(0x02, 0x0999);
        return;
    }
    for (unsigned q = 0; q < 4; ++q) { block.SeedShort(q * 2, kRoot[q]); }
    for (unsigned q = 0; q < 4; ++q) {
        block.SeedShort(2 * 8 + q * 2, kBranch[q]);
    }
    static const short kAnswer[9] = {0,      0x0111, 0x0222, 0x0333, 0x0444,
                                     0x0555, 0x0666, 0x0777, 0x0888};
    for (unsigned node = 1; node <= 8; ++node) {
        if (node == 2) { continue; }
        block.SeedShort(node * 8 + 2, kAnswer[node]);
    }
}

// Коробка кладётся обеими ориентациями. Оригинал сужает её в одну сторону, а
// сторожевая проверка на входе читает те же четыре поля в другую, и какое из
// двух прочтений было задумано, код не говорит; поэтому спрашиваются оба.
void SeedBox(Twin<0x100>& block, unsigned orientation, float low, float high) {
    if (orientation == 0) {
        block.Seed(0x04, high);
        block.Seed(0x08, high);
        block.Seed(0x0c, low);
        block.Seed(0x10, low);
    } else {
        block.Seed(0x04, low);
        block.Seed(0x08, low);
        block.Seed(0x0c, high);
        block.Seed(0x10, high);
    }
}

template <class Walk>
int CellTreeCase(const char* what, unsigned address, Walk* ours,
                 unsigned treeOffset, void (*seedTree)(Twin<0x100>&, bool)) {
    using Fn = int NFS_THISCALL(const void*, float, float);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    Twin<0x100>& tree = g_b;

    int bad = 0;
    unsigned label = 0;
    for (unsigned empty = 0; empty < 2; ++empty) {
        for (unsigned orientation = 0; orientation < 2; ++orientation) {
            for (unsigned across = 0; across < kQuietValueCount; ++across) {
                for (unsigned down = 0; down < kQuietValueCount; ++down) {
                    ResetAll();
                    SeedBox(g_a, orientation, -8.0f, 8.0f);
                    seedTree(tree, empty != 0);
                    g_self.SeedPointer(0x08, g_a);
                    g_self.SeedPointer(treeOffset, tree);

                    const int mine = ours(g_self.Ours(), kQuietValues[across],
                                          kQuietValues[down]);
                    const int theirs = original(g_self.Theirs(),
                                                kQuietValues[across],
                                                kQuietValues[down]);

                    char name[80];
                    snprintf(name, sizeof name, "%s[%u]", what, label);
                    bad += CompareInt(what, label++, mine, theirs);
                    bad += g_self.Compare(name);
                    bad += g_a.Compare(name);
                    bad += tree.Compare(name);
                }
            }
        }
    }

    // Десятичные доли и коробка, чья середина не ложится в float ровно: на
    // ней и слышно, широкой или округлённой сравнивают каждую из двух.
    for (unsigned across = 0; across < kPlainCount; ++across) {
        for (unsigned down = 0; down < kPlainCount; ++down) {
            ResetAll();
            SeedBox(g_a, 0, -0.3f, 0.7f);
            seedTree(tree, false);
            g_self.SeedPointer(0x08, g_a);
            g_self.SeedPointer(treeOffset, tree);

            const int mine =
                ours(g_self.Ours(), kPlain[across], kPlain[down]);
            const int theirs =
                original(g_self.Theirs(), kPlain[across], kPlain[down]);

            char name[80];
            snprintf(name, sizeof name, "%s[%u]", what, label);
            bad += CompareInt(what, label++, mine, theirs);
            bad += g_self.Compare(name);
            bad += g_a.Compare(name);
            bad += tree.Compare(name);
        }
    }
    return bad;
}

int ProbeByteCellTreeCase() {
    return CellTreeCase("ProbeByteCellTree", 0x0073d560,
                        nfs::math::ProbeByteCellTree, 0x18, SeedByteTree);
}

int ProbeWordCellTreeCase() {
    return CellTreeCase("ProbeWordCellTree", 0x0073d660,
                        nfs::math::ProbeWordCellTree, 0x1c, SeedWordTree);
}

// ---------------------------------------------------------- 0x007627B0

int SquaredDistanceToSpanXZCase() {
    using Fn = long double NFS_THISCALL(const void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x007627b0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        for (unsigned recip = 0; recip < kQuietValueCount; ++recip) {
            ResetAll();
            g_self.Seed(0x00, kQuietValues[base]);
            g_self.Seed(0x08, kQuietValues[(base + 3) % kQuietValueCount]);
            g_self.Seed(0x10, kQuietValues[(base + 7) % kQuietValueCount]);
            g_self.Seed(0x18, kQuietValues[(base + 11) % kQuietValueCount]);
            g_self.Seed(0x1c, kQuietValues[recip]);
            g_a.Seed(0x00, kQuietValues[(base + 5) % kQuietValueCount]);
            g_a.Seed(0x08, kQuietValues[(base + 9) % kQuietValueCount]);

            const long double mine =
                nfs::math::SquaredDistanceToSpanXZ(g_self.Ours(), g_a.Ours());
            const long double theirs =
                original(g_self.Theirs(), g_a.Theirs());

            char name[80];
            snprintf(name, sizeof name, "SquaredDistanceToSpanXZ[%u]", label);
            bad += CompareWide("SquaredDistanceToSpanXZ", label++, mine,
                               theirs);
            bad += g_self.Compare(name);
            bad += g_a.Compare(name);
        }
    }

    // Пролёт из единицы в ноль по обеим осям и точка, гуляющая по долям: доля
    // вдоль пролёта попадает и до начала, и внутрь, и за конец.
    for (unsigned across = 0; across < kPlainCount; ++across) {
        for (unsigned through = 0; through < kPlainCount; ++through) {
            ResetAll();
            g_self.Seed(0x00, -0.3f);
            g_self.Seed(0x08, 0.1f);
            g_self.Seed(0x10, 0.7f);
            g_self.Seed(0x18, 1.1f);
            g_self.Seed(0x1c, 0.35f);
            g_a.Seed(0x00, kPlain[across]);
            g_a.Seed(0x08, kPlain[through]);

            const long double mine =
                nfs::math::SquaredDistanceToSpanXZ(g_self.Ours(), g_a.Ours());
            const long double theirs =
                original(g_self.Theirs(), g_a.Theirs());

            char name[80];
            snprintf(name, sizeof name, "SquaredDistanceToSpanXZ[%u]", label);
            bad += CompareWide("SquaredDistanceToSpanXZ", label++, mine,
                               theirs);
            bad += g_self.Compare(name);
            bad += g_a.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00767180

int BoundPointArrayCase() {
    using Fn = void(const void*, unsigned, void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00767180);

    int bad = 0;
    unsigned label = 0;
    for (unsigned count = 0; count <= 4; ++count) {
        for (unsigned base = 0; base < kQuietValueCount; ++base) {
            ResetAll();
            for (unsigned point = 0; point < count; ++point) {
                for (unsigned f = 0; f < 3; ++f) {
                    g_self.Seed(point * 0x10 + f * 4,
                                kQuietValues[(base + point * 4 + f) %
                                             kQuietValueCount]);
                }
            }

            nfs::math::BoundPointArray(g_self.Ours(), count, g_a.Ours(),
                                       g_b.Ours());
            original(g_self.Theirs(), count, g_a.Theirs(), g_b.Theirs());

            char name[64];
            snprintf(name, sizeof name, "BoundPointArray[%u]", label++);
            bad += g_self.Compare(name);
            bad += g_a.Compare(name);
            bad += g_b.Compare(name);
        }
    }

    // Оба ответа в один блок и точки в него же: оригинал перечитывает и
    // границу, и точку у каждой из шести проверок, и наложение здесь законно.
    for (unsigned count = 1; count <= 3; ++count) {
        for (unsigned base = 0; base < kPlainCount; ++base) {
            ResetAll();
            for (unsigned point = 0; point < count; ++point) {
                for (unsigned f = 0; f < 3; ++f) {
                    g_self.Seed(0x20 + point * 0x10 + f * 4,
                                kPlain[(base + point * 4 + f) % kPlainCount]);
                }
            }

            char* const oursPoints = static_cast<char*>(g_self.Ours()) + 0x20;
            char* const theirsPoints =
                static_cast<char*>(g_self.Theirs()) + 0x20;
            nfs::math::BoundPointArray(oursPoints, count, g_self.Ours(),
                                       static_cast<char*>(g_self.Ours()) +
                                           0x10);
            original(theirsPoints, count, g_self.Theirs(),
                     static_cast<char*>(g_self.Theirs()) + 0x10);

            char name[64];
            snprintf(name, sizeof name, "BoundPointArray[%u]", label++);
            bad += g_self.Compare(name);
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x004ba050, "NearestLeadingEntryDistance",
              NearestLeadingEntryDistanceCase);
NFS_DIFF_CASE(0x006200f0, "SpreadFrameFromObject", SpreadFrameFromObjectCase);
NFS_DIFF_CASE(0x005aff50, "FEQuaternion_GetMatrix",
              QuaternionSelfToAffineSummedCase);
NFS_DIFF_CASE(0x008226b4, "SpreadValueDownRamp", SpreadValueDownRampCase);
NFS_DIFF_CASE(0x0073d560, "ProbeByteCellTree", ProbeByteCellTreeCase);
NFS_DIFF_CASE(0x0073d660, "ProbeWordCellTree", ProbeWordCellTreeCase);
NFS_DIFF_CASE(0x007627b0, "SquaredDistanceToSpanXZ",
              SquaredDistanceToSpanXZCase);
NFS_DIFF_CASE(0x00767180, "BoundPointArray", BoundPointArrayCase);
