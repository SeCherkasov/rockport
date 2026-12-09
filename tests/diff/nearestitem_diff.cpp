#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x0076C9B0 — зонд по кускам объёма: точка переводится в его систему,
// отсекается по собственному ящику объёма, и дальше обходится список кусков в
// поисках ближайшего, до которого точка достаёт.
//
// Заглушек здесь нет. Обход по вызываемым (0x007632B0, 0x00486610, 0x00763BB0,
// 0x00402690, 0x00767790, 0x007624F0, 0x00763B40 и всё, что зовут они) — это
// пятнадцать тел, и импортов среди них нет ни одного: всё считается по данным,
// которые кладёт стенд. Поэтому обе стороны идут в образ целиком, и невидимого
// у разбора нет.
//
// Данные собраны так, чтобы за ними стояла настоящая геометрия, а не заливка.
//
//   объём   +0x00..+0x08, +0x20..+0x28 и +0x30..+0x38 — строки и перенос
//           преобразования, которое строит 0x007632B0; при погашенных битах
//           +0x12 средняя строка у него своя, (0, 1, 0). Собраны единичными,
//           чтобы точка попадала в местные координаты как есть и вход стенда
//           отвечал ящику +0x0C и +0x2C напрямую;
//   список  слово числа в +0x00, куски по 0x10 байт с +0x10: три вещественных
//           положения, слово радиуса в +0x0C и слово смещения к записи в
//           +0x0E. Радиус приходит в вычисление как `<0x008B493C> = 0.0625`
//           на единицу;
//   запись  восемь байт на строку: три шестнадцатибитные координаты, а
//           +0x06 первой строки — число вершин, +0x0E второй — маска. Строки
//           множатся на `<0x00905CF4> = 1/128` и складываются с положением
//           куска, то есть треугольники лежат вокруг него. Байты +0x16 и
//           +0x17 строки уходят в блок ответа как +0x2C и +0x2D, и по второму
//           из них 0x00763BB0 и отбирает: бит 0x08 гасит строку, а всё, что
//           совпало с маской объекта в `ecx`, — тоже.
//
// Маска записи в +0x0E проверяется дважды: сперва как отказ целиком
// (`test edx,eax` в 0x00763BB3 против первого слова объекта), потом битом
// 0x02 — им 0x00763BB0 выбирает, каким из двух обходов идти. Объект стенда
// держит 0x00000110, поэтому маска 0x0100 отвергает кусок на входе, 0x0002
// уводит в первый обход, 0x0000 — во второй.

namespace nfs::math {
unsigned char NFS_THISCALL FindNearestItem_76c9b0(void* self, const float* probe,
                                                  void* volume, void* sink,
                                                  float* distance);
}  // namespace nfs::math

