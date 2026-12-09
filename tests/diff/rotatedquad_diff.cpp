#include <stdio.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x006C0160 — четыре вершины повёрнутого прямоугольника с цветом.
//
// Тело зовёт синус и косинус игры и усечение через CRT, всё внутри образа, и
// читает только свои три буфера: объект (нужен один float по +0x18), запись
// (девять полей до +0x24) и приёмник на 0x90 байт.
//
// Проверяются четыре вещи.
//
// Выбор пролёта: он берётся у вызывающего, если запись не того вида или её
// собственный не больше. Сравнение строгое, и пролёт, несравнимый с ним,
// остаётся вызывающего — поэтому запись и пролёт получают особые значения по
// одному на прогон.
//
// Ширина двух величин. Сумма косинуса и синуса складывается в четыре байта —
// оригинал кладёт её и читает обратно четырежды, — а разность остаётся на
// стеке сопроцессора во всю ширину. Половина ячеек приёмника считается по
// первой, половина по второй, так что разница видна прямо в ответе.
//
// Угол: он собирается вычитанием усечённого наклона из слова записи и
// сужается до слова, так что переполнение обязано заворачиваться. Наклон
// поэтому берётся и крупным, и отрицательным.
//
// И прозрачность: её ветвь выбирается знаком яркости, а в вершины уходит
// только младший байт усечённого произведения.

namespace nfs::math {
void NFS_THISCALL BuildRotatedQuad_6c0160(void* self, void* out,
                                          const void* record, float span,
                                          float across, float down,
                                          float opacity);
}  // namespace nfs::math

