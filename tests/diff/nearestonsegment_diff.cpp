#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x0076CC10 — отрезочная форма зонда 0x0076C9B0: вместо точки берутся
// два конца, отрезок переводится в систему объёма, и по списку кусков ищется
// тот, до которого отрезок достаёт первым.
//
// Заглушек нет и здесь. Обход по вызываемым (0x007632B0, 0x005C8CC0,
// 0x005CAB00, 0x00486610, 0x00763E80, 0x0076C810, 0x00763B40 и всё, что зовут
// они) — четырнадцать тел, импортов среди них нет ни одного, и обе стороны
// идут в образ целиком.
//
// Данные те же, что у стенда 0x0076C9B0: объём с преобразованием и ящиком,
// список со словом числа и кусками по 0x10 байт, записи по 0x40 байта с
// шестнадцатибитными вершинами. Ящика здесь нет — эта форма его не спрашивает,
// — зато прибавились два конца отрезка: начало приходит строкой +0x30 кадра,
// конец отдельным аргументом, и оба переводятся в систему объёма.
//
// Отдельно замечено, что 0x00763E80 пишет в тот же массив, из которого выше
// взят отрезок: конец — это вход и выход разом, и следующий виток получает не
// исходный конец, а ближайшую к прошлому куску точку. Поэтому длина отрезка
// считается один раз до цикла, и стенд гоняет по несколько кусков подряд
// именно затем, чтобы это было видно.

namespace nfs::math {
unsigned char NFS_THISCALL FindNearestItemOnSegment_76cc10(void* self,
                                                           const void* frame,
                                                           const float* finish,
                                                           void* volume,
                                                           void* sink,
                                                           float* distance);
}  // namespace nfs::math

