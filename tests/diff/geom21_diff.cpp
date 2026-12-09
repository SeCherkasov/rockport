#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom21.cpp — трёх подмен двадцать первой полосы:
// засева пары точек из кадра, дописывания четырёх записей в буфер по
// глобальному курсору и поиска тройки чисел в списке.
//
// Наружу полоса не зовёт вовсе. Из образа берутся пять по 0x008EE6A8 и три по
// 0x008EE6AC, а курсор и конец буфера лежат по 0x0093CB1C и 0x0093CB20 — в
// bss, поэтому страница открывается на запись перед прогоном.
//
// Что здесь надо проверить нарочно:
//
// **Перечитывание записанного.** Обе точки оригинал сперва кладёт целиком, а
// потом читает поле обратно и прибавляет к нему подъём (0x004BB61D,
// 0x004BB62D, 0x004BB63D и три таких же ниже). GCC при -O3 проводит
// записанное мимо памяти вместе с избыточной точностью, и разница видна
// только на неудобных числах.
//
// **Порядок записи внутри точки.** Третья составляющая кладётся первой, через
// слот кадра и словом (0x004BB602 и 0x004BB65E). Ловится это ничем, кроме
// набора, где все три составляющие различны.
//
// **Три условия отказа у дописывания.** Первый байт объекта, нулевой курсор и
// курсор, дошедший до конца. Сравнение с концом беззнаковое, поэтому курсор,
// ушедший ЗА конец, тоже отказ; в наборе такой есть.
//
// **Курсор двигается на четыре записи, а не на одну.** Он же и проверяется:
// после прогона сравниваются оба курсора как смещения от начала своего
// буфера.
//
// **Точное равенство у поиска.** Тройка сверяется тремя `==` подряд, поэтому
// узел с не-числом не совпадает даже сам с собой. Проверяется это списком, в
// котором не-число стои́т и в узле, и в искомом значении.
//
// **Развёртка обхода по четыре.** Длины от нуля до двенадцати проходятся все,
// и совпадение ставится по очереди в каждый узел: у развёрнутого обхода
// граница витка приходится на длину, кратную четырём, и ошибка на единицу
// видна только там.

