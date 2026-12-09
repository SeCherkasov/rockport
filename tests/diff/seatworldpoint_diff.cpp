#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x00777770 — посадка объекта на ту же связь, с которой он уже снят,
// по мировой точке.
//
// Заглушек здесь нет: обход по вызываемым — двадцать три тела, и импортов
// среди них нет ни одного. Зато входов у тела больше, чем аргументов: почти
// всё, с чем оно работает, приходит через глобальные базы.
//
//   0x009B38C0  связи, шаг 0x16: два слова номеров узлов в +0x00 и +0x02,
//               слово признаков в +0x0A, шесть байт в +0x10..+0x15, которые
//               читает 0x0076F4A0;
//   0x009B38BC  узлы, шаг 0x20: слово номера ворот в +0x0E, со знаком —
//               отрицательное уводит к запасной записи;
//   0x009B38B8  ворота, шаг 0x40: байт всего полос в +0x00, байт числа
//               полос одной стороны в +0x01, и дальше слова полос с +0x04.
//               Младшая тетрада слова — вид полосы, и считается только вид 1;
//               ширина полосы — то же слово, сдвинутое на 18 вправо;
//   0x009B38B4  объект-распорядитель, `this` для 0x00773FD0 из хвоста;
//   0x009B3A68  множитель ширины полосы;
//   0x009B3830  запасная запись ворот, к которой уводят оба отказа разбора
//               номера узла.
//
// Первые четыре — арены, в которые вызываемые пишут, поэтому они разведены по
// сторонам и глобаль переставляется перед каждым вызовом. Последние две
// читаются и потому общие: обе стороны видят одно и то же.
//
// Полосы ворот разобраны по 0x0076E890 и 0x0076E980, и разбор этот стенду
// нужен весь: без него всякая сцена уходит мимо цикла, а нуль контроля не
// отличить от зелёного ответа.
//
//   всего = ворота[0x00], своих = ворота[0x01], слова полос с +0x04;
//   считается полоса, у которой младшая тетрада слова равна 1;
//   ширина полосы — то же слово, сдвинутое вправо на 18 со знаком.
//
// Счёт (0x0076E890) и выбор (0x0076E980) при этом ходят по **разным** наборам
// номеров, и это оригинал, а не описка:
//
//   выбор != 0: счёт идёт по 0..всего-своих-1, выбор — по всего-1..своих;
//   выбор == 0: счёт идёт по всего-1..всего-своих, выбор — по 0..своих-1.
//
// Числа в обоих случаях одинаковы (всего-своих и своих), поэтому расхождение
// видно только значением ширины, а не длиной обхода. Наш код зовёт оба тела по
// адресу и потому наследует это как есть.
//
// Направление объекта (+0x8C) читается знаковым байтом и **индексирует** слова
// связи: при отрицательном номер узла берётся до начала записи связи. Стенд
// такое покрывает, но связь для этого кладётся не первой, а четвёртой, и слова
// перед ней засеваются вручную — иначе номер узла выходит за арену.

namespace nfs::math {
void NFS_THISCALL WRoadNav_InitLaneOffset(void* self, const float* point);
}  // namespace nfs::math

