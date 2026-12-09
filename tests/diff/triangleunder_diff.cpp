#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x0074B180 — поиск треугольника под точкой.
//
// Тело зовёт три вещи. `_ftol` (0x007C4B80) и проверка «точка внутри
// многоугольника» (0x00460460) самодостаточны и в образе; ни та, ни другая не
// трогает глобалей, которых в стенде нет. Третья — поиск записи по точке
// (0x00729BF0) на глобали 0x009A3B50 — самодостаточна только на словах: она
// ходит по кольцевому списку в этой глобали, зовёт ещё три тела и, найдя
// подходящий узел, **перецепляет кольцо**. Собрать под неё правдоподобное
// состояние значило бы восстановить заодно три чужих тела, а её побочное
// действие пришлось бы откатывать между сторонами.
//
// Поэтому на время разбора она подменяется заглушкой прямо в образе:
// `mov eax,ds:слот; ret 0x4`, восемь байт, и байты возвращаются на место
// сразу после. Обе стороны зовут одну и ту же заглушку и получают каждая свою
// половину пары, так что сравнение остаётся честным: подменён не наш код и не
// оригинал, а общий для них обоих сосед. Что именно тело кладёт в `ecx` и на
// стек перед этим вызовом, стенд после такой подмены не видит — это читается
// по дизассемблеру (`mov ecx,0x9a3b50`, `push edi`) и проверке не подлежит.
//
// Всё остальное разбирается набором: пустое кольцо, отсутствующий номер,
// знаковое расширение номера, число треугольников, коробка по обеим осям с
// точкой ровно на границе, усечение к нулю у `_ftol` на отрицательной
// четверти и особые значения в самой точке.

namespace nfs::math {
void* NFS_THISCALL HeliSheetManager_FindHeliPoly(void* self,
                                                 const float* point);
}  // namespace nfs::math