namespace {

using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = void NFS_THISCALL(void*, void*, const void*, float, float, float,
                             float);

// 0x00 объект, 0x20 запись, 0x60 приёмник.
Twin<0x100> g_arena;

int Run(const char* what, unsigned label, float span, float across, float down,
        float opacity) {
    char name[96];
    snprintf(name, sizeof name, "%s[%u]", what, label);

    ResetCoprocessor();
    nfs::math::BuildRotatedQuad_6c0160(
        g_arena.Ours(), static_cast<char*>(g_arena.Ours()) + 0x60,
        static_cast<char*>(g_arena.Ours()) + 0x20, span, across, down, opacity);
    ResetCoprocessor();
    nfs::OriginalAt<Fn>(0x006c0160u)(
        g_arena.Theirs(), static_cast<char*>(g_arena.Theirs()) + 0x60,
        static_cast<char*>(g_arena.Theirs()) + 0x20, span, across, down,
        opacity);
    return g_arena.Compare(name);
}

// Запись: вид, яркость, свой пролёт, центр, цвет, угол и множитель наклона.
struct Record {
    int kind;
    float brightness;
    float ownSpan;
    float centreX;
    float centreY;
    unsigned char red;
    unsigned char green;
    unsigned char blue;
    unsigned short angle;
    float leanScale;
};

const Record kRecords[] = {
    {0, 1.0f, 4.0f, 10.0f, 20.0f, 0x11, 0x22, 0x33, 0x0000, 1.0f},
    {0, -1.0f, 4.0f, 10.0f, 20.0f, 0xff, 0x00, 0x80, 0x2000, 1.0f},
    {1, 1.0f, 4.0f, -10.0f, -20.0f, 0x01, 0x02, 0x03, 0x4000, 0.5f},
    {0, 0.0f, 0.35f, 0.1f, 0.3f, 0x7f, 0x80, 0x81, 0x8000, 100.0f},
    {0, 0.35f, 1e6f, 0.7f, -0.1f, 0x00, 0xff, 0x00, 0xffff, -1.0f},
    {2, -0.5f, 0.0f, 0.0f, 0.0f, 0x40, 0x50, 0x60, 0x1234, 0.0f},
    {0, 2.0f, -4.0f, 1e6f, -1e6f, 0xaa, 0xbb, 0xcc, 0x0001, 1e6f},
};
const unsigned kRecordCount = sizeof(kRecords) / sizeof(kRecords[0]);

void Prepare(unsigned index, float own) {
    const Record& r = kRecords[index];
    g_arena.Fill(0x27);
    g_arena.Seed(0x18, own);
    g_arena.SeedWord(0x20 + 0x00, static_cast<unsigned>(r.kind));
    g_arena.Seed(0x20 + 0x08, r.brightness);
    g_arena.Seed(0x20 + 0x0c, r.ownSpan);
    g_arena.Seed(0x20 + 0x10, r.centreX);
    g_arena.Seed(0x20 + 0x14, r.centreY);
    g_arena.SeedByte(0x20 + 0x18, r.red);
    g_arena.SeedByte(0x20 + 0x19, r.green);
    g_arena.SeedByte(0x20 + 0x1a, r.blue);
    g_arena.SeedShort(0x20 + 0x1c, static_cast<short>(r.angle));
    g_arena.Seed(0x20 + 0x20, r.leanScale);
}

const float kSpans[] = {0.0f, 1.0f,  4.0f,   8.0f,  -4.0f,
                        0.1f, 0.35f, 1e-30f, 1e6f,  -0.25f};
const unsigned kSpanCount = sizeof(kSpans) / sizeof(kSpans[0]);

const float kOpacities[] = {0.0f, 1.0f, 0.5f, 0.35f, -0.25f, 2.0f};
const unsigned kOpacityCount = sizeof(kOpacities) / sizeof(kOpacities[0]);

int BuildRotatedQuadCase() {
    int bad = 0;
    unsigned label = 0;

    for (unsigned r = 0; r < kRecordCount; ++r) {
        for (unsigned s = 0; s < kSpanCount; ++s) {
            for (unsigned o = 0; o < kOpacityCount; ++o) {
                Prepare(r, 0.75f);
                bad += Run("прямоугольник", label++, kSpans[s], 0.3f, -0.7f,
                           kOpacities[o]);
            }
        }
    }

    // Пролёт ровно на своём собственном и на волос по обе стороны: сравнение
    // строгое, и равенство обязано оставить пролёт вызывающего.
    static const float kEdges[] = {4.0f, 0x1.000002p+2f, 0x1.fffffep+1f};
    for (unsigned e = 0; e < 3; ++e) {
        for (unsigned r = 0; r < kRecordCount; ++r) {
            Prepare(r, 0.75f);
            bad += Run("на пролёте", label++, kEdges[e], 0.3f, -0.7f, 0.5f);
        }
    }

    // Собственный множитель объекта: он входит только в одну из двух ветвей
    // прозрачности.
    static const float kOwn[] = {0.0f, 1.0f, 0.5f, 255.0f, -1.0f, 1e6f};
    for (unsigned w = 0; w < 6; ++w) {
        for (unsigned r = 0; r < kRecordCount; ++r) {
            Prepare(r, kOwn[w]);
            bad += Run("множитель объекта", label++, 2.0f, 0.3f, -0.7f, 0.35f);
        }
    }

    // Особые значения по одному на прогон: четыре аргумента, яркость,
    // собственный пролёт, центр, множитель наклона и множитель объекта.
    static const unsigned kCells[] = {0x18,        0x20 + 0x08, 0x20 + 0x0c,
                                      0x20 + 0x10, 0x20 + 0x14, 0x20 + 0x20};
    for (unsigned c = 0; c < 6; ++c) {
        for (unsigned v = 0; v < kValueCount; ++v) {
            Prepare(0, 0.75f);
            g_arena.Seed(kCells[c], kValues[v]);
            bad += Run("особое в буфере", label++, 2.0f, 0.3f, -0.7f, 0.35f);
        }
    }
    for (unsigned v = 0; v < kValueCount; ++v) {
        Prepare(0, 0.75f);
        bad += Run("особое в пролёте", label++, kValues[v], 0.3f, -0.7f, 0.35f);
        Prepare(0, 0.75f);
        bad += Run("особое поперёк", label++, 2.0f, kValues[v], -0.7f, 0.35f);
        Prepare(0, 0.75f);
        bad += Run("особое вниз", label++, 2.0f, 0.3f, kValues[v], 0.35f);
        Prepare(0, 0.75f);
        bad += Run("особое в прозрачности", label++, 2.0f, 0.3f, -0.7f,
                   kValues[v]);
    }

    // Угол: слово записи обязано заворачиваться при вычитании наклона.
    static const unsigned short kAngles[] = {0x0000, 0x0001, 0x7fff, 0x8000,
                                             0xffff, 0x4000, 0xc000};
    for (unsigned a = 0; a < 7; ++a) {
        for (unsigned s = 0; s < kSpanCount; ++s) {
            Prepare(4, 0.75f);
            g_arena.SeedShort(0x20 + 0x1c, static_cast<short>(kAngles[a]));
            bad += Run("угол", label++, kSpans[s], 0.3f, -0.7f, 0.35f);
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x006c0160, "BuildRotatedQuad", BuildRotatedQuadCase);
