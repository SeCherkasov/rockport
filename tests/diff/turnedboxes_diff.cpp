#include <stdio.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x006E7D20 — две повёрнутые коробки, проверенные по шести осям своих
// же рамок.
//
// Раскладка коробки: 0x00 место (0x0c читается словом и переносится в ответ),
// 0x10, 0x20 и 0x30 — три её направления, 0x40, 0x50 и 0x60 — те же
// направления, выведенные до граней, 0xa0, 0xa4 и 0xa8 — три вылета. Ответ
// пишется по 0x70 (угол), 0x7c (перенесённое слово), 0x80 (ось) и 0x90 (самая
// мелкая глубина); последнее поле — и вход тоже: тело сравнивает с ним и
// пишет только то, что мельче. Поэтому оно засевается каждый раз.
//
// Проверяется здесь четыре вещи.
//
// Разворот оси: если бросок на неё выходит не меньше нуля, оборачивается ось,
// иначе бросок, а несравнимый бросок идёт вместе с «не меньше». Это первая
// развилка на не-числе.
//
// Наклон первой из трёх строк граней оригинал кладёт во float и сравнивает
// прочитанное, а вторую и третью сравнивает во всю ширину стека — три ветки
// подряд, написанные по-разному, и это надо держать.
//
// Ответ бывает той самой коробкой, чью ось он записывает: тогда ось пишется
// как есть, иначе обёрнутой. Отсюда три положения ответа — врозь, поверх
// первой, поверх второй.
//
// И порядок обхода: три оси берутся не подряд, а первая, третья, вторая, и
// весь обход идёт дважды с переменой коробок местами. Порядок виден только
// тогда, когда две оси дают почти равную глубину, — за этим решётка долей.

namespace nfs::math {
bool TurnedBoxesOverlap(const void* first, const void* second, void* answer);
}  // namespace nfs::math