namespace {

using nfs::diff::CompareInt;
using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::MakeWritable;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = void* NFS_THISCALL(void*, const float*);

Twin<0x40> g_self;
Twin<0x100> g_nodes;
Twin<0x400> g_tris;
Twin<0x20> g_record;

// Ответ заглушки: перед каждой стороной сюда кладётся её половина записи.
void* g_answer = nullptr;

unsigned char g_saved[8];
bool g_patched = false;

void PatchLookup() {
    if (!MakeWritable(0x00729bf0u, 16)) {
        printf("    0x00729BF0 не открылась на запись\n");
        return;
    }
    memcpy(g_saved, reinterpret_cast<const void*>(0x00729bf0u), sizeof g_saved);
    unsigned char code[8] = {0xa1, 0x00, 0x00, 0x00, 0x00, 0xc2, 0x04, 0x00};
    const unsigned slot = reinterpret_cast<unsigned>(&g_answer);
    memcpy(code + 1, &slot, sizeof slot);
    memcpy(reinterpret_cast<void*>(0x00729bf0u), code, sizeof code);
    g_patched = true;
}

void RestoreLookup() {
    if (g_patched) {
        memcpy(reinterpret_cast<void*>(0x00729bf0u), g_saved, sizeof g_saved);
        g_patched = false;
    }
}

// Узел кольца: +0x00 связь, +0x08 номер, +0x0C число треугольников,
// +0x14 база их массива.
const unsigned kNodeSize = 0x20u;

bool g_hasRecord = true;

void SeedNode(unsigned index, unsigned nodeId, int count, unsigned triOffset) {
    const unsigned base = index * kNodeSize;
    g_nodes.SeedWord(base + 0x08u, nodeId);
    g_nodes.SeedWord(base + 0x0cu, static_cast<unsigned>(count));
    g_nodes.SeedPointer(base + 0x14u, g_tris, triOffset);
}

// Кольцо из трёх узлов, замкнутое на сам объект.
void LinkRing(unsigned count) {
    if (count == 0u) {
        g_self.SeedPointer(0x00u, g_self);
        return;
    }
    g_self.SeedPointer(0x00u, g_nodes, 0u);
    for (unsigned i = 0; i + 1u < count; ++i) {
        g_nodes.SeedPointer(i * kNodeSize, g_nodes, (i + 1u) * kNodeSize);
    }
    g_nodes.SeedPointer((count - 1u) * kNodeSize, g_self);
}

void SeedTriangle(unsigned index, const short* words) {
    const unsigned base = index * 0x12u;
    for (unsigned i = 0; i < 9u; ++i) {
        g_tris.SeedShort(base + i * 2u, words[i]);
    }
}

void Reset() {
    g_self.Fill(0x4b);
    g_nodes.Fill(0x4b);
    g_tris.Fill(0x4b);
    g_record.Fill(0x4b);
    g_hasRecord = true;
}

int Place(Twin<0x400>& block, void* pointer, void* base) {
    if (pointer == nullptr) {
        return -1;
    }
    char* const start = static_cast<char*>(base);
    char* const at = static_cast<char*>(pointer);
    if (at < start || at >= start + 0x400) {
        return -2;
    }
    (void)block;
    return static_cast<int>(at - start);
}

int Run(const char* what, unsigned label, const float* point) {
    char name[96];
    snprintf(name, sizeof name, "%s[%u]", what, label);

    g_answer = g_hasRecord ? g_record.Ours() : nullptr;
    ResetCoprocessor();
    void* const ours =
        nfs::math::HeliSheetManager_FindHeliPoly(g_self.Ours(), point);

    g_answer = g_hasRecord ? g_record.Theirs() : nullptr;
    ResetCoprocessor();
    void* const theirs =
        nfs::OriginalAt<Fn>(0x0074b180u)(g_self.Theirs(), point);

    int bad = CompareInt(name, label, Place(g_tris, ours, g_tris.Ours()),
                         Place(g_tris, theirs, g_tris.Theirs()));
    bad += g_self.Compare(name);
    bad += g_nodes.Compare(name);
    bad += g_tris.Compare(name);
    bad += g_record.Compare(name);
    return bad;
}

// Треугольник в четвертях: (0,0), (40,0), (20,40) — то есть в мире
// (0,0), (10,0), (5,10).
const short kWide[9] = {0, 40, 20, 0, 0, 40, 16, 32, 48};
// Вырожденный по x: две вершины с одинаковой абсциссой.
const short kFlat[9] = {12, 12, 40, 0, 24, 12, 0, 0, 0};
// Целиком в отрицательной четверти.
const short kBelow[9] = {-40, -8, -24, -40, -40, -4, -16, -16, -16};
// Далеко от начала координат: в мире по x от 50 до 60, по y от 50 до 60.
// Нужен затем, чтобы масштаб точки был виден. Коробка у ближнего
// треугольника начинается в нуле и кончается в сорока четвертях, и точка,
// умноженная не на четыре, а на единицу, всё равно попадает внутрь; разница
// становится наблюдаемой только там, где неверный масштаб выносит точку за
// границу.
const short kFar[9] = {200, 240, 220, 200, 200, 240, 0, 0, 0};

float g_point[4];

const float* Point(float x, float y) {
    g_point[0] = x;
    g_point[1] = y;
    g_point[2] = 0.0f;
    g_point[3] = 0.0f;
    return g_point;
}

int TriangleCase() {
    PatchLookup();
    if (!g_patched) {
        return 1;
    }

    int bad = 0;
    unsigned label = 0;

    // Записи нет вовсе, и номер записи ноль: обе двери закрыты до кольца.
    {
        Reset();
        LinkRing(3u);
        SeedNode(0u, 7u, 1, 0u);
        SeedTriangle(0u, kWide);
        g_record.SeedShort(0x08u, 7);
        g_hasRecord = false;
        bad += Run("записи нет", label++, Point(5.0f, 3.0f));

        Reset();
        LinkRing(3u);
        SeedNode(0u, 0u, 1, 0u);
        SeedTriangle(0u, kWide);
        g_record.SeedShort(0x08u, 0);
        bad += Run("номер ноль", label++, Point(5.0f, 3.0f));
    }

    // Кольцо: пустое, без нужного номера, и совпадение на каждом из трёх узлов.
    {
        Reset();
        LinkRing(0u);
        g_record.SeedShort(0x08u, 7);
        bad += Run("кольцо пустое", label++, Point(5.0f, 3.0f));

        for (unsigned hit = 0; hit < 4u; ++hit) {
            Reset();
            LinkRing(3u);
            SeedTriangle(0u, kWide);
            for (unsigned i = 0; i < 3u; ++i) {
                SeedNode(i, i == hit ? 7u : 100u + i, 1, 0u);
            }
            g_record.SeedShort(0x08u, 7);
            bad += Run("узел кольца", label++, Point(5.0f, 3.0f));
        }
    }

    // Знаковое расширение: номер записи читается словом со знаком, номер узла
    // — целым словом. Отрицательный номер сходится только с тем узлом, у
    // которого расширение то же.
    {
        static const unsigned kIds[] = {0x00008000u, 0xffff8000u, 0x00000080u,
                                        0xffffff80u};
        for (unsigned v = 0; v < sizeof(kIds) / sizeof(kIds[0]); ++v) {
            for (unsigned s = 0; s < 2u; ++s) {
                Reset();
                LinkRing(1u);
                SeedTriangle(0u, kWide);
                SeedNode(0u, kIds[v], 1, 0u);
                g_record.SeedShort(0x08u, s == 0 ? static_cast<short>(0x8000)
                                                 : static_cast<short>(0x0080));
                bad += Run("знак номера", label++, Point(5.0f, 3.0f));
            }
        }
    }

    // Число треугольников: ноль, отрицательное, больше одного.
    {
        static const int kCounts[] = {0, -1, 1, 2, 3};
        for (unsigned v = 0; v < sizeof(kCounts) / sizeof(kCounts[0]); ++v) {
            Reset();
            LinkRing(1u);
            SeedTriangle(0u, kBelow);
            SeedTriangle(1u, kFlat);
            SeedTriangle(2u, kWide);
            SeedNode(0u, 7u, kCounts[v], 0u);
            g_record.SeedShort(0x08u, 7);
            bad += Run("число треугольников", label++, Point(5.0f, 3.0f));
        }
    }

    // Коробка по обеим осям: точка ровно на каждой границе и на четверть за
    // ней. Границы у kWide — x от 0 до 40 четвертей, y от 0 до 40.
    {
        static const float kAlong[] = {-0.3f, -0.25f, -0.24f, 0.0f, 0.24f,
                                       0.25f, 4.9f,   5.0f,   9.75f, 9.9f,
                                       10.0f, 10.1f,  10.25f, 12.0f};
        for (unsigned x = 0; x < sizeof(kAlong) / sizeof(kAlong[0]); ++x) {
            Reset();
            LinkRing(1u);
            SeedTriangle(0u, kWide);
            SeedNode(0u, 7u, 1, 0u);
            g_record.SeedShort(0x08u, 7);
            bad += Run("граница по x", label++, Point(kAlong[x], 2.0f));

            Reset();
            LinkRing(1u);
            SeedTriangle(0u, kWide);
            SeedNode(0u, 7u, 1, 0u);
            g_record.SeedShort(0x08u, 7);
            bad += Run("граница по y", label++, Point(5.0f, kAlong[x]));
        }
    }

    // Отрицательная четверть: усечение у `_ftol` идёт к нулю, поэтому точка
    // при -0.1 четверти сравнивается как ноль и попадает в коробку, чья нижняя
    // граница ноль.
    {
        static const float kNegative[] = {-9.9f, -6.0f, -2.1f, -1.0f, -0.9f,
                                          -0.24f, -0.01f};
        for (unsigned v = 0; v < sizeof(kNegative) / sizeof(kNegative[0]); ++v) {
            Reset();
            LinkRing(1u);
            SeedTriangle(0u, kBelow);
            SeedNode(0u, 7u, 1, 0u);
            g_record.SeedShort(0x08u, 7);
            bad += Run("отрицательная четверть", label++,
                       Point(kNegative[v], -6.0f));
        }
    }

    // Вырожденный по x треугольник: у двух вершин одна и та же абсцисса, и
    // выбор границы упирается в строгость сравнения.
    {
        static const float kProbe[] = {2.9f, 3.0f, 3.1f, 6.0f, 9.9f, 10.0f,
                                       10.1f};
        for (unsigned v = 0; v < sizeof(kProbe) / sizeof(kProbe[0]); ++v) {
            Reset();
            LinkRing(1u);
            SeedTriangle(0u, kFlat);
            SeedNode(0u, 7u, 1, 0u);
            g_record.SeedShort(0x08u, 7);
            bad += Run("вырожденный по x", label++, Point(kProbe[v], 2.0f));
        }
    }

    // Полоса вдали от начала координат: коробка от 200 до 240 четвертей по
    // обеим осям, и точка попадает в неё только с верным масштабом.
    {
        static const float kFarProbe[] = {12.5f, 50.0f, 52.0f, 55.0f, 57.5f,
                                          59.9f, 60.0f, 60.1f, 200.0f};
        for (unsigned v = 0; v < sizeof(kFarProbe) / sizeof(kFarProbe[0]); ++v) {
            Reset();
            LinkRing(1u);
            SeedTriangle(0u, kFar);
            SeedNode(0u, 7u, 1, 0u);
            g_record.SeedShort(0x08u, 7);
            bad += Run("полоса вдали по x", label++, Point(kFarProbe[v], 52.0f));

            Reset();
            LinkRing(1u);
            SeedTriangle(0u, kFar);
            SeedNode(0u, 7u, 1, 0u);
            g_record.SeedShort(0x08u, 7);
            bad += Run("полоса вдали по y", label++, Point(52.0f, kFarProbe[v]));
        }
    }

    // Особые значения в самой точке: `_ftol` отвечает на них своим числом, и
    // отвечает одинаково обеим сторонам.
    for (unsigned v = 0; v < kValueCount; ++v) {
        Reset();
        LinkRing(1u);
        SeedTriangle(0u, kWide);
        SeedNode(0u, 7u, 1, 0u);
        g_record.SeedShort(0x08u, 7);
        bad += Run("особая x", label++, Point(kValues[v], 3.0f));

        Reset();
        LinkRing(1u);
        SeedTriangle(0u, kWide);
        SeedNode(0u, 7u, 1, 0u);
        g_record.SeedShort(0x08u, 7);
        bad += Run("особая y", label++, Point(5.0f, kValues[v]));
    }

    RestoreLookup();
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0074b180, "FindTriangleUnderPoint", TriangleCase);