namespace {

using nfs::diff::CompareInt;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = unsigned char NFS_THISCALL(void*, const float*, void*, void*,
                                      float*);

Twin<0x10> g_self;
Twin<0x40> g_volume;
Twin<0x200> g_list;
Twin<0x40> g_sink;
Twin<0x10> g_distance;

const unsigned kItemBase = 0x10u;
const unsigned kItemSize = 0x10u;
const unsigned kRecordBase = 0x90u;
const unsigned kRecordSize = 0x40u;

float g_probe[4];

void Reset(unsigned count) {
    g_self.Fill(0x4b);
    g_volume.Fill(0x4b);
    g_list.Fill(0x4b);
    g_sink.Fill(0x4b);
    g_distance.Fill(0x4b);

    // Младшая половина сходится с байтом признака строки, старшая — со словом
    // маски записи; ни одна не задета по умолчанию.
    g_self.SeedWord(0x00u, 0x00000110u);

    g_volume.Seed(0x00u, 1.0f);
    g_volume.Seed(0x04u, 0.0f);
    g_volume.Seed(0x08u, 0.0f);
    g_volume.Seed(0x0cu, 20.0f);
    g_volume.SeedByte(0x12u, 0x00);
    g_volume.SeedByte(0x13u, 0x00);
    g_volume.Seed(0x20u, 0.0f);
    g_volume.Seed(0x24u, 0.0f);
    g_volume.Seed(0x28u, 1.0f);
    g_volume.Seed(0x2cu, 30.0f);
    g_volume.Seed(0x30u, 0.0f);
    g_volume.Seed(0x34u, 0.0f);
    g_volume.Seed(0x38u, 0.0f);
    g_volume.SeedPointer(0x1cu, g_list, 0u);

    g_list.SeedShort(0x00u, static_cast<short>(count));
}

void Item(unsigned index, float x, float y, float z, unsigned short radius,
          unsigned record) {
    const unsigned base = kItemBase + index * kItemSize;
    g_list.Seed(base + 0x00u, x);
    g_list.Seed(base + 0x04u, y);
    g_list.Seed(base + 0x08u, z);
    g_list.SeedShort(base + 0x0cu, static_cast<short>(radius));
    g_list.SeedShort(base + 0x0eu,
                     static_cast<short>(kRecordBase + record * kRecordSize -
                                        kItemBase));
}

// Строка записи: три координаты в сто двадцать восьмых и два байта признака.
// У строк 0 и 1 байтов признака нет: их места заняты словом числа вершин
// (+0x06) и словом маски (+0x0E), и писать туда нельзя — число вершин и есть
// граница обхода.
void Row(unsigned record, unsigned row, short x, short y, short z,
         unsigned char tag, unsigned char flags) {
    const unsigned base = kRecordBase + record * kRecordSize + row * 8u;
    g_list.SeedShort(base + 0x00u, x);
    g_list.SeedShort(base + 0x02u, y);
    g_list.SeedShort(base + 0x04u, z);
    if (row >= 2u) {
        g_list.SeedByte(base + 0x06u, tag);
        g_list.SeedByte(base + 0x07u, flags);
    }
}

void Record(unsigned record, unsigned short vertices, unsigned short mask) {
    const unsigned base = kRecordBase + record * kRecordSize;
    // Строки 0 и 1 отдают свои +0x06 и +0x0E под число вершин и маску: их
    // признаки там не живут, и обход их не спрашивает.
    g_list.SeedShort(base + 0x06u, static_cast<short>(vertices));
    g_list.SeedShort(base + 0x0eu, static_cast<short>(mask));
}

int Run(const char* what, unsigned label, float x, float y, float z) {
    char name[96];
    snprintf(name, sizeof name, "%s[%u]", what, label);

    g_probe[0] = x;
    g_probe[1] = y;
    g_probe[2] = z;
    g_probe[3] = 0.0f;

    ResetCoprocessor();
    const int ours = nfs::math::FindNearestItem_76c9b0(
        g_self.Ours(), g_probe, g_volume.Ours(), g_sink.Ours(),
        static_cast<float*>(g_distance.Ours()));

    ResetCoprocessor();
    const int theirs = nfs::OriginalAt<Fn>(0x0076c9b0u)(
        g_self.Theirs(), g_probe, g_volume.Theirs(), g_sink.Theirs(),
        static_cast<float*>(g_distance.Theirs()));

    int bad = CompareInt(name, label, ours, theirs);
    bad += g_self.Compare(name);
    bad += g_volume.Compare(name);
    bad += g_list.Compare(name);
    bad += g_sink.Compare(name);
    bad += g_distance.Compare(name);
    return bad;
}

// Треугольник вокруг куска: горизонтальный, приподнятый на `lift`
// сто двадцать восьмых, и с наклоном `tilt` по третьей вершине.
void Triangle(unsigned record, short lift, short tilt, unsigned char flags) {
    Row(record, 0u, -256, lift, -256, 0x01, flags);
    Row(record, 1u, 256, lift, -256, 0x02, flags);
    Row(record, 2u, 0, static_cast<short>(lift + tilt), 256, 0x03, flags);
    Row(record, 3u, -256, static_cast<short>(lift + tilt), 256, 0x04, flags);
    Row(record, 4u, 256, static_cast<short>(lift - tilt), 0, 0x05, flags);
}

// Тот же треугольник во всю ширину слова: сто двадцать восьмые дают четверть
// тысячи единиц, и точка у самой границы ящика попадает внутрь него. Без этого
// ящик ничего не решает — кусок отсекается геометрией раньше, и правка порога
// отвечает нулём.
void WideTriangle(unsigned record, short lift, short tilt) {
    Row(record, 0u, -32000, lift, -32000, 0x01, 0x00);
    Row(record, 1u, 32000, lift, -32000, 0x02, 0x00);
    Row(record, 2u, 0, static_cast<short>(lift + tilt), 32000, 0x03, 0x00);
    Row(record, 3u, -32000, static_cast<short>(lift + tilt), 32000, 0x04, 0x00);
    Row(record, 4u, 32000, static_cast<short>(lift - tilt), 0, 0x05, 0x00);
}

int NearestItemCase() {
    int bad = 0;
    unsigned label = 0;

    // Списка нет вовсе, и списка нет пустого: оба ответа — ноль, и оба
    // читаются до ящика.
    Reset(0u);
    g_volume.SeedNull(0x1cu);
    bad += Run("списка нет", label++, 0.0f, 4.0f, 0.0f);

    Reset(0u);
    bad += Run("список пуст", label++, 0.0f, 4.0f, 0.0f);

    // Ящик: четыре отказа порознь и попадание внутрь. Границы 20 и 30, и
    // равенство границе отказом не является.
    {
        static const float kProbes[][3] = {
            {0.0f, 4.0f, 0.0f},    {20.0f, 4.0f, 30.0f},
            {-20.0f, 4.0f, -30.0f}, {20.5f, 4.0f, 0.0f},
            {-20.5f, 4.0f, 0.0f},  {0.0f, 4.0f, 30.5f},
            {0.0f, 4.0f, -30.5f},  {1e30f, 4.0f, 0.0f},
            {0.0f, 4.0f, -1e30f},
        };
        for (unsigned p = 0; p < sizeof(kProbes) / sizeof(kProbes[0]); ++p) {
            Reset(1u);
            Item(0u, 0.0f, 0.0f, 0.0f, 64u, 0u);
            Record(0u, 5u, 0x0002u);
            Triangle(0u, 0, 32, 0x00);
            bad += Run("ящик", label++, kProbes[p][0], kProbes[p][1],
                       kProbes[p][2]);
        }
    }

    // Ровно на границе и сразу за ней. Радиус здесь предельный, а треугольник
    // во всю ширину слова: отбирает именно ящик, и видно, что порог у него
    // строгий и что по z спрашивается своя граница, а не граница по x.
    {
        static const float kProbes[][3] = {
            {20.0f, 4.0f, 0.0f},   {-20.0f, 4.0f, 0.0f},
            {0.0f, 4.0f, 30.0f},   {0.0f, 4.0f, -30.0f},
            {0.0f, 4.0f, 25.0f},   {0.0f, 4.0f, -25.0f},
            {19.5f, 4.0f, 29.5f},  {-19.5f, 4.0f, -29.5f},
            {20.0f, 4.0f, 30.0f},  {-20.0f, 4.0f, -30.0f},
        };
        for (unsigned p = 0; p < sizeof(kProbes) / sizeof(kProbes[0]); ++p) {
            Reset(1u);
            Item(0u, 0.0f, 0.0f, 0.0f, 0xffffu, 0u);
            Record(0u, 5u, 0x0002u);
            WideTriangle(0u, -128, 24);
            bad += Run("на границе", label++, kProbes[p][0], kProbes[p][1],
                       kProbes[p][2]);
        }
    }

    // Радиус: слово масштабируется на 0.0625, и попадание нестрогим не
    // считается. Кусок стоит в четырёх, точка в нуле — расстояние ровно 4,
    // и слово 64 даёт ровно его. Треугольник здесь во всю ширину нарочно:
    // на узком точка отсекается геометрией раньше радиуса, и правка порога
    // отвечает нулём, ничего при этом не проверив.
    {
        static const unsigned short kRadii[] = {0u,  32u,  63u,    64u,
                                                65u, 200u, 0xffffu};
        for (unsigned r = 0; r < sizeof(kRadii) / sizeof(kRadii[0]); ++r) {
            Reset(1u);
            Item(0u, 4.0f, 0.0f, 0.0f, kRadii[r], 0u);
            Record(0u, 5u, 0x0002u);
            WideTriangle(0u, -128, 24);
            bad += Run("радиус", label++, 0.0f, 4.0f, 0.0f);
        }
        // По z и вперемешку: сумма квадратов складывается z, потом x, и
        // одинаковые слагаемые об этом порядке не говорят ничего.
        static const float kSpots[][2] = {{0.0f, 4.0f},  {3.0f, 4.0f},
                                          {-4.0f, 0.0f}, {2.5f, -3.5f}};
        for (unsigned s = 0; s < sizeof(kSpots) / sizeof(kSpots[0]); ++s) {
            for (unsigned r = 0; r < sizeof(kRadii) / sizeof(kRadii[0]); ++r) {
                Reset(1u);
                Item(0u, kSpots[s][0], 0.0f, kSpots[s][1], kRadii[r], 0u);
                Record(0u, 5u, 0x0002u);
                WideTriangle(0u, -128, 24);
                bad += Run("радиус по двум осям", label++, 0.0f, 4.0f, 0.0f);
            }
        }
    }

    // Маска записи: отказ на входе, первый обход, второй обход.
    {
        static const unsigned short kMasks[] = {0x0100u, 0x0002u, 0x0000u,
                                                0x0001u, 0x0003u};
        for (unsigned m = 0; m < sizeof(kMasks) / sizeof(kMasks[0]); ++m) {
            Reset(1u);
            Item(0u, 0.0f, 0.0f, 0.0f, 200u, 0u);
            Record(0u, 5u, kMasks[m]);
            Triangle(0u, 0, 32, 0x00);
            bad += Run("маска записи", label++, 0.0f, 4.0f, 0.0f);
        }
    }

    // Признак строки: 0x08 гасит её, 0x10 сходится с маской объекта.
    {
        static const unsigned char kFlags[] = {0x00u, 0x08u, 0x10u, 0x18u};
        for (unsigned f = 0; f < sizeof(kFlags) / sizeof(kFlags[0]); ++f) {
            for (unsigned m = 0; m < 2u; ++m) {
                Reset(1u);
                Item(0u, 0.0f, 0.0f, 0.0f, 200u, 0u);
                Record(0u, 5u, m == 0u ? 0x0002u : 0x0000u);
                Triangle(0u, 0, 32, kFlags[f]);
                bad += Run("признак строки", label++, 0.0f, 4.0f, 0.0f);
            }
        }
    }

    // Бит +0x12 объёма выбирает, какой гранью считается попадание: при нём
    // требуется строго выше, без него — строго ниже, и равенство не проходит
    // ни там, ни там.
    {
        static const float kHeights[] = {-4.0f, -0.5f, -0.25f, 0.0f,
                                         0.25f, 0.5f,  4.0f};
        for (unsigned h = 0; h < sizeof(kHeights) / sizeof(kHeights[0]); ++h) {
            for (unsigned face = 0; face < 2u; ++face) {
                Reset(1u);
                Item(0u, 0.0f, 0.0f, 0.0f, 200u, 0u);
                Record(0u, 5u, 0x0002u);
                Triangle(0u, 0, 0, 0x00);
                g_volume.SeedByte(0x12u, static_cast<unsigned char>(face));
                bad += Run("грань", label++, 0.0f, kHeights[h], 0.0f);
            }
        }
    }

    // Высота над плоскостью: строго положительная и строго меньшая лучшей.
    {
        static const float kHeights[] = {-1.0f, 0.0f, 0.0625f, 1.0f, 8.0f,
                                         100.0f};
        for (unsigned h = 0; h < sizeof(kHeights) / sizeof(kHeights[0]); ++h) {
            Reset(1u);
            Item(0u, 0.0f, 0.0f, 0.0f, 200u, 0u);
            Record(0u, 5u, 0x0002u);
            Triangle(0u, -128, 24, 0x00);
            bad += Run("высота", label++, 0.3f, kHeights[h], 0.7f);
        }
    }

    // Несколько кусков: побеждает строго меньшая высота, и порядок виден по
    // тому, чей блок осел в приёмнике.
    {
        static const short kLifts[][3] = {
            {-128, -256, -384}, {-384, -256, -128}, {-256, -128, -384},
            {-256, -256, -256}, {-128, -128, -256},
        };
        for (unsigned r = 0; r < sizeof(kLifts) / sizeof(kLifts[0]); ++r) {
            Reset(3u);
            for (unsigned i = 0; i < 3u; ++i) {
                Item(i, 0.0f, 0.0f, 0.0f, 200u, i);
                Record(i, 5u, 0x0002u);
                Triangle(i, kLifts[r][i], 24,
                         static_cast<unsigned char>(0x20u << i));
            }
            bad += Run("три куска", label++, 0.3f, 4.0f, 0.7f);
        }
    }

    // Отказ посреди обхода не трогает ни лучшего, ни ответа: средний кусок
    // отвергается радиусом, признаком и маской по очереди.
    {
        for (unsigned kind = 0; kind < 3u; ++kind) {
            Reset(3u);
            for (unsigned i = 0; i < 3u; ++i) {
                Item(i, 0.0f, 0.0f, 0.0f, 200u, i);
                Record(i, 5u, 0x0002u);
                Triangle(i, static_cast<short>(-128 - 128 * static_cast<int>(i)),
                         24, static_cast<unsigned char>(0x20u << i));
            }
            if (kind == 0u) {
                Item(1u, 0.0f, 0.0f, 0.0f, 1u, 1u);
            } else if (kind == 1u) {
                Triangle(1u, -256, 24, 0x08u);
            } else {
                Record(1u, 5u, 0x0100u);
            }
            bad += Run("отказ посреди", label++, 0.3f, 4.0f, 0.7f);
        }
    }

    // Число вершин: обход идёт по числу минус два, и на двух и меньше не
    // начинается вовсе.
    {
        static const unsigned short kCounts[] = {0u, 1u, 2u, 3u, 4u, 5u};
        for (unsigned c = 0; c < sizeof(kCounts) / sizeof(kCounts[0]); ++c) {
            for (unsigned m = 0; m < 2u; ++m) {
                Reset(1u);
                Item(0u, 0.0f, 0.0f, 0.0f, 200u, 0u);
                Record(0u, kCounts[c], m == 0u ? 0x0002u : 0x0000u);
                Triangle(0u, -128, 24, 0x00);
                bad += Run("число вершин", label++, 0.3f, 4.0f, 0.7f);
            }
        }
    }

    // Число кусков перечитывается каждый виток: слово списка меняется на
    // четвёртом, и обход это видеть не должен — оно читается заново.
    {
        Reset(4u);
        for (unsigned i = 0; i < 4u; ++i) {
            Item(i, 0.0f, 0.0f, 0.0f, 200u, i % 3u);
            Record(i % 3u, 5u, 0x0002u);
            Triangle(i % 3u, static_cast<short>(-128 - 64 * static_cast<int>(i)),
                     24, static_cast<unsigned char>(0x20u << (i % 3u)));
        }
        bad += Run("четыре куска", label++, 0.3f, 4.0f, 0.7f);
    }

    // Неудобные числа: доли, у которых сумма и её округление лежат по разные
    // стороны порога, и особые значения в самой точке.
    {
        static const float kProbes[][3] = {
            {0.1f, 0.3f, 0.7f},   {0.35f, 1.0000001f, 0.65f},
            {-0.1f, 2.5000002f, 0.9f}, {19.999f, 0.1f, -29.999f},
            {0.0f, 1e-30f, 0.0f}, {0.0f, -1e-30f, 0.0f},
        };
        for (unsigned p = 0; p < sizeof(kProbes) / sizeof(kProbes[0]); ++p) {
            for (unsigned face = 0; face < 2u; ++face) {
                Reset(2u);
                Item(0u, 0.0f, 0.0f, 0.0f, 200u, 0u);
                Item(1u, 0.5f, 0.0f, -0.5f, 200u, 1u);
                Record(0u, 5u, 0x0002u);
                Record(1u, 5u, 0x0000u);
                Triangle(0u, -1, 3, 0x20u);
                Triangle(1u, -2, 5, 0x40u);
                g_volume.SeedByte(0x12u, static_cast<unsigned char>(face));
                bad += Run("доли", label++, kProbes[p][0], kProbes[p][1],
                           kProbes[p][2]);
            }
        }
    }

    // Не-число по высоте: три особых значения в средней составляющей точки.
    // Ящик их не отсекает — сравнения там `!(a > b)`, и несравнимый ответ
    // проходит, — а до грани куска они доходят живыми. На них две проверки
    // грани перестают быть отрицанием друг друга: обе неверны сразу, и кусок
    // отбрасывается при погашенном бите +0x12 и при взведённом.
    {
        static const float kHeights[] = {
            ::nfs::diff::kNaN, ::nfs::diff::kInf, ::nfs::diff::kNegInf,
        };
        for (unsigned h = 0; h < sizeof(kHeights) / sizeof(kHeights[0]); ++h) {
            for (unsigned face = 0; face < 2u; ++face) {
                Reset(2u);
                Item(0u, 0.0f, 0.0f, 0.0f, 400u, 0u);
                Item(1u, 0.5f, 0.0f, -0.5f, 400u, 1u);
                Record(0u, 5u, 0x0002u);
                Record(1u, 5u, 0x0000u);
                WideTriangle(0u, -1, 3);
                WideTriangle(1u, -2, 5);
                g_volume.SeedByte(0x12u, static_cast<unsigned char>(face));
                bad += Run("высота не число", label++, 0.25f, kHeights[h],
                           -0.125f);
            }
        }
    }

    // Перенос преобразования: до сих пор +0x30..+0x38 объёма стояли нулями, и
    // третий аргумент 0x007632B0 при этом ничего не решал — он выбирает как
    // раз, брать перенос из объёма или обнулить его. С ненулевым переносом
    // местная точка съезжает, и выбор становится виден.
    {
        static const float kShifts[][3] = {
            {3.5f, -1.25f, 2.0f},
            {-7.0f, 0.5f, -11.5f},
            {0.125f, 0.0f, 0.0f},
        };
        for (unsigned s = 0; s < sizeof(kShifts) / sizeof(kShifts[0]); ++s) {
            for (unsigned face = 0; face < 2u; ++face) {
                Reset(2u);
                Item(0u, 0.0f, 0.0f, 0.0f, 400u, 0u);
                Item(1u, 0.5f, 0.0f, -0.5f, 400u, 1u);
                Record(0u, 5u, 0x0002u);
                Record(1u, 5u, 0x0000u);
                WideTriangle(0u, -1, 3);
                WideTriangle(1u, -2, 5);
                g_volume.Seed(0x30u, kShifts[s][0]);
                g_volume.Seed(0x34u, kShifts[s][1]);
                g_volume.Seed(0x38u, kShifts[s][2]);
                g_volume.SeedByte(0x12u, static_cast<unsigned char>(face));
                bad += Run("перенос кадра", label++, 0.25f, 4.0f, -0.125f);
            }
        }
    }

    // Равные высоты: два одинаковых куска, разведённые только по горизонтали
    // на столько, чтобы обход дошёл до обоих. Второй даёт ровно ту же высоту,
    // что и первый, и упирается в `!(travelled < best)` равенством — а это
    // единственное место, где округление высоты до слова вообще слышно:
    // сравнение с уже сохранённым лучшим. Точка при этом взята долями, чтобы
    // разность не была точной в двоичном.
    {
        static const float kSpots[][3] = {
            {0.1f, 0.30000001f, 0.7f},
            {-0.35f, 1.7000002f, 0.65f},
            {0.9f, -0.10000001f, -0.45f},
        };
        for (unsigned p = 0; p < sizeof(kSpots) / sizeof(kSpots[0]); ++p) {
            Reset(3u);
            for (unsigned i = 0; i < 3u; ++i) {
                Item(i, 0.0f, 0.0f, 0.0f, 400u, i);
                Record(i, 5u, 0x0002u);
                WideTriangle(i, -3, 7);
            }
            bad += Run("равные высоты", label++, kSpots[p][0], kSpots[p][1],
                       kSpots[p][2]);
        }
    }

    // Дальняя высота. Округление высоты до слова слышно только там, где
    // младший разряд слова шире, чем разница между двумя кусками: при
    // высоте порядка 1e30 шаг слова — порядка 1e23, и два куска, чьи грани
    // разведены на сто двадцать восьмую, дают одно и то же слово и разные
    // широкие значения. Тогда `!(travelled < best)` отвечает по-разному
    // округлённым и широким, и победитель меняется. На обычных высотах эта
    // правка не кусается вовсе: всё, что читает высоту, — два сравнения и
    // запись в слово, и разница в младшем разряде до них не доходит.
    {
        // Окно узкое с обеих сторон: младший разряд слова обязан быть шире
        // ста двадцать восьмой (высота больше 65 536), а младший разряд
        // широкого — уже её (высота меньше 7e16).
        static const float kHeights[] = {
            6.5536e7f, 1.0e8f, 1.0e10f, 1.0e12f, 1.0e15f, 3.3e7f,
        };
        // Знак наклона решает, в какую сторону округляется первый кусок, а от
        // этого и зависит, разойдутся ли ответы: при округлении вниз лучшее
        // оказывается меньше широкого и второй кусок не берётся ни там, ни
        // там. Оба знака берутся поэтому подряд.
        for (unsigned h = 0; h < sizeof(kHeights) / sizeof(kHeights[0]); ++h) {
            for (unsigned sign = 0; sign < 2u; ++sign) {
                Reset(4u);
                for (unsigned i = 0; i < 4u; ++i) {
                    const int lift = (sign == 0u)
                                         ? -(3 + static_cast<int>(i))
                                         : (3 + static_cast<int>(i));
                    Item(i, 0.0f, 0.0f, 0.0f, 400u, i);
                    Record(i, 5u, 0x0002u);
                    WideTriangle(i, static_cast<short>(lift),
                                 static_cast<short>(7 + static_cast<int>(i)));
                }
                bad += Run("дальняя высота", label++, 0.1f, kHeights[h], -0.3f);
            }
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0076c9b0, "FindNearestItem", NearestItemCase);
