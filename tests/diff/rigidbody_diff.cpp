#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x006978F0 — один шаг интегрирования твёрдого тела.
//
// Наружу тело зовёт четыре вещи, и все четыре в образе и самодостаточны:
// поворот вектора матрицей (0x00401670), произведение кватернионов
// (0x004866C0), сборка базиса из кватерниона (0x005CA910) и досборка
// подобъекта (0x00486BD0, который сам зовёт ещё 0x004665B0 и дважды
// 0x005CAB00). Ни одна из них не читает глобалей, которых в стенде нет.
//
// Тело достаётся двойным разыменованием: `self+0x78` держит указатель на
// указатель. Пара блоков поэтому три — объект, тело и держатель между ними, —
// и держатель сравнивается тоже: запись в него была бы находкой.
//
// Проверяются четыре решения. Замороженное тело гасит обе скорости и выходит.
// Шесть зажимов (по три на скорость) написаны у оригинала одной формой —
// `test ah,0x5` с `jp` на верхний предел, — и не-число уходит у неё **на
// предел**, а не насквозь; набор проводит не-число через каждую из шести
// величин. Ход кватерниона идёт, только когда угловая скорость не ноль, и
// сравнение там `fucompp` с `test ah,0x44` и `jnp`: не-число в блок
// **попадает**. И длина кватерниона считается из двух округлённых
// составляющих и двух широких, а обратный корень округляется до того, как
// умножит все четыре.

namespace nfs::math {
void NFS_THISCALL RigidBody_DoIntegration(void* self, float step);
}  // namespace nfs::math

namespace {

using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = void NFS_THISCALL(void*, float);

Twin<0x100> g_self;
Twin<0x100> g_body;
Twin<0x10> g_holder;

// Матрица 4x4 со строкой в шестнадцать байт: столько читает 0x00401670
// (+0x00, +0x10, +0x20 и далее) и столько пишет 0x00486BD0.
const float kIdentity[16] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
                             0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};

// Поворот на 30 градусов вокруг Y, со смещением в четвёртой строке.
const float kTurned[16] = {0.8660254f, 0.0f,  -0.5f, 0.0f, 0.0f, 1.0f,
                           0.0f,       0.0f,  0.5f,  0.0f, 0.8660254f, 0.0f,
                           1.5f,       -2.5f, 0.75f, 1.0f};

void SeedMatrix(Twin<0x100>& block, unsigned base, const float* matrix) {
    for (unsigned i = 0; i < 16; ++i) {
        block.Seed(base + i * 4u, matrix[i]);
    }
}

struct Scene {
    float quaternion[4];
    float position[3];
    float linear[3];
    float angular[3];
    float scale;
    float force[3];
    float torque[3];
    float sub[3];
    float pivot[3];
    unsigned char frozen;
    const float* basis;
    const float* frame;
};

void Prepare(const Scene& scene) {
    g_self.Fill(0x4b);
    g_body.Fill(0x4b);
    g_holder.Fill(0x4b);

    for (unsigned i = 0; i < 4; ++i) {
        g_body.Seed(0x00u + i * 4u, scene.quaternion[i]);
    }
    for (unsigned i = 0; i < 3; ++i) {
        g_body.Seed(0x10u + i * 4u, scene.position[i]);
        g_body.Seed(0x20u + i * 4u, scene.linear[i]);
        g_body.Seed(0x30u + i * 4u, scene.angular[i]);
        g_body.Seed(0x50u + i * 4u, scene.force[i]);
        g_body.Seed(0x60u + i * 4u, scene.torque[i]);
        g_body.Seed(0x40u + i * 4u, scene.sub[i]);
        g_self.Seed(0xf0u + i * 4u, scene.pivot[i]);
    }
    g_body.Seed(0x3cu, scene.scale);
    // Флаг лежит в слове, которое больше никто не трогает: остальные три
    // байта сажаются нулём, чтобы заливка не читалась как флаг.
    g_body.SeedWord(0x5cu, static_cast<unsigned>(scene.frozen) << 8);

    SeedMatrix(g_body, 0x70u, scene.basis);
    SeedMatrix(g_self, 0x90u, scene.frame);
}

int Run(const char* what, unsigned label, float step) {
    char name[96];
    snprintf(name, sizeof name, "%s[%u]", what, label);

    g_holder.SeedPointer(0x00u, g_body);
    g_self.SeedPointer(0x78u, g_holder);

    ResetCoprocessor();
    nfs::math::RigidBody_DoIntegration(g_self.Ours(), step);
    ResetCoprocessor();
    nfs::OriginalAt<Fn>(0x006978f0u)(g_self.Theirs(), step);

    int bad = g_self.Compare(name);
    bad += g_body.Compare(name);
    bad += g_holder.Compare(name);
    return bad;
}

const Scene kBase = {
    {0.0f, 0.0f, 0.0f, 1.0f},     // кватернион
    {1.0f, 2.0f, 3.0f},           // положение
    {10.0f, -20.0f, 30.0f},       // скорость
    {0.3f, -0.7f, 0.1f},          // угловая скорость
    2.5f,                         // множитель силы
    {5.0f, -7.0f, 11.0f},         // сила
    {0.25f, 0.5f, -0.75f},        // момент
    {2.0f, 4.0f, 8.0f},           // подобъект
    {0.35f, -0.7f, 1.25f},        // сдвиг оси
    0u,                           // не заморожено
    kIdentity,
    kIdentity,
};

const float kSteps[] = {0.0f,  0.016666668f, 1.0f,  -0.5f,
                        100.0f, 1e-7f,       0.35f, 3.0f};
const unsigned kStepCount = sizeof(kSteps) / sizeof(kSteps[0]);

