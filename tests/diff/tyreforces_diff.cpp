#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x006906B0 — шина одного колеса за кадр.
//
// Тело считает и никуда не уходит: всё, что оно трогает, лежит в состоянии
// колеса и в двух записях, на которые оно ссылается. Зовёт оно три вещи —
// угол пары (0x005CB5D0), выборку кривой (0x006533B0) и корень (0x005C5E80),
// — и обход по вызываемым даёт пять тел без единого импорта. Заглушек нет.
//
// Кривая, у которой спрашивается боковое сцепление, — глобальная
// (0x008F8FC4), и в образе она размечена целиком: семь отсчётов, начало 0,
// шаг 1/30, массив по 0x008F8D80. Стенд её не трогает и не подменяет: она
// одна и та же у обеих сторон, и ответ у неё от них не зависит.
//
// Что здесь важно подать, а не оставить заливкой:
//
//   +0xC4  радиус — делитель дважды, и ноль в нём законный вход;
//   +0xCC  доля тормоза — она же порог блокировки (> 0.5) и порог обнуления
//          угловой скорости в самом хвосте (> 0.0), то есть три ветви от
//          одного поля;
//   +0xE0  накопитель продольного момента — единственное поле, которое тело
//          и читает, и оставляет следующему кадру;
//   +0xFC  номер колеса — и строка в обеих записях, и признак «это первое
//          колесо», от которого боковая сила множится на 0.75 или на 1.5.
//
// Записи стенд держит порознь от их массивов строк: у обеих объект хранит
// массив указателем в +0x08, и подменить надо было бы оба.

namespace nfs::math {
void NFS_THISCALL UpdateTyreForces_6906b0(void* self, float lateral,
                                          float rolling, float load, float);
}  // namespace nfs::math

