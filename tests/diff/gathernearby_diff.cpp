#include <stdio.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x004FC020 — один источник против точки.
//
// Наружу тело не зовёт ничего и читает только четыре константы образа, так что
// стенду нужны лишь буферы: список, владелец с тремя указателями внутрь арены,
// запись источника и две площадки, на которые эти указатели смотрят.
//
// Ветвей здесь три, и выбираются они двумя байтами записи; ещё три выхода
// сторожат вместимость. Поэтому набор идёт по всем значениям обоих байтов, по
// счётчику у самой границы 0x18 и по курсору, доведённому до предела.
//
// Отдельно проверяются два сравнения, записанные отрицанием строгого: попадание
// в наружный радиус и проверка на ноль перед накоплением. Не-число через них не
// проходит, и это видно только тогда, когда оно там есть, — поэтому особые
// значения идут по одному на прогон в каждую ячейку записи и точки.
//
// И порядок трёх множителей: у трёх каналов он свой, а первый из них считается
// широким, потому что его никто не кладёт в память до умножения.

namespace nfs::math {
void GatherNearbyEmitter(void* list, void* owner, const void* record,
                         float lead, float across, float through);
}  // namespace nfs::math

namespace {

using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = void(void*, void*, const void*, float, float, float);

// 0x000 список, 0x100 владелец, 0x200 запись, 0x240 площадка «ближайший»,
// 0x280 кольцо на четыре ячейки по 0x10.
Twin<0x400> g_arena;

int Run(const char* what, unsigned label, float lead, float across,
        float through) {
    char name[96];
    snprintf(name, sizeof name, "%s[%u]", what, label);

    ResetCoprocessor();
    nfs::math::GatherNearbyEmitter(g_arena.Ours(),
                                   static_cast<char*>(g_arena.Ours()) + 0x100,
                                   static_cast<char*>(g_arena.Ours()) + 0x200,
                                   lead, across, through);
    ResetCoprocessor();
    nfs::OriginalAt<Fn>(0x004fc020u)(
        g_arena.Theirs(), static_cast<char*>(g_arena.Theirs()) + 0x100,
        static_cast<char*>(g_arena.Theirs()) + 0x200, lead, across, through);
    return g_arena.Compare(name);
}

struct Record {
    unsigned char mode;   // +0x04
    unsigned char kind;   // +0x05
    unsigned char live;   // +0x07
    unsigned packed;      // +0x0c
    float lead;           // +0x10
    float across;         // +0x14
    float through;        // +0x18
    float reach;          // +0x1c
    float extra;          // +0x2c
    float inner;          // +0x30
};

void Prepare(const Record& r, int count, unsigned cursorSlots, float best,
             float total) {
    g_arena.Fill(0x71);
    // Владелец: указатель на площадку ближайшего, курсор кольца и его конец.
    g_arena.SeedPointer(0x100 + 0xb0, g_arena, 0x240);
    g_arena.SeedPointer(0x100 + 0xb4, g_arena, 0x280 + cursorSlots * 0x10);
    g_arena.SeedPointer(0x100 + 0xb8, g_arena, 0x280 + 4 * 0x10);
    g_arena.Seed(0x100 + 0xbc, total);
    g_arena.Seed(0x100 + 0xc0, best);
    g_arena.SeedWord(0x100 + 0xc8, static_cast<unsigned>(count));
    // Ссылку на запись подмена кладёт в список сама, и адреса у двух сторон
    // разные по построению: слот объявляется указательным.
    for (unsigned slot = 0; slot < 0x18u; ++slot) {
        g_arena.WatchPointer(slot * 4);
    }

    g_arena.SeedByte(0x200 + 0x04, r.mode);
    g_arena.SeedByte(0x200 + 0x05, r.kind);
    g_arena.SeedByte(0x200 + 0x07, r.live);
    g_arena.SeedWord(0x200 + 0x0c, r.packed);
    g_arena.Seed(0x200 + 0x10, r.lead);
    g_arena.Seed(0x200 + 0x14, r.across);
    g_arena.Seed(0x200 + 0x18, r.through);
    g_arena.Seed(0x200 + 0x1c, r.reach);
    g_arena.Seed(0x200 + 0x2c, r.extra);
    g_arena.Seed(0x200 + 0x30, r.inner);
}

const Record kBase = {0, 0, 1, 0x00336699u, 1.0f, 2.0f,  3.0f,
                      10.0f, 0.35f, 4.0f};

// Точки: внутри внутреннего радиуса, между ним и наружным, ровно на обоих и
// снаружи.
const float kPoints[][3] = {
    {1.0f, 2.0f, 3.0f},    {1.0f, 2.0f, 7.0f},   {1.0f, 2.0f, 8.0f},
    {1.0f, 2.0f, 13.0f},   {1.0f, 2.0f, 20.0f},  {1.1f, 2.3f, 3.7f},
    {-1.0f, -2.0f, -3.0f}, {1e6f, 2.0f, 3.0f},   {1.0f, 2.0f, 3.35f},
};
const unsigned kPointCount = sizeof(kPoints) / sizeof(kPoints[0]);

int GatherNearbyEmitterCase() {
    int bad = 0;
    unsigned label = 0;

    // Оба байта вида на всех точках.
    for (unsigned mode = 0; mode < 5; ++mode) {
        for (unsigned kind = 0; kind < 4; ++kind) {
            for (unsigned p = 0; p < kPointCount; ++p) {
                Record r = kBase;
                r.mode = static_cast<unsigned char>(mode);
                r.kind = static_cast<unsigned char>(kind);
                Prepare(r, 0, 0, 1e9f, 0.0f);
                bad += Run("вид", label++, kPoints[p][0], kPoints[p][1],
                           kPoints[p][2]);
            }
        }
    }

    // Байт живости: всё, кроме единицы, обязано выйти сразу.
    static const unsigned char kLive[] = {0, 1, 2, 0xff};
    for (unsigned l = 0; l < 4; ++l) {
        Record r = kBase;
        r.live = kLive[l];
        Prepare(r, 0, 0, 1e9f, 0.0f);
        bad += Run("живость", label++, 1.0f, 2.0f, 7.0f);
    }

    // Счётчик списка у самой границы.
    // Отрицательного счётчика тут нет нарочно. Сторож у оригинала знаковый,
    // и −1 его проходит: запись уходит на слово ПЕРЕД списком. Обе стороны
    // делают это одинаково, но блоки арены лежат встык, и запись оригинала
    // попадает в конец нашего — стенд показал бы расхождение там, где его
    // нет. Поле это счётчик, который игра только наращивает.
    static const int kCounts[] = {0, 1, 0x10, 0x16, 0x17, 0x18, 0x19};
    for (unsigned c = 0; c < 7; ++c) {
        for (unsigned mode = 2; mode < 4; ++mode) {
            Record r = kBase;
            r.mode = static_cast<unsigned char>(mode);
            Prepare(r, kCounts[c], 0, 1e9f, 0.0f);
            bad += Run("счётчик", label++, 1.0f, 2.0f, 7.0f);
        }
    }

    // Курсор кольца, доведённый до конца: последняя ячейка ещё пишется, за ней
    // выход.
    for (unsigned slots = 0; slots < 5; ++slots) {
        for (unsigned p = 0; p < kPointCount; ++p) {
            Record r = kBase;
            r.kind = 2;
            Prepare(r, 0, slots, 1e9f, 0.5f);
            bad += Run("кольцо", label++, kPoints[p][0], kPoints[p][1],
                       kPoints[p][2]);
        }
    }

    // Площадка ближайшего: запись идёт, только если стало ближе.
    static const float kBest[] = {0.0f, 1.0f, 25.0f, 49.0f, 1e9f, -1.0f};
    for (unsigned b = 0; b < 6; ++b) {
        for (unsigned p = 0; p < kPointCount; ++p) {
            Prepare(kBase, 0, 0, kBest[b], 0.0f);
            bad += Run("ближайший", label++, kPoints[p][0], kPoints[p][1],
                       kPoints[p][2]);
        }
    }

    // Радиусы: наружный меньше внутреннего, оба нулевые, оба равны.
    static const float kReach[][2] = {{10.0f, 4.0f}, {4.0f, 10.0f},
                                      {0.0f, 0.0f},  {4.0f, 4.0f},
                                      {10.0f, 0.0f}, {-4.0f, -10.0f}};
    for (unsigned k = 0; k < 6; ++k) {
        for (unsigned p = 0; p < kPointCount; ++p) {
            Record r = kBase;
            r.reach = kReach[k][0];
            r.inner = kReach[k][1];
            Prepare(r, 0, 0, 1e9f, 0.0f);
            bad += Run("радиусы", label++, kPoints[p][0], kPoints[p][1],
                       kPoints[p][2]);
        }
    }

    // Особые значения по одному на прогон: шесть ячеек записи и три точки.
    static const unsigned kCells[] = {0x200 + 0x10, 0x200 + 0x14,
                                      0x200 + 0x18, 0x200 + 0x1c,
                                      0x200 + 0x2c, 0x200 + 0x30,
                                      0x100 + 0xbc, 0x100 + 0xc0};
    // Оба вида на каждой ячейке: вид 2 уходит в кольцо и до сравнения с
    // ближайшим не доходит вовсе, так что не-число в этом поле надо подать
    // виду 0, иначе проверка молчит о том, чего не смотрела.
    static const unsigned char kKinds[] = {0, 2};
    for (unsigned c = 0; c < 8; ++c) {
        for (unsigned k = 0; k < 2; ++k) {
            for (unsigned v = 0; v < kValueCount; ++v) {
                Record r = kBase;
                r.kind = kKinds[k];
                Prepare(r, 0, 0, 1e9f, 0.5f);
                g_arena.Seed(kCells[c], kValues[v]);
                bad += Run("особое в буфере", label++, 1.0f, 2.0f, 7.0f);
            }
        }
    }
    for (unsigned v = 0; v < kValueCount; ++v) {
        Prepare(kBase, 0, 0, 1e9f, 0.5f);
        bad += Run("особое в точке", label++, kValues[v], 2.0f, 7.0f);
        Prepare(kBase, 0, 0, 1e9f, 0.5f);
        bad += Run("особое поперёк", label++, 1.0f, kValues[v], 7.0f);
        Prepare(kBase, 0, 0, 1e9f, 0.5f);
        bad += Run("особое вглубь", label++, 1.0f, 2.0f, kValues[v]);
    }

    // Упаковка каналов: все три байта по краям диапазона.
    static const unsigned kPacked[] = {0x00000000u, 0x00ffffffu, 0x00ff0000u,
                                       0x0000ff00u, 0x000000ffu, 0x00808080u,
                                       0xffffffffu, 0x0001007fu};
    for (unsigned k = 0; k < 8; ++k) {
        for (unsigned kind = 0; kind < 3; ++kind) {
            Record r = kBase;
            r.kind = static_cast<unsigned char>(kind);
            r.packed = kPacked[k];
            Prepare(r, 0, 0, 1e9f, 0.5f);
            bad += Run("каналы", label++, 1.0f, 2.0f, 7.0f);
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x004fc020, "GatherNearbyEmitter", GatherNearbyEmitterCase);