int RigidBodyCase() {
    int bad = 0;
    unsigned label = 0;

    // Шаг по времени при обычной обстановке и при повёрнутых матрицах.
    for (unsigned s = 0; s < kStepCount; ++s) {
        Scene scene = kBase;
        Prepare(scene);
        bad += Run("шаг", label++, kSteps[s]);

        scene.basis = kTurned;
        scene.frame = kTurned;
        Prepare(scene);
        bad += Run("шаг с поворотом", label++, kSteps[s]);
    }

    // Заморожено: обе скорости гасятся, и больше не делается ничего.
    for (unsigned f = 1; f < 4; ++f) {
        Scene scene = kBase;
        scene.frozen = static_cast<unsigned char>(f == 3 ? 0xffu : f);
        Prepare(scene);
        bad += Run("заморожено", label++, 0.016666668f);
    }

    // Зажимы: скорость и угловая скорость по обе стороны от своих пределов и
    // ровно на них. Сила и момент погашены, чтобы предел задавался числом.
    static const float kNear300[] = {299.99997f, 300.0f, 300.00003f, -299.99997f,
                                     -300.0f,    -300.00003f, 1e30f, -1e30f};
    static const float kNear30[] = {29.999998f, 30.0f, 30.000002f, -29.999998f,
                                    -30.0f,     -30.000002f, 1e30f, -1e30f};
    for (unsigned v = 0; v < sizeof(kNear300) / sizeof(kNear300[0]); ++v) {
        for (unsigned axis = 0; axis < 3; ++axis) {
            Scene scene = kBase;
            scene.scale = 0.0f;
            scene.force[0] = scene.force[1] = scene.force[2] = 0.0f;
            scene.torque[0] = scene.torque[1] = scene.torque[2] = 0.0f;
            scene.linear[axis] = kNear300[v];
            Prepare(scene);
            bad += Run("зажим скорости", label++, 0.0f);

            Scene other = kBase;
            other.torque[0] = other.torque[1] = other.torque[2] = 0.0f;
            other.angular[axis] = kNear30[v];
            Prepare(other);
            bad += Run("зажим вращения", label++, 0.0f);
        }
    }

    // Угловая скорость ровно ноль: ход кватерниона пропускается целиком.
    {
        Scene scene = kBase;
        scene.angular[0] = scene.angular[1] = scene.angular[2] = 0.0f;
        scene.torque[0] = scene.torque[1] = scene.torque[2] = 0.0f;
        Prepare(scene);
        bad += Run("вращения нет", label++, 0.016666668f);

        scene.angular[0] = -0.0f;
        Prepare(scene);
        bad += Run("вращения нет, минус ноль", label++, 0.016666668f);
    }

    // Кватернион: единичный, ненормированный, нулевой (обратный корень уходит
    // в бесконечность) и с не-числом.
    static const float kQuaternions[][4] = {
        {0.0f, 0.0f, 0.0f, 1.0f},
        {0.5f, 0.5f, 0.5f, 0.5f},
        {0.1f, 0.3f, -0.7f, 0.35f},
        {0.0f, 0.0f, 0.0f, 0.0f},
        {1e30f, 1e30f, 1e30f, 1e30f},
        {1e-30f, 0.0f, 0.0f, 1e-30f},
        // Десятичная решётка: у единичного кватерниона четвёртая
        // составляющая произведения выходит нулём, и широкое значение
        // совпадает со своим округлением байт в байт. Разницу между
        // «широкое на округлённое» и «широкое на широкое» видно только
        // там, где произведение по четвёртой оси не ноль.
        {0.1f, 0.2f, 0.3f, 0.4f},
        {0.7f, -0.35f, 0.15f, 0.9f},
        {-0.13f, 0.77f, 0.41f, 0.23f},
        {0.33f, 0.33f, 0.33f, 0.33f},
        {0.9f, 0.1f, -0.2f, 0.6f},
        {-0.45f, -0.55f, 0.65f, -0.75f},
        {0.07f, 0.93f, -0.11f, 0.87f},
        {0.29f, -0.61f, 0.83f, 0.17f},
        {1.7f, 0.3f, -2.3f, 0.9f},
        {0.001f, 0.002f, 0.003f, 0.004f},
        {12.5f, -7.25f, 3.125f, 19.0f},
        {0.6f, 0.8f, 0.0f, 0.0f},
    };
    for (unsigned q = 0; q < sizeof(kQuaternions) / sizeof(kQuaternions[0]);
         ++q) {
        Scene scene = kBase;
        for (unsigned i = 0; i < 4; ++i) {
            scene.quaternion[i] = kQuaternions[q][i];
        }
        Prepare(scene);
        bad += Run("кватернион", label++, 0.016666668f);
    }

    // Особые значения по одному на прогон: каждая величина тела и шаг.
    static const unsigned kCells[] = {0x00u, 0x0cu, 0x10u, 0x20u, 0x30u,
                                      0x34u, 0x38u, 0x3cu, 0x40u, 0x50u,
                                      0x60u, 0x70u};
    for (unsigned c = 0; c < sizeof(kCells) / sizeof(kCells[0]); ++c) {
        for (unsigned v = 0; v < kValueCount; ++v) {
            Prepare(kBase);
            g_body.Seed(kCells[c], kValues[v]);
            bad += Run("особое в теле", label++, 0.016666668f);
        }
    }
    for (unsigned v = 0; v < kValueCount; ++v) {
        Prepare(kBase);
        bad += Run("особый шаг", label++, kValues[v]);

        Prepare(kBase);
        g_self.Seed(0xf0u, kValues[v]);
        bad += Run("особая ось", label++, 0.016666668f);
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x006978f0, "IntegrateRigidBody", RigidBodyCase);