namespace {

using nfs::diff::CompareInt;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = unsigned char NFS_THISCALL(void*, const void*, const float*, void*,
                                      void*, float*);

Twin<0x10> g_self;
Twin<0x40> g_frame;
Twin<0x40> g_volume;
Twin<0x200> g_list;
Twin<0x40> g_sink;
Twin<0x10> g_distance;

const unsigned kItemBase = 0x10u;
const unsigned kItemSize = 0x10u;
const unsigned kRecordBase = 0x90u;
const unsigned kRecordSize = 0x40u;

float g_finish[4];

void Reset(unsigned count) {
    g_self.Fill(0x4b);
    g_frame.Fill(0x4b);
    g_volume.Fill(0x4b);
    g_list.Fill(0x4b);
    g_sink.Fill(0x4b);
    g_distance.Fill(0x4b);

    g_self.SeedWord(0x00u, 0x00000110u);

    // Объём: единичное преобразование, чтобы местные координаты сходились со
    // входом стенда напрямую.
    g_volume.Seed(0x00u, 1.0f);
    g_volume.Seed(0x04u, 0.0f);
    g_volume.Seed(0x08u, 0.0f);
    g_volume.Seed(0x0cu, 1000.0f);
    g_volume.SeedByte(0x12u, 0x00);
    g_volume.SeedByte(0x13u, 0x00);
    g_volume.Seed(0x20u, 0.0f);
    g_volume.Seed(0x24u, 0.0f);
    g_volume.Seed(0x28u, 1.0f);
    g_volume.Seed(0x2cu, 1000.0f);
    g_volume.Seed(0x30u, 0.0f);
    g_volume.Seed(0x34u, 0.0f);
    g_volume.Seed(0x38u, 0.0f);
    g_volume.SeedPointer(0x1cu, g_list, 0u);

    // Кадр: единичный поворот и начало отрезка в строке +0x30.
    for (unsigned row = 0; row < 4u; ++row) {
        for (unsigned column = 0; column < 4u; ++column) {
            g_frame.Seed(row * 0x10u + column * 4u,
                         row == column ? 1.0f : 0.0f);
        }
    }

    g_list.SeedShort(0x00u, static_cast<short>(count));
}

void Start(float x, float y, float z) {
    g_frame.Seed(0x30u, x);
    g_frame.Seed(0x34u, y);
    g_frame.Seed(0x38u, z);
}

// Поворот кадра на четверть оборота вокруг вертикали: произведение двух
// преобразований перестаёт быть единичным, и видно, что перемножаются
// именно перевёрнутые копии.
void TurnFrame() {
    g_frame.Seed(0x00u, 0.0f);
    g_frame.Seed(0x08u, -1.0f);
    g_frame.Seed(0x20u, 1.0f);
    g_frame.Seed(0x28u, 0.0f);
}

// Поворот самого объёма. Строку +0x10 у `own` объём не отдаёт: 0x007632B0 при
// снятых младших битах +0x12 кладёт туда (0,1,0), а при взведённых -- векторное
// произведение строк +0x20 и +0x00 (0x00444DC0). Берутся оба пути, и строки
// подобраны так, чтобы `own` не был ни симметричным, ни перестановочным с
// кадром: иначе перевёртывание копий и порядок сомножителей не видны.
void TurnVolume(bool crossed) {
    g_volume.Seed(0x00u, 0.0f);
    g_volume.Seed(0x04u, 0.25f);
    g_volume.Seed(0x08u, -1.0f);
    g_volume.Seed(0x20u, 1.0f);
    g_volume.Seed(0x24u, 0.5f);
    g_volume.Seed(0x28u, 0.0f);
    g_volume.SeedByte(0x12u, crossed ? 0x01 : 0x00);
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

// У строк 0 и 1 байтов признака нет: их места заняты словом числа вершин
// (+0x06) и словом маски (+0x0E).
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
    g_list.SeedShort(base + 0x06u, static_cast<short>(vertices));
    g_list.SeedShort(base + 0x0eu, static_cast<short>(mask));
}

void Triangle(unsigned record, short lift, short tilt, unsigned char flags) {
    Row(record, 0u, -32000, lift, -32000, 0x01, flags);
    Row(record, 1u, 32000, lift, -32000, 0x02, flags);
    Row(record, 2u, 0, static_cast<short>(lift + tilt), 32000, 0x03, flags);
    Row(record, 3u, -32000, static_cast<short>(lift + tilt), 32000, 0x04,
        flags);
    Row(record, 4u, 32000, static_cast<short>(lift - tilt), 0, 0x05, flags);
}

int Run(const char* what, unsigned label, float x, float y, float z) {
    char name[96];
    snprintf(name, sizeof name, "%s[%u]", what, label);

    g_finish[0] = x;
    g_finish[1] = y;
    g_finish[2] = z;
    g_finish[3] = 0.0f;

    ResetCoprocessor();
    const int ours = nfs::math::FindNearestItemOnSegment_76cc10(
        g_self.Ours(), g_frame.Ours(), g_finish, g_volume.Ours(),
        g_sink.Ours(), static_cast<float*>(g_distance.Ours()));

    ResetCoprocessor();
    const int theirs = nfs::OriginalAt<Fn>(0x0076cc10u)(
        g_self.Theirs(), g_frame.Theirs(), g_finish, g_volume.Theirs(),
        g_sink.Theirs(), static_cast<float*>(g_distance.Theirs()));

    int bad = CompareInt(name, label, ours, theirs);
    bad += g_self.Compare(name);
    bad += g_frame.Compare(name);
    bad += g_volume.Compare(name);
    bad += g_list.Compare(name);
    bad += g_sink.Compare(name);
    bad += g_distance.Compare(name);
    return bad;
}

int OnSegmentCase() {
    int bad = 0;
    unsigned label = 0;

    // Списка нет и список пуст. Первый проверяется до всей геометрии, второй
    // после неё: слово числа читается за двенадцать инструкций до перехода,
    // который на него смотрит, и вся работа с сопроцессором между ними флагов
    // не ставит.
    Reset(0u);
    g_volume.SeedNull(0x1cu);
    Start(0.0f, 4.0f, 0.0f);
    bad += Run("списка нет", label++, 10.0f, 4.0f, 0.0f);

    Reset(0u);
    Start(0.0f, 4.0f, 0.0f);
    bad += Run("список пуст", label++, 10.0f, 4.0f, 0.0f);

    // Отрезок нулевой длины: обратная длина уходит в деление на ноль, и
    // отбрасывать её нельзя — она попадает в 0x00763E80 множителем.
    {
        static const float kEnds[][3] = {
            {0.0f, 4.0f, 0.0f}, {0.0f, 4.0f, 1e-30f}, {1e30f, 4.0f, 0.0f},
        };
        for (unsigned e = 0; e < sizeof(kEnds) / sizeof(kEnds[0]); ++e) {
            Reset(1u);
            Start(0.0f, 4.0f, 0.0f);
            Item(0u, 0.0f, 0.0f, 0.0f, 200u, 0u);
            Record(0u, 5u, 0x0002u);
            Triangle(0u, -128, 24, 0x00);
            bad += Run("вырожденный отрезок", label++, kEnds[e][0],
                       kEnds[e][1], kEnds[e][2]);
        }
    }

    // Радиус: кусок отстоит от отрезка ровно на четыре, и слово 64 даёт
    // ровно четыре. Порог строгий.
    {
        static const unsigned short kRadii[] = {0u,  32u,  63u,    64u,
                                                65u, 200u, 0xffffu};
        static const float kSpots[][3] = {
            {0.0f, 0.0f, 4.0f}, {4.0f, 0.0f, 0.0f}, {0.0f, 4.0f, 0.0f},
            {2.5f, 0.0f, -3.5f},
        };
        for (unsigned s = 0; s < sizeof(kSpots) / sizeof(kSpots[0]); ++s) {
            for (unsigned r = 0; r < sizeof(kRadii) / sizeof(kRadii[0]); ++r) {
                Reset(1u);
                Start(-10.0f, 0.0f, 0.0f);
                Item(0u, kSpots[s][0], kSpots[s][1], kSpots[s][2], kRadii[r],
                     0u);
                Record(0u, 5u, 0x0002u);
                Triangle(0u, -256, 24, 0x00);
                bad += Run("радиус", label++, 10.0f, 0.0f, 0.0f);
            }
        }
    }

    // Маска записи и признак строки — те же три исхода, что и у точечной
    // формы: отказ на входе, первый обход, второй обход.
    {
        static const unsigned short kMasks[] = {0x0100u, 0x0002u, 0x0000u,
                                                0x0001u, 0x0003u};
        static const unsigned char kFlags[] = {0x00u, 0x08u, 0x10u};
        for (unsigned m = 0; m < sizeof(kMasks) / sizeof(kMasks[0]); ++m) {
            for (unsigned f = 0; f < sizeof(kFlags) / sizeof(kFlags[0]); ++f) {
                Reset(1u);
                Start(-10.0f, 2.0f, 0.0f);
                Item(0u, 0.0f, 0.0f, 0.0f, 400u, 0u);
                Record(0u, 5u, kMasks[m]);
                Triangle(0u, -256, 24, kFlags[f]);
                bad += Run("маска и признак", label++, 10.0f, 2.0f, 0.0f);
            }
        }
    }

    // Число вершин: обход идёт по числу минус два.
    {
        static const unsigned short kCounts[] = {0u, 1u, 2u, 3u, 4u, 5u};
        for (unsigned c = 0; c < sizeof(kCounts) / sizeof(kCounts[0]); ++c) {
            Reset(1u);
            Start(-10.0f, 2.0f, 0.0f);
            Item(0u, 0.0f, 0.0f, 0.0f, 400u, 0u);
            Record(0u, kCounts[c], 0x0002u);
            Triangle(0u, -256, 24, 0x00);
            bad += Run("число вершин", label++, 10.0f, 2.0f, 0.0f);
        }
    }

    // Несколько кусков подряд. Конец отрезка каждый виток переписывается
    // ближайшей точкой прошлого куска, поэтому порядок здесь существен сам по
    // себе, а не только через выбор лучшего.
    {
        static const float kRows[][3] = {
            {-6.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 3.0f}, {6.0f, 0.0f, 0.5f},
        };
        for (unsigned mix = 0; mix < 3u; ++mix) {
            Reset(3u);
            Start(-10.0f, 1.0f, 0.0f);
            for (unsigned i = 0; i < 3u; ++i) {
                const unsigned pick = mix == 0u ? i : (mix == 1u ? 2u - i
                                                                : (i + 1u) % 3u);
                Item(i, kRows[pick][0], kRows[pick][1], kRows[pick][2], 400u,
                     i);
                Record(i, 5u, 0x0002u);
                Triangle(i, static_cast<short>(-256 - 64 * static_cast<int>(i)),
                         24, 0x00);
            }
            bad += Run("три куска", label++, 10.0f, 1.0f, 0.0f);
        }
    }

    // Отказ посреди обхода не трогает ни лучшего, ни конца отрезка.
    {
        for (unsigned kind = 0; kind < 3u; ++kind) {
            Reset(3u);
            Start(-10.0f, 1.0f, 0.0f);
            for (unsigned i = 0; i < 3u; ++i) {
                Item(i, -6.0f + 6.0f * static_cast<float>(i), 0.0f, 1.0f, 400u,
                     i);
                Record(i, 5u, 0x0002u);
                Triangle(i, static_cast<short>(-256 - 64 * static_cast<int>(i)),
                         24, 0x00);
            }
            if (kind == 0u) {
                Item(1u, 0.0f, 0.0f, 1.0f, 1u, 1u);
            } else if (kind == 1u) {
                Triangle(1u, -320, 24, 0x08u);
            } else {
                Record(1u, 5u, 0x0100u);
            }
            bad += Run("отказ посреди", label++, 10.0f, 1.0f, 0.0f);
        }
    }

    // Повёрнутый кадр: произведение двух перевёрнутых копий перестаёт быть
    // единичным, и в 0x0076C810 уходит именно оно.
    {
        static const float kEnds[][3] = {
            {10.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 10.0f}, {-7.0f, 2.0f, 7.0f},
        };
        for (unsigned e = 0; e < sizeof(kEnds) / sizeof(kEnds[0]); ++e) {
            Reset(2u);
            TurnFrame();
            Start(-10.0f, 1.0f, 0.0f);
            Item(0u, -3.0f, 0.0f, 1.0f, 400u, 0u);
            Item(1u, 3.0f, 0.0f, -1.0f, 400u, 1u);
            Record(0u, 5u, 0x0002u);
            Record(1u, 5u, 0x0000u);
            Triangle(0u, -256, 24, 0x00);
            Triangle(1u, -320, 40, 0x00);
            bad += Run("повёрнутый кадр", label++, kEnds[e][0], kEnds[e][1],
                       kEnds[e][2]);
        }
    }

    // Неудобные числа и особые значения: доли, у которых сумма и её округление
    // расходятся, и концы, приходящие бесконечностью и не-числом.
    {
        static const float kEnds[][3] = {
            {10.1f, 0.3f, 0.7f},   {9.35f, 1.0000001f, 0.65f},
            {-0.1f, 2.5000002f, 0.9f}, {1e30f, 0.1f, -1e30f},
            {1e-30f, 0.0f, 1e-30f}, {0.30000001f, 0.7f, -0.35f},
        };
        for (unsigned e = 0; e < sizeof(kEnds) / sizeof(kEnds[0]); ++e) {
            for (unsigned turn = 0; turn < 2u; ++turn) {
                Reset(2u);
                if (turn != 0u) {
                    TurnFrame();
                }
                Start(-10.1f, 0.35f, 0.15f);
                Item(0u, 0.1f, 0.0f, 0.3f, 400u, 0u);
                Item(1u, 0.7f, 0.0f, -0.35f, 400u, 1u);
                Record(0u, 5u, 0x0002u);
                Record(1u, 5u, 0x0000u);
                Triangle(0u, -3, 5, 0x00);
                Triangle(1u, -7, 11, 0x00);
                bad += Run("доли", label++, kEnds[e][0], kEnds[e][1],
                           kEnds[e][2]);
            }
        }
    }

    // Повёрнутый объём. Единичное преобразование объёма симметрично, и на нём
    // ни перевёртывание своей копии, ни порядок сомножителей ничего не меняют;
    // здесь `own` несимметричен и с кадром не перестановочен.
    {
        static const float kEnds[][3] = {
            {10.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 10.0f}, {-7.0f, 2.0f, 7.0f},
            {3.5f, -1.5f, -6.25f},
        };
        for (unsigned e = 0; e < sizeof(kEnds) / sizeof(kEnds[0]); ++e) {
            for (unsigned mix = 0; mix < 4u; ++mix) {
                Reset(2u);
                TurnVolume((mix & 1u) != 0u);
                if ((mix & 2u) != 0u) {
                    TurnFrame();
                }
                Start(-10.0f, 1.0f, 0.0f);
                Item(0u, -3.0f, 0.0f, 1.0f, 400u, 0u);
                Item(1u, 3.0f, 0.0f, -1.0f, 400u, 1u);
                Record(0u, 5u, 0x0002u);
                Record(1u, 5u, 0x0000u);
                Triangle(0u, -256, 24, 0x00);
                Triangle(1u, -320, 40, 0x00);
                bad += Run("повёрнутый объём", label++, kEnds[e][0],
                           kEnds[e][1], kEnds[e][2]);
            }
        }
    }

    // Длинная ось. Только у слагаемого по z оригинал берёт разность широкой и
    // умножает её на округлённую копию; у x и y обе стороны узкие. Разница
    // слышна лишь там, где сама разность в float не укладывается, поэтому концы
    // взяты у границы 2^24, где ulp float уже больше единицы.
    {
        static const float kSpans[][2] = {
            {0.5f, 16777216.0f},   {0.25f, 16777216.0f},
            {1.5f, 33554432.0f},   {0.75f, 33554432.0f},
            {-0.5f, 16777216.0f},  {16777216.0f, 0.5f},
            {3.5f, 67108864.0f},   {0.125f, 8388608.0f},
        };
        for (unsigned e = 0; e < sizeof(kSpans) / sizeof(kSpans[0]); ++e) {
            Reset(1u);
            Start(0.0f, 0.0f, kSpans[e][0]);
            Item(0u, 0.0f, 0.0f, 0.0f, 0xffffu, 0u);
            Record(0u, 5u, 0x0002u);
            Triangle(0u, -256, 24, 0x00);
            bad += Run("длинная ось", label++, 0.0f, 0.0f, kSpans[e][1]);
        }
    }

    // Сцены на порог радиуса у длинной оси здесь нет намеренно, и это не
    // пропуск. Широкий множитель у слагаемого по z меняет обратную длину не
    // более чем на единицу младшего разряда — по построению: узкая копия есть
    // округление широкой, и относительная разница между ними не превышает
    // 2^-25. В ответ эта единица может попасть единственным путём: сдвинуть
    // спроецированный 0x00763E80 конец настолько, чтобы строгое сравнение с
    // радиусом решило иначе. Сдвиг же равен пройденному по отрезку расстоянию,
    // умноженному на 2^-25, а пройти далеко кусок не может: 0x0076C810 отвечает
    // «да» только тогда, когда кусок в досягаемости начала кадра, а вершины
    // записи — шестнадцатибитные и умножаются на 1/128, то есть вся её
    // геометрия укладывается в ±250. Двести пятьдесят на 2^-25 — это 7e-6, и
    // рядом с квадратом поперечного смещения у порога (там шаг сетки float
    // около 1e-6 от самого квадрата) оно теряется на пять порядков.
    //
    // Замерено, а не выведено: сцена с куском на 1e7 вдоль оси и сплошным
    // перебором поперечного смещения дала 3636 разборов и **ни одного**
    // попадания — ни при радиусе 4, ни при 0xFFFF, — то есть отбрасывает там
    // не радиус, а сама 0x0076C810.

    // Два одинаковых куска. Попадание считается по записи и произведению, а не
    // по концу отрезка, поэтому у одинаковых записей оно одно и то же, и порог
    // «строго лучше» решает, чья запись уйдёт в ответ. Признаки строк у них
    // разные -- иначе разницы не видно и в ответе.
    {
        for (unsigned lift = 0; lift < 3u; ++lift) {
            Reset(2u);
            Start(-10.0f, 1.0f, 0.0f);
            for (unsigned i = 0; i < 2u; ++i) {
                Item(i, 0.0f, 0.0f, 0.0f, 0xffffu, i);
                Record(i, 5u, 0x0002u);
                Triangle(i, static_cast<short>(-256 - 64 * static_cast<int>(lift)),
                         24, 0x00);
            }
            // Только признаки строк, геометрия та же: попадание совпадает
            // побитно, а записи различимы.
            Row(1u, 2u, 0, static_cast<short>(-256 - 64 * static_cast<int>(lift) + 24),
                32000, 0x13, 0x00);
            bad += Run("равные куски", label++, 10.0f, 1.0f, 0.0f);
        }
    }

    // Касание. Порог попадания -- ноль по <0x00890968>, и обойти его строгостью
    // можно только там, где отрезок начинается прямо на грани. Вершины записи
    // умножаются на <0x00905CF4> = 1/128, поэтому плоскость лежит на lift/128
    // ровно, и начало кладётся туда же.
    {
        static const short kLifts[] = {-256, -128, 0, 128, 256};
        for (unsigned l = 0; l < sizeof(kLifts) / sizeof(kLifts[0]); ++l) {
            const float plane = static_cast<float>(kLifts[l]) / 128.0f;
            for (unsigned way = 0; way < 2u; ++way) {
                Reset(1u);
                Start(0.0f, plane, 0.0f);
                Item(0u, 0.0f, 0.0f, 0.0f, 0xffffu, 0u);
                Record(0u, 5u, 0x0002u);
                Triangle(0u, kLifts[l], 0, 0x00);
                bad += Run("касание", label++, 0.0f,
                           way == 0u ? plane - 10.0f : plane + 10.0f, 0.0f);
            }
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0076cc10, "FindNearestItemOnSegment", OnSegmentCase);