namespace {

using nfs::diff::kQuietValueCount;
using nfs::diff::kQuietValues;
using nfs::diff::MakeWritable;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = void NFS_THISCALL(void*, const float*);

const unsigned kLinksSlot = 0x009b38c0u;
const unsigned kNodesSlot = 0x009b38bcu;
const unsigned kGatesSlot = 0x009b38b8u;
const unsigned kOwnerSlot = 0x009b38b4u;
const unsigned kScaleSlot = 0x009b3a68u;
const unsigned kSpareGate = 0x009b3830u;

const unsigned kLinkSize = 0x16u;
const unsigned kNodeSize = 0x20u;
const unsigned kGateSize = 0x40u;

Twin<0x300> g_self;
Twin<0x80> g_links;
Twin<0x100> g_nodes;
Twin<0x200> g_gates;
Twin<0x200> g_owner;
Twin<0x200> g_lanes;

float g_point[4];

// Смещение базы связей. Номер связи читается знаковым словом, поэтому
// отрицательный уводит перед базой; чтобы такая связь всё же лежала в арене,
// сама база сдвигается вглубь неё.
unsigned g_linkBias = 0u;

void Point(void* links, void* nodes, void* gates, void* owner) {
    *reinterpret_cast<void**>(kLinksSlot) =
        static_cast<unsigned char*>(links) + g_linkBias;
    *reinterpret_cast<void**>(kNodesSlot) = nodes;
    *reinterpret_cast<void**>(kGatesSlot) = gates;
    *reinterpret_cast<void**>(kOwnerSlot) = owner;
}

void Link(unsigned index, unsigned short firstNode, unsigned short secondNode,
          unsigned short bits) {
    const unsigned base = index * kLinkSize;
    g_links.SeedShort(base + 0x00u, static_cast<short>(firstNode));
    g_links.SeedShort(base + 0x02u, static_cast<short>(secondNode));
    g_links.SeedShort(base + 0x0au, static_cast<short>(bits));
    for (unsigned k = 0x10u; k <= 0x15u; ++k) {
        g_links.SeedByte(base + k, static_cast<unsigned char>(0x10 + k + index));
    }
}

void Node(unsigned index, short gate) {
    g_nodes.SeedShort(index * kNodeSize + 0x0eu, gate);
}

// Ворота: всего полос, полос своей стороны, маска видов (взведённый бит —
// полоса вида 1, то есть считаемая) и арифметическая прогрессия ширин.
void Gate(unsigned index, unsigned char total, unsigned char side,
          unsigned kinds, int firstWidth, int step) {
    const unsigned base = index * kGateSize;
    g_gates.SeedByte(base + 0x00u, total);
    g_gates.SeedByte(base + 0x01u, side);
    for (unsigned lane = 0; lane < 15u; ++lane) {
        const unsigned kind = ((kinds >> lane) & 1u) != 0u ? 1u : 2u;
        const int raw = firstWidth + static_cast<int>(lane) * step;
        g_gates.SeedWord(base + 0x04u + lane * 4u,
                         (static_cast<unsigned>(raw) << 18) | kind);
    }
}

// Слово прямо в арене связей: нужно там, где направление отрицательное и номер
// узла берётся до начала записи.
void LinkWord(unsigned byteOffset, unsigned short value) {
    g_links.SeedShort(byteOffset, static_cast<short>(value));
}

int Run(const char* what, unsigned label) {
    char name[96];
    snprintf(name, sizeof name, "%s[%u]", what, label);

    Point(g_links.Ours(), g_nodes.Ours(), g_gates.Ours(), g_owner.Ours());
    ResetCoprocessor();
    nfs::math::WRoadNav_InitLaneOffset(g_self.Ours(), g_point);

    Point(g_links.Theirs(), g_nodes.Theirs(), g_gates.Theirs(),
          g_owner.Theirs());
    ResetCoprocessor();
    nfs::OriginalAt<Fn>(0x00777770u)(g_self.Theirs(), g_point);

    int bad = g_self.Compare(name);
    bad += g_links.Compare(name);
    bad += g_nodes.Compare(name);
    bad += g_gates.Compare(name);
    bad += g_owner.Compare(name);
    bad += g_lanes.Compare(name);
    return bad;
}

// Объект: положение, направление, режим и номер связи. Ворота ставятся
// сценой отдельно — по умолчанию берётся набор, у которого обе стороны дают по
// три считаемых полосы.
void Prepare(int mode, signed char facing, short link, float blend,
             unsigned short bits, short firstGate, short secondGate,
             unsigned char seated = 0u) {
    g_self.Fill(0x00);
    g_links.Fill(0x00);
    g_nodes.Fill(0x00);
    g_gates.Fill(0x00);
    g_owner.Fill(0x00);
    g_lanes.Fill(0x00);

    g_owner.SeedPointer(0x80u, g_lanes, 0u);
    g_linkBias = 0u;

    g_self.SeedByte(0x55u, seated);
    g_self.SeedWord(0x78u, static_cast<unsigned>(mode));
    g_self.SeedByte(0x8cu, static_cast<unsigned char>(facing));
    g_self.SeedShort(0x8eu, link);
    g_self.Seed(0x90u, blend);

    g_self.Seed(0x98u, 1.5f);
    g_self.Seed(0x9cu, -0.25f);
    g_self.Seed(0xa0u, 3.75f);

    // Направление, которое 0x0040FE20 нормирует. По умолчанию оно уже
    // единичное -- на таком нормирование ничего не меняет, и сцена
    // «ненормированное направление» ставит другое.
    g_self.Seed(0xbcu, 0.6f);
    g_self.Seed(0xc0u, 0.0f);
    g_self.Seed(0xc4u, 0.8f);

    // Две точки, из которых хвост пересобирает направление.
    g_self.Seed(0xc8u, 2.0f);
    g_self.Seed(0xccu, 0.5f);
    g_self.Seed(0xd0u, -1.0f);
    g_self.Seed(0xd4u, 1.0f);
    g_self.Seed(0xd8u, 0.25f);
    g_self.Seed(0xdcu, -2.0f);

    Link(0u, 1u, 2u, bits);
    Link(1u, 2u, 3u, static_cast<unsigned short>(bits ^ 0x0600u));
    Link(2u, 3u, 1u, bits);
    Link(3u, 1u, 3u, bits);
    Node(1u, firstGate);
    Node(2u, secondGate);
    Node(3u, 2);
    Node(4u, 3);

    // Всего 6 полос, своих 3; вид 1 у полос 0, 2, 4 и 5 — по две на каждый из
    // двух наборов номеров, которыми ходят счёт и выбор.
    Gate(0u, 6u, 3u, 0x0035u, 40, 7);
    Gate(1u, 6u, 3u, 0x002bu, -24, 11);
    Gate(2u, 5u, 2u, 0x001du, 96, -13);
    Gate(3u, 7u, 4u, 0x0057u, 8, 19);
}

int SeatWorldPointCase() {
    if (!MakeWritable(kOwnerSlot, 0x10) || !MakeWritable(kScaleSlot, 4) ||
        !MakeWritable(kSpareGate, kGateSize)) {
        printf("    глобали не открылись на запись\n");
        return 1;
    }
    *reinterpret_cast<float*>(kScaleSlot) = 0.0078125f;
    // Запасная запись общая для обеих сторон: её только читают.
    memset(reinterpret_cast<void*>(kSpareGate), 0, kGateSize);
    *reinterpret_cast<unsigned char*>(kSpareGate) = 4u;
    *reinterpret_cast<unsigned char*>(kSpareGate + 1u) = 2u;
    for (unsigned lane = 0; lane < 15u; ++lane) {
        const unsigned word =
            (static_cast<unsigned>(20 + static_cast<int>(lane) * 5) << 18) | 1u;
        memcpy(reinterpret_cast<void*>(kSpareGate + 4u + lane * 4u), &word,
               sizeof word);
    }

    int bad = 0;
    unsigned label = 0;

    static const float kPoints[][3] = {
        {0.0f, 0.0f, 0.0f},   {1.5f, -0.25f, 3.75f}, {10.0f, 2.0f, -4.0f},
        {-7.25f, 0.5f, 0.1f}, {0.1f, 0.3f, 0.7f},    {-0.35f, 1.7f, 0.65f},
    };
    const unsigned kPointCount = sizeof(kPoints) / sizeof(kPoints[0]);

    auto Aim = [](unsigned index) {
        g_point[0] = kPoints[index][0];
        g_point[1] = kPoints[index][1];
        g_point[2] = kPoints[index][2];
    };

    // Режим без посадки: полосы не обходятся вовсе, но смещение публикуется и
    // хвост отрабатывает.
    for (unsigned p = 0; p < kPointCount; ++p) {
        Prepare(0, 1, 0, 0.5f, 0x0600u, 0, 1);
        Aim(p);
        bad += Run("без посадки", label++);
    }

    // Режим посадки. Направление решает и то, каким словом связи берётся узел,
    // и то, каким сдвигом берётся бит; признаки связи решают сами биты и
    // заодно младший бит байта +0x0B, по которому хвост зовёт 0x00765C30.
    {
        static const unsigned short kBits[] = {0x0000u, 0x0200u, 0x0400u,
                                               0x0600u, 0x0100u, 0x0700u};
        static const float kBlends[] = {0.0f, 0.5f, 1.0f, 0.3f};
        for (unsigned b = 0; b < sizeof(kBits) / sizeof(kBits[0]); ++b) {
            for (unsigned n = 0; n < sizeof(kBlends) / sizeof(kBlends[0]);
                 ++n) {
                for (unsigned facing = 0; facing < 2u; ++facing) {
                    Prepare(1, static_cast<signed char>(facing), 0, kBlends[n],
                            kBits[b], 0, 1);
                    Aim((b + n + facing) % kPointCount);
                    bad += Run("посадка", label++);
                }
            }
        }
    }

    // Полос нет: у одной из сторон ни одной полосы вида 1, и наименьшее из
    // двух чисел выходит нулём. Обхода не происходит, но хвост идёт.
    {
        for (unsigned which = 0; which < 3u; ++which) {
            Prepare(1, 1, 0, 0.5f, 0x0600u, 0, 1);
            if (which != 1u) {
                Gate(0u, 6u, 3u, 0x0000u, 40, 7);
            }
            if (which != 0u) {
                Gate(1u, 6u, 3u, 0x0000u, -24, 11);
            }
            Aim(which);
            bad += Run("полос нет", label++);
        }
    }

    // Запасные ворота: слово +0x0E узла отрицательно, и разбор уводит к
    // записи по 0x009B3830. Проверяются оба узла и оба разом.
    {
        for (unsigned which = 0; which < 3u; ++which) {
            const short first = (which == 1u) ? 0 : -1;
            const short second = (which == 0u) ? 1 : -3;
            for (unsigned facing = 0; facing < 2u; ++facing) {
                Prepare(1, static_cast<signed char>(facing), 0, 0.35f, 0x0600u,
                        first, second);
                Aim((which + facing) % kPointCount);
                bad += Run("запасные ворота", label++);
            }
        }
    }

    // Равные полосы: у обеих сторон ширины одинаковы, поэтому расстояния до
    // середины совпадают побитно, и решает строгость сравнения.
    {
        for (unsigned p = 0; p < kPointCount; ++p) {
            Prepare(1, 1, 0, 0.5f, 0x0600u, 0, 1);
            Gate(0u, 6u, 3u, 0x003fu, 64, 0);
            Gate(1u, 6u, 3u, 0x003fu, 64, 0);
            Aim(p);
            bad += Run("равные полосы", label++);
        }
    }

    // Доли: середина считается широкой и узкой порознь — расстояние берётся от
    // широкой, а в поля объекта ложится округлённая, — и слышно это только на
    // числах, у которых округление меняет разряд.
    {
        static const float kBlends[] = {0.1f,        0.3f,  0.7f,
                                        0.35f,       0.90000004f, 0.099999994f};
        for (unsigned n = 0; n < sizeof(kBlends) / sizeof(kBlends[0]); ++n) {
            for (unsigned p = 0; p < kPointCount; ++p) {
                Prepare(1, 1, 0, kBlends[n], 0x0600u, 0, 1);
                Gate(0u, 7u, 4u, 0x007fu, 8191, -1171);
                Gate(1u, 7u, 4u, 0x007fu, -8192, 2341);
                Aim(p);
                bad += Run("доли", label++);
            }
        }
    }

    // Направление назад. Знаковый байт +0x8C индексирует слова связи, поэтому
    // при -1 номер узла берётся до её начала; связь для этого четвёртая, а
    // слова перед ней засеяны вручную.
    {
        for (unsigned p = 0; p < kPointCount; ++p) {
            Prepare(1, -1, 3, 0.35f, 0x0600u, 0, 1);
            LinkWord(3u * kLinkSize - 2u, 2u);
            LinkWord(3u * kLinkSize - 4u, 1u);
            Aim(p);
            bad += Run("направление назад", label++);
        }
    }

    // Ненормированное направление. По умолчанию ось объекта единичная, и
    // 0x0040FE20 на ней ничего не меняет: без этой сцены контроль на
    // нормирование отвечает нулём, неотличимым от зелёного. Нулевая длина —
    // отдельная ветвь самого 0x0040FE20: оно кладёт три нуля вместо деления.
    {
        static const float kAxes[][3] = {
            {3.0f, 0.0f, 4.0f},    {0.0f, 0.0f, 0.0f},
            {0.1f, 0.2f, 0.3f},    {-5.0f, 12.0f, 0.0f},
            {1e-30f, 0.0f, 1e-30f}, {100.0f, -100.0f, 100.0f},
        };
        for (unsigned a = 0; a < sizeof(kAxes) / sizeof(kAxes[0]); ++a) {
            for (unsigned mode = 0; mode < 2u; ++mode) {
                Prepare(static_cast<int>(mode), 1, 0, 0.35f, 0x0600u, 0, 1);
                g_self.Seed(0xbcu, kAxes[a][0]);
                g_self.Seed(0xc0u, kAxes[a][1]);
                g_self.Seed(0xc4u, kAxes[a][2]);
                Aim(a % kPointCount);
                bad += Run("ненормированное направление", label++);
            }
        }
    }

    // Отрицательный номер связи. Слово +0x8E читается знаковым, и связь тогда
    // лежит перед базой; арена для этого сдвигается на две записи вглубь.
    {
        for (unsigned p = 0; p < kPointCount; ++p) {
            for (unsigned mode = 0; mode < 2u; ++mode) {
                Prepare(static_cast<int>(mode), 1, -2, 0.35f, 0x0600u, 0, 1);
                g_linkBias = 2u * kLinkSize;
                Aim(p);
                bad += Run("отрицательная связь", label++);
            }
        }
    }

    // Чужой режим. Обход полос открывает **единица**, а не всякое ненулевое:
    // без этой сцены в наборе есть только 0 и 1, и строгость сравнения не
    // проверяется ничем.
    {
        static const int kModes[] = {2, 3, -1, 0x10001, 0x100};
        for (unsigned m = 0; m < sizeof(kModes) / sizeof(kModes[0]); ++m) {
            for (unsigned p = 0; p < 3u; ++p) {
                Prepare(kModes[m], 1, 0, 0.35f, 0x0600u, 0, 1);
                Aim(p);
                bad += Run("чужой режим", label++);
            }
        }
    }

    // Хвост с посадкой: байт +0x55 открывает 0x00773FD0, который переписывает
    // те самые три поля, от которых считалось смещение.
    {
        for (unsigned p = 0; p < kPointCount; ++p) {
            for (unsigned mode = 0; mode < 2u; ++mode) {
                Prepare(static_cast<int>(mode), 1, 0, 0.5f, 0x0600u, 0, 1, 1u);
                Aim(p);
                bad += Run("хвост с посадкой", label++);
            }
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00777770, "SeatFromWorldPoint", SeatWorldPointCase);