namespace {

using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = void NFS_THISCALL(void*, float, float, float, float);

Twin<0x120> g_self;
Twin<0x20> g_driveOwner;
Twin<0x20> g_tyreOwner;
Twin<0x40> g_driveRows;
Twin<0x80> g_tyreRows;

void Reset(int index, float radius, float driveShare, float brakeShare,
           float spin, float carried) {
    g_self.Fill(0x4b);
    g_driveOwner.Fill(0x4b);
    g_tyreOwner.Fill(0x4b);
    g_driveRows.Fill(0x4b);
    g_tyreRows.Fill(0x4b);

    g_self.Seed(0xc4u, radius);
    g_self.Seed(0xc8u, driveShare);
    g_self.Seed(0xccu, brakeShare);
    g_self.Seed(0xd0u, spin);
    g_self.Seed(0xd4u, 0.0f);
    g_self.Seed(0xd8u, 0.0f);
    g_self.Seed(0xdcu, 0.0f);
    g_self.Seed(0xe0u, carried);
    g_self.Seed(0xe4u, 0.0f);
    g_self.Seed(0xf0u, 0.0f);
    g_self.SeedWord(0xfcu, static_cast<unsigned>(index));
    g_self.SeedByte(0x100u, 0x00);
    g_self.Seed(0x104u, 0.0f);
    g_self.SeedPointer(0xf4u, g_tyreOwner, 0u);
    g_self.SeedPointer(0xf8u, g_driveOwner, 0u);

    g_tyreOwner.SeedPointer(0x08u, g_tyreRows, 0u);
    g_driveOwner.SeedPointer(0x08u, g_driveRows, 0u);

    // Момент двигателя по строке колеса и общий тормозной момент.
    for (unsigned i = 0; i < 4u; ++i) {
        g_driveRows.Seed(0x08u + i * 4u, 120.0f + 30.0f * static_cast<float>(i));
    }
    g_driveRows.Seed(0x10u, 80.0f);

    // Строки шины: сцепление, предел скольжения, предел сцепления.
    for (unsigned i = 0; i < 4u; ++i) {
        g_tyreRows.Seed(i * 4u + 0x18u, 1.0f + 0.25f * static_cast<float>(i));
        g_tyreRows.Seed(i * 4u + 0x20u, 0.9f);
        g_tyreRows.Seed(i * 4u + 0x38u, 1.1f);
    }
}

int Run(const char* what, unsigned label, float lateral, float rolling,
        float load) {
    char name[96];
    snprintf(name, sizeof name, "%s[%u]", what, label);

    ResetCoprocessor();
    nfs::math::UpdateTyreForces_6906b0(g_self.Ours(), lateral, rolling, load,
                                       0.0f);

    ResetCoprocessor();
    nfs::OriginalAt<Fn>(0x006906b0u)(g_self.Theirs(), lateral, rolling, load,
                                     0.0f);

    int bad = g_self.Compare(name);
    bad += g_driveOwner.Compare(name);
    bad += g_tyreOwner.Compare(name);
    bad += g_driveRows.Compare(name);
    bad += g_tyreRows.Compare(name);
    return bad;
}

int TyreForcesCase() {
    int bad = 0;
    unsigned label = 0;

    // Обычный ход: четыре колеса, катящееся и стоящее, с тормозом и без.
    {
        static const float kRolling[] = {-20.0f, -1.5f, -1.0f, -0.5f, 0.0f,
                                         0.5f,   1.0f,  1.5f,  20.0f};
        static const float kBrakes[] = {0.0f, 0.25f, 0.5f, 0.75f, 1.0f};
        for (int index = 0; index < 4; ++index) {
            for (unsigned r = 0; r < sizeof(kRolling) / sizeof(kRolling[0]);
                 ++r) {
                for (unsigned b = 0; b < sizeof(kBrakes) / sizeof(kBrakes[0]);
                     ++b) {
                    Reset(index, 0.33f, 0.5f, kBrakes[b], 12.0f, 5.5f);
                    bad += Run("ход", label++, 0.7f, kRolling[r], 4000.0f);
                }
            }
        }
    }

    // Боковая скорость: знак переворачивает силу, а на стоящем колесе она же
    // и есть множитель, зажатый единицей.
    {
        static const float kLateral[] = {-30.0f, -1.5f, -1.0f, -0.5f, -0.0f,
                                         0.0f,   0.5f,  1.0f,  1.5f,  30.0f};
        for (unsigned l = 0; l < sizeof(kLateral) / sizeof(kLateral[0]); ++l) {
            for (unsigned slow = 0; slow < 2u; ++slow) {
                Reset(1, 0.33f, 0.5f, 0.0f, 12.0f, 5.5f);
                bad += Run("бок", label++, kLateral[l],
                           slow != 0u ? 0.25f : 30.0f, 4000.0f);
            }
        }
    }

    // Нагрузка: строго положительная кладётся как есть, всё прочее нулём.
    {
        static const float kLoads[] = {-1000.0f, -0.0f, 0.0f, 1e-30f, 0.5f,
                                       4000.0f, 1e30f};
        for (unsigned n = 0; n < sizeof(kLoads) / sizeof(kLoads[0]); ++n) {
            Reset(2, 0.33f, 0.5f, 0.25f, 12.0f, 5.5f);
            bad += Run("нагрузка", label++, 0.7f, 8.0f, kLoads[n]);
        }
    }

    // Радиус: он делитель дважды, и ноль в нём законный вход.
    {
        static const float kRadii[] = {0.0f, -0.0f, 1e-30f, 0.1f, 0.33f, 2.0f,
                                       1e30f};
        for (unsigned r = 0; r < sizeof(kRadii) / sizeof(kRadii[0]); ++r) {
            Reset(0, kRadii[r], 0.5f, 0.25f, 12.0f, 5.5f);
            bad += Run("радиус", label++, 0.7f, 8.0f, 4000.0f);
        }
    }

    // Круг трения: сила поднимается до предела сцепления и за него.
    {
        static const float kSticking[] = {0.0f, 0.001f, 0.5f, 1.1f, 100.0f};
        static const float kSliding[] = {0.0f, 0.45f, 0.9f, 2.0f};
        for (unsigned s = 0; s < sizeof(kSticking) / sizeof(kSticking[0]);
             ++s) {
            for (unsigned d = 0; d < sizeof(kSliding) / sizeof(kSliding[0]);
                 ++d) {
                Reset(3, 0.33f, 0.5f, 0.25f, 12.0f, 5.5f);
                for (unsigned i = 0; i < 4u; ++i) {
                    g_tyreRows.Seed(i * 4u + 0x20u, kSliding[d]);
                    g_tyreRows.Seed(i * 4u + 0x38u, kSticking[s]);
                }
                bad += Run("круг трения", label++, 0.7f, 8.0f, 4000.0f);
            }
        }
    }

    // Накопитель: он один переживает вызов, и обе половины накопления кладутся
    // в него порознь.
    {
        static const float kCarried[] = {-1e6f, -1.0f, 0.0f, 1.0f, 1e6f,
                                         1e30f};
        for (unsigned c = 0; c < sizeof(kCarried) / sizeof(kCarried[0]); ++c) {
            for (unsigned dir = 0; dir < 2u; ++dir) {
                Reset(0, 0.33f, 0.5f, 0.25f, 12.0f, kCarried[c]);
                bad += Run("накопитель", label++, 0.7f,
                           dir != 0u ? 8.0f : -8.0f, 4000.0f);
            }
        }
    }

    // Особые значения по каждому из трёх аргументов порознь.
    for (unsigned v = 0; v < kValueCount; ++v) {
        Reset(0, 0.33f, 0.5f, 0.25f, 12.0f, 5.5f);
        bad += Run("особое: бок", label++, kValues[v], 8.0f, 4000.0f);
        Reset(0, 0.33f, 0.5f, 0.25f, 12.0f, 5.5f);
        bad += Run("особое: качение", label++, 0.7f, kValues[v], 4000.0f);
        Reset(0, 0.33f, 0.5f, 0.25f, 12.0f, 5.5f);
        bad += Run("особое: нагрузка", label++, 0.7f, 8.0f, kValues[v]);
        Reset(0, kValues[v], 0.5f, 0.25f, 12.0f, 5.5f);
        bad += Run("особое: радиус", label++, 0.7f, 8.0f, 4000.0f);
        Reset(0, 0.33f, 0.5f, 0.25f, kValues[v], 5.5f);
        bad += Run("особое: скорость", label++, 0.7f, 8.0f, 4000.0f);
    }

    // Неудобные числа: доли, у которых точная сумма и её округление лежат по
    // разные стороны порога, и угол скольжения возле границ отсчётов кривой.
    {
        static const float kSlips[][3] = {
            {0.1f, 0.3f, 4000.7f},      {0.35f, 1.0000001f, 3999.65f},
            {-0.7f, 0.30000001f, 12.5f}, {0.9999999f, 1.0000001f, 700.35f},
            {0.0333333f, 1.0f, 1234.5f}, {0.2333333f, 1.0f, 1234.5f},
            {-0.0333333f, 1.0f, 1234.5f},
        };
        for (unsigned s = 0; s < sizeof(kSlips) / sizeof(kSlips[0]); ++s) {
            for (int index = 0; index < 2; ++index) {
                Reset(index, 0.3123f, 0.4567f, 0.2345f, 11.111f, 5.4321f);
                bad += Run("доли", label++, kSlips[s][0], kSlips[s][1],
                           kSlips[s][2]);
            }
        }
    }

    // Круг трения у самого нуля. Второе условие круга -- длина больше тысячной
    // -- до сих пор ничего не решало: при пределе сцепления 0 и нагрузке 4000
    // первое условие держалось, а длина была велика. Здесь наоборот:
    // сцепление шины нулевое (боковой силы нет вовсе), моменты нулевые, и вся
    // длина -- это накопитель, поделённый на радиус. Предел сцепления взят
    // отрицательным, чтобы первое условие держалось на любой длине, и решает
    // тогда ровно второе.
    {
        static const float kCarried[] = {0.0f,    1e-7f, 1e-5f,
                                         3.3e-5f, 1e-4f, 1e-3f, 1e-2f};
        for (unsigned c = 0; c < sizeof(kCarried) / sizeof(kCarried[0]); ++c) {
            Reset(0, 0.1f, 0.0f, 0.0f, 0.0f, kCarried[c]);
            for (unsigned i = 0; i < 4u; ++i) {
                g_tyreRows.Seed(i * 4u + 0x18u, 0.0f);
                g_tyreRows.Seed(i * 4u + 0x20u, 0.9f);
                g_tyreRows.Seed(i * 4u + 0x38u, -1.0f);
            }
            for (unsigned i = 0; i < 4u; ++i) {
                g_driveRows.Seed(0x08u + i * 4u, 0.0f);
            }
            g_driveRows.Seed(0x10u, 0.0f);
            bad += Run("круг у нуля", label++, 0.0f, 8.0f, 4000.0f);
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x006906b0, "UpdateTyreForces", TyreForcesCase);