namespace nfs::math {

void NFS_THISCALL SeedLeadAndTrailPoints(void* self);
void NFS_THISCALL AppendSpreadQuad(void* self, const void* box);
void* FindTripleInList(void* result, const void* list, const void* value);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareInt;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::MakeWritable;
using ::nfs::diff::Twin;

Twin<0x200> g_self;
Twin<0x40> g_link;
Twin<0x400> g_frame;
Twin<0x80> g_box;
Twin<0x200> g_buffer;
Twin<0x200> g_nodes;
Twin<0x20> g_list;
Twin<0x10> g_value;

const float kPlain[] = {0.1f,  -0.3f, 0.35f, 0.7f,  0.75f, -2.5f,
                        1.0f,  -1.0f, 0.5f,  3.0f,  -7.5f, 0.0f,
                        0.9f,  1e-8f, 0.45f, 0.55f, 2.25f, 0.25f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

const unsigned kCursor = 0x0093cb1cu;
const unsigned kLimit = 0x0093cb20u;

// ------------------------------------------------------------- 0x004BB580

int SeedLeadAndTrailPointsCase() {
    using Fn = void NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004bb580u);

    // Слово по 0x228 кадра: тройка запирает функцию целиком, всё прочее
    // пропускает.
    const int kModes[] = {3, 0, 1, 2, 4, -1};
    const unsigned kModeCount = sizeof(kModes) / sizeof(kModes[0]);

    // Поля кадра: две строки по 0x10 и 0x20 и место по 0x40.
    const unsigned kFields[] = {0x10, 0x14, 0x18, 0x20, 0x24,
                                0x28, 0x40, 0x44, 0x48};
    const unsigned kFieldCount = sizeof(kFields) / sizeof(kFields[0]);

    int bad = 0;
    char name[80];

    for (unsigned mode = 0; mode < kModeCount; ++mode) {
        for (unsigned base = 0; base < kPlainCount; ++base) {
            g_frame.Fill(0x5a);
            g_frame.SeedWord(0x228, static_cast<unsigned>(kModes[mode]));
            for (unsigned field = 0; field < kFieldCount; ++field) {
                g_frame.Seed(kFields[field],
                             kPlain[(base + field * 3) % kPlainCount]);
            }
            g_link.Fill(0xcd);
            g_link.SeedPointer(0x34, g_frame);
            g_self.Fill(0xcd);
            g_self.SeedPointer(0x14, g_link);

            nfs::math::SeedLeadAndTrailPoints(g_self.Ours());
            original(g_self.Theirs());
            snprintf(name, sizeof name, "SeedLeadAndTrailPoints[%u.%u]", mode,
                     base);
            bad += g_self.Compare(name);
            bad += g_link.Compare(name);
            bad += g_frame.Compare(name);
        }
    }

    for (unsigned field = 0; field < kFieldCount; ++field) {
        for (unsigned base = 0; base < kValueCount; ++base) {
            g_frame.Fill(0x5a);
            g_frame.SeedWord(0x228, 0);
            for (unsigned other = 0; other < kFieldCount; ++other) {
                g_frame.Seed(kFields[other],
                             kPlain[(base + other) % kPlainCount]);
            }
            g_frame.Seed(kFields[field], kValues[base]);
            g_link.Fill(0xcd);
            g_link.SeedPointer(0x34, g_frame);
            g_self.Fill(0xcd);
            g_self.SeedPointer(0x14, g_link);

            nfs::math::SeedLeadAndTrailPoints(g_self.Ours());
            original(g_self.Theirs());
            snprintf(name, sizeof name,
                     "SeedLeadAndTrailPoints.special[%u.%u]", field, base);
            bad += g_self.Compare(name);
        }
    }
    return bad;
}

// ------------------------------------------------------------- 0x006D1E30

int AppendSpreadQuadCase() {
    using Fn = void NFS_THISCALL(void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x006d1e30u);

    if (!MakeWritable(kCursor, 8)) {
        printf("    AppendSpreadQuad: страница курсора не открылась\n");
        return 1;
    }

    // Поля коробки: место, три слова корней, два полуразмаха.
    const unsigned kPoints[] = {0x00, 0x04, 0x08, 0x30, 0x34,
                                0x38, 0x40, 0x44, 0x48};
    const unsigned kPointCount = sizeof(kPoints) / sizeof(kPoints[0]);

    // Курсор: обычный, нулевой, дошедший до конца и ушедший за него.
    enum Placement { kRoom, kNull, kAtEnd, kPastEnd, kPlacementCount };

    int bad = 0;
    char name[80];

    for (unsigned live = 0; live < 2; ++live) {
        for (unsigned place = 0; place < kPlacementCount; ++place) {
            for (unsigned base = 0; base < kPlainCount; ++base) {
                g_box.Fill(0x5a);
                for (unsigned point = 0; point < kPointCount; ++point) {
                    g_box.Seed(kPoints[point],
                               kPlain[(base + point * 5) % kPlainCount]);
                }
                for (unsigned word = 0; word < 5; ++word) {
                    g_box.SeedWord(0x10 + word * 4, 0x11110000u + word);
                }
                g_self.Fill(0xcd);
                g_self.SeedByte(0x00, static_cast<unsigned char>(live));
                g_buffer.Fill(0x3c);

                unsigned oursMoved = 0;
                unsigned theirsMoved = 0;
                for (unsigned side = 0; side < 2; ++side) {
                    char* const block = side == 0
                                            ? static_cast<char*>(g_buffer.Ours())
                                            : static_cast<char*>(
                                                  g_buffer.Theirs());
                    char* start = block;
                    char* end = block + 0x100;
                    if (place == kNull) {
                        start = nullptr;
                    } else if (place == kAtEnd) {
                        start = end;
                    } else if (place == kPastEnd) {
                        start = end + 0x20;
                    }
                    *reinterpret_cast<char**>(kCursor) = start;
                    *reinterpret_cast<char**>(kLimit) = end;

                    if (side == 0) {
                        nfs::math::AppendSpreadQuad(g_self.Ours(),
                                                    g_box.Ours());
                    } else {
                        original(g_self.Theirs(), g_box.Theirs());
                    }

                    char* const after = *reinterpret_cast<char**>(kCursor);
                    unsigned& moved = side == 0 ? oursMoved : theirsMoved;
                    moved = static_cast<unsigned>(after - start);
                }

                snprintf(name, sizeof name, "AppendSpreadQuad[%u.%u.%u]", live,
                         place, base);
                bad += CompareInt(name, 0, static_cast<int>(oursMoved),
                                  static_cast<int>(theirsMoved));
                bad += g_buffer.Compare(name);
                bad += g_self.Compare(name);
                bad += g_box.Compare(name);
            }
        }
    }

    for (unsigned point = 0; point < kPointCount; ++point) {
        for (unsigned base = 0; base < kValueCount; ++base) {
            g_box.Fill(0x5a);
            for (unsigned other = 0; other < kPointCount; ++other) {
                g_box.Seed(kPoints[other], kPlain[(base + other) % kPlainCount]);
            }
            g_box.Seed(kPoints[point], kValues[base]);
            for (unsigned word = 0; word < 5; ++word) {
                g_box.SeedWord(0x10 + word * 4, 0x22220000u + word);
            }
            g_self.Fill(0xcd);
            g_self.SeedByte(0x00, 1);
            g_buffer.Fill(0x3c);

            for (unsigned side = 0; side < 2; ++side) {
                char* const block = side == 0
                                        ? static_cast<char*>(g_buffer.Ours())
                                        : static_cast<char*>(g_buffer.Theirs());
                *reinterpret_cast<char**>(kCursor) = block;
                *reinterpret_cast<char**>(kLimit) = block + 0x100;
                if (side == 0) {
                    nfs::math::AppendSpreadQuad(g_self.Ours(), g_box.Ours());
                } else {
                    original(g_self.Theirs(), g_box.Theirs());
                }
            }

            snprintf(name, sizeof name, "AppendSpreadQuad.special[%u.%u]",
                     point, base);
            bad += g_buffer.Compare(name);
        }
    }

    *reinterpret_cast<char**>(kCursor) = nullptr;
    *reinterpret_cast<char**>(kLimit) = nullptr;
    return bad;
}

// ------------------------------------------------------------- 0x005D4170

const unsigned kNodeStride = 0x18;
const unsigned kNodeLimit = 0x15;

// Замкнуть список из `count` узлов за головой: голова по нулю, узлы за ней,
// последний обратно на голову. Указатели пишутся руками, потому что их
// больше, чем `Twin` держит посаженных, и гасятся они перед сравнением.
void LinkNodes(unsigned count) {
    for (unsigned side = 0; side < 2; ++side) {
        char* const block = side == 0 ? static_cast<char*>(g_nodes.Ours())
                                      : static_cast<char*>(g_nodes.Theirs());
        for (unsigned node = 0; node <= count; ++node) {
            char* const next =
                block + ((node == count ? 0 : node + 1) * kNodeStride);
            memcpy(block + node * kNodeStride, &next, sizeof next);
        }
    }
}

// Погасить слова связи у обеих сторон: они различны по построению.
void BlankLinks() {
    for (unsigned node = 0; node < kNodeLimit; ++node) {
        memset(static_cast<char*>(g_nodes.Ours()) + node * kNodeStride, 0, 4);
        memset(static_cast<char*>(g_nodes.Theirs()) + node * kNodeStride, 0, 4);
    }
}

int FindTripleInListCase() {
    using Fn = void*(void*, const void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005d4170u);

    int bad = 0;
    char name[80];

    // Длины от нуля до двенадцати, и совпадение по очереди в каждом узле —
    // включая «нигде».
    for (unsigned count = 0; count <= 12; ++count) {
        for (unsigned match = 0; match <= count; ++match) {
            for (unsigned base = 0; base < 4; ++base) {
                g_nodes.Fill(0xcd);
                for (unsigned node = 0; node < kNodeLimit; ++node) {
                    for (unsigned part = 0; part < 3; ++part) {
                        g_nodes.Seed(node * kNodeStride + 0x08 + part * 4,
                                     kPlain[(node * 3 + part + base) %
                                            kPlainCount]);
                    }
                }
                g_value.Fill(0xcd);
                for (unsigned part = 0; part < 3; ++part) {
                    // `match == count` значит «ни один», и берётся тройка,
                    // которой в списке нет.
                    const float wanted =
                        match == count
                            ? 12345.5f + static_cast<float>(part)
                            : kPlain[((match + 1) * 3 + part + base) %
                                     kPlainCount];
                    g_value.Seed(part * 4, wanted);
                }
                LinkNodes(count > 0 ? count : 1);

                g_list.Fill(0xcd);
                g_list.SeedPointer(0x04, g_nodes);
                g_list.SeedWord(0x08, count);

                void* oursSlot = nullptr;
                void* theirsSlot = nullptr;
                void* const oursBack = nfs::math::FindTripleInList(
                    &oursSlot, g_list.Ours(), g_value.Ours());
                void* const theirsBack =
                    original(&theirsSlot, g_list.Theirs(), g_value.Theirs());

                snprintf(name, sizeof name, "FindTripleInList[%u.%u.%u]", count,
                         match, base);
                bad += CompareInt(
                    name, 0,
                    static_cast<int>(static_cast<char*>(oursSlot) -
                                     static_cast<char*>(g_nodes.Ours())),
                    static_cast<int>(static_cast<char*>(theirsSlot) -
                                     static_cast<char*>(g_nodes.Theirs())));
                bad += CompareInt(name, 1, oursBack == &oursSlot ? 1 : 0,
                                  theirsBack == &theirsSlot ? 1 : 0);
                BlankLinks();
                bad += g_nodes.Compare(name);
                bad += g_value.Compare(name);
                bad += g_list.Compare(name);
            }
        }
    }

    // Не-число в узле и в искомом: точное равенство не даёт совпасть даже
    // самому с собой.
    for (unsigned where = 0; where < 5; ++where) {
        for (unsigned base = 0; base < kValueCount; ++base) {
            g_nodes.Fill(0xcd);
            for (unsigned node = 0; node < kNodeLimit; ++node) {
                for (unsigned part = 0; part < 3; ++part) {
                    g_nodes.Seed(node * kNodeStride + 0x08 + part * 4,
                                 kPlain[(node + part + base) % kPlainCount]);
                }
            }
            g_value.Fill(0xcd);
            for (unsigned part = 0; part < 3; ++part) {
                g_value.Seed(part * 4,
                             kPlain[(3 + part + base) % kPlainCount]);
            }
            if (where < 3) {
                g_nodes.Seed(3 * kNodeStride + 0x08 + where * 4, kValues[base]);
                g_value.Seed(where * 4, kValues[base]);
            } else {
                g_value.Seed((where - 3) * 4, kValues[base]);
            }
            LinkNodes(8);

            g_list.Fill(0xcd);
            g_list.SeedPointer(0x04, g_nodes);
            g_list.SeedWord(0x08, 8);

            void* oursSlot = nullptr;
            void* theirsSlot = nullptr;
            nfs::math::FindTripleInList(&oursSlot, g_list.Ours(),
                                        g_value.Ours());
            original(&theirsSlot, g_list.Theirs(), g_value.Theirs());

            snprintf(name, sizeof name, "FindTripleInList.special[%u.%u]",
                     where, base);
            bad += CompareInt(
                name, 0,
                static_cast<int>(static_cast<char*>(oursSlot) -
                                 static_cast<char*>(g_nodes.Ours())),
                static_cast<int>(static_cast<char*>(theirsSlot) -
                                 static_cast<char*>(g_nodes.Theirs())));
            BlankLinks();
            bad += g_nodes.Compare(name);
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x004bb580, "SeedLeadAndTrailPoints", SeedLeadAndTrailPointsCase);
NFS_DIFF_CASE(0x006d1e30, "AppendSpreadQuad", AppendSpreadQuadCase);
NFS_DIFF_CASE(0x005d4170, "FindTripleInList", FindTripleInListCase);