namespace {

using nfs::diff::CompareBool;
using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = bool(const void*, const void*, void*);

// 0x000 первая коробка, 0x100 вторая, 0x200 ответ врозь.
Twin<0x300> g_arena;

struct Box {
    float place[3];
    float axes[9];
    float reach[3];
};

void SeedBox(unsigned base, const Box& b) {
    for (unsigned i = 0; i < 3; ++i) {
        g_arena.Seed(base + i * 4, b.place[i]);
    }
    // Четвёртое слово места переносится в ответ словом; кладём приметное.
    g_arena.SeedWord(base + 0x0c, 0xdeadbe00u + base / 0x100);

    for (unsigned row = 0; row < 3; ++row) {
        for (unsigned col = 0; col < 3; ++col) {
            const float value = b.axes[row * 3 + col];
            // Направление и та же строка, выведенная до грани.
            g_arena.Seed(base + 0x10 + row * 0x10 + col * 4, value);
            g_arena.Seed(base + 0x40 + row * 0x10 + col * 4,
                         value * b.reach[row]);
        }
        g_arena.Seed(base + 0x10 + row * 0x10 + 0x0c, 0.0f);
        g_arena.Seed(base + 0x40 + row * 0x10 + 0x0c, 0.0f);
        g_arena.Seed(base + 0xa0 + row * 4, b.reach[row]);
    }
}

int Run(const char* what, unsigned label, unsigned answerOffset) {
    char name[80];
    snprintf(name, sizeof(name), "%s[%u]", what, label);

    ResetCoprocessor();
    const bool ours = nfs::math::TurnedBoxesOverlap(
        static_cast<char*>(g_arena.Ours()) + 0x000,
        static_cast<char*>(g_arena.Ours()) + 0x100,
        static_cast<char*>(g_arena.Ours()) + answerOffset);
    ResetCoprocessor();
    const bool theirs = nfs::OriginalAt<Fn>(0x006e7d20u)(
        static_cast<char*>(g_arena.Theirs()) + 0x000,
        static_cast<char*>(g_arena.Theirs()) + 0x100,
        static_cast<char*>(g_arena.Theirs()) + answerOffset);

    int bad = CompareBool(name, label, ours, theirs);
    bad += g_arena.Compare(name);
    return bad;
}

const Box kUnit = {{0.0f, 0.0f, 0.0f},
                   {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f},
                   {1.0f, 1.0f, 1.0f}};

// Поворот на восьмую оборота вокруг вертикали: числа неудобные намеренно.
const Box kTurned = {{1.3f, 0.35f, -0.7f},
                     {0.70710678f, 0.0f, 0.70710678f, 0.0f, 1.0f, 0.0f,
                      -0.70710678f, 0.0f, 0.70710678f},
                     {0.9f, 1.7f, 0.45f}};

const float kPlaces[] = {0.0f, 0.35f, 0.9f, 1.3f, 1.9f, 2.0f, 2.7f, 5.1f};
const unsigned kPlaceCount = sizeof(kPlaces) / sizeof(kPlaces[0]);

const float kDepths[] = {-1e30f, -1.0f, -0.35f, 0.0f, 0.7f, 1e30f};
const unsigned kDepthCount = sizeof(kDepths) / sizeof(kDepths[0]);

const unsigned kAnswers[] = {0x200, 0x000, 0x100};
const unsigned kAnswerCount = sizeof(kAnswers) / sizeof(kAnswers[0]);

void SeedPair(float shiftLead, float shiftThrough, float depth,
              unsigned answerOffset) {
    g_arena.Fill(0xa5);
    SeedBox(0x000, kUnit);

    Box second = kTurned;
    second.place[0] = shiftLead;
    second.place[2] = shiftThrough;
    SeedBox(0x100, second);

    g_arena.Seed(answerOffset + 0x90, depth);
}

int TurnedBoxesCase() {
    int bad = 0;
    unsigned label = 0;

    for (unsigned a = 0; a < kAnswerCount; ++a) {
        for (unsigned p = 0; p < kPlaceCount; ++p) {
            for (unsigned q = 0; q < kPlaceCount; ++q) {
                for (unsigned d = 0; d < kDepthCount; ++d) {
                    SeedPair(kPlaces[p], -kPlaces[q], kDepths[d], kAnswers[a]);
                    bad += Run("решётка", label++, kAnswers[a]);
                }
            }
        }
    }

    // Особое значение по одному в каждом слове второй коробки, что тело
    // читает: место, три направления, три строки граней, три вылета.
    static const unsigned kCells[] = {
        0x00, 0x04, 0x08, 0x0c,
        0x10, 0x14, 0x18, 0x20, 0x24, 0x28, 0x30, 0x34, 0x38,
        0x40, 0x44, 0x48, 0x50, 0x54, 0x58, 0x60, 0x64, 0x68,
        0xa0, 0xa4, 0xa8,
    };
    const unsigned kCellCount = sizeof(kCells) / sizeof(kCells[0]);

    for (unsigned side = 0; side < 2; ++side) {
        for (unsigned c = 0; c < kCellCount; ++c) {
            for (unsigned v = 0; v < kValueCount; ++v) {
                SeedPair(1.3f, -0.7f, -1.0f, 0x200);
                g_arena.Seed(side * 0x100 + kCells[c], kValues[v]);
                bad += Run("особое", label++, 0x200);
            }
        }
    }

    // Наклон, проваливающийся в ноль при сужении. Оригинал кладёт наклон
    // первой строки граней во float и сравнивает прочитанное, а вторую и
    // третью сравнивает во всю ширину стека. Отличить это можно только там,
    // где точное значение есть, а узкого нет: произведения порядка 2^-160
    // точны в восьмидесяти битах и обращаются в ноль в четырёх байтах.
    //
    // Первый обход берёт ось у первой коробки (0x10) и грани у второй (0x40),
    // поэтому засеваются именно они. Знак разности решает, обернётся ли ось
    // до наклона, и потому место второй коробки ходит по решётке: нужны обе
    // стороны — и ноль со знаком плюс, и со знаком минус.
    for (unsigned p = 0; p < kPlaceCount; ++p) {
        for (unsigned d = 0; d < kDepthCount; ++d) {
            SeedPair(kPlaces[p], -kPlaces[p], kDepths[d], 0x200);
            g_arena.Seed(0x000 + 0x10, 0x1p-80f);
            g_arena.Seed(0x000 + 0x14, 0x1p-80f);
            g_arena.Seed(0x000 + 0x18, 0.0f);
            g_arena.Seed(0x100 + 0x40, 0x1p-80f);
            g_arena.Seed(0x100 + 0x44, -0x1.8p-80f);
            // Третья составляющая грани в наклон не входит — ось по ней
            // нулевая, — зато двигает угол, и потому она крупная: иначе
            // разница ветвей тонет в младших битах угла.
            g_arena.Seed(0x100 + 0x48, 100.0f);
            bad += Run("наклон в ноль", label++, 0x200);

            // Зеркально: точное значение положительное.
            SeedPair(kPlaces[p], -kPlaces[p], kDepths[d], 0x200);
            g_arena.Seed(0x000 + 0x10, 0x1p-80f);
            g_arena.Seed(0x000 + 0x14, 0x1p-80f);
            g_arena.Seed(0x000 + 0x18, 0.0f);
            g_arena.Seed(0x100 + 0x40, 0x1.8p-80f);
            g_arena.Seed(0x100 + 0x44, -0x1p-80f);
            g_arena.Seed(0x100 + 0x48, 100.0f);
            bad += Run("наклон в ноль, зеркально", label++, 0x200);
        }
    }

    // Особое значение во входной глубине: сравнение «мельче ли» — тоже
    // развилка, и на не-числе она уходит не туда, куда кажется.
    for (unsigned v = 0; v < kValueCount; ++v) {
        SeedPair(1.3f, -0.7f, 0.0f, 0x200);
        g_arena.Seed(0x200 + 0x90, kValues[v]);
        bad += Run("особое в глубине", label++, 0x200);
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x006e7d20, "TurnedBoxesOverlap", TurnedBoxesCase);
