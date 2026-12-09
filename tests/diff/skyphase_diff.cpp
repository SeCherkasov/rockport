#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x00769360 — шаг фазы неба, отскок от обоих концов и сборка
// направления света.
//
// Наружу тело зовёт четыре вещи. Синус (0x0045DBD0 с хвостовым переходом в
// таблицу 0x0045DB30) и приведение к единичной длине (0x0045F490)
// самодостаточны: всё, что они берут по абсолютному адресу, — константы
// `.rdata`. Две остальные — часовые.
//
// 0x00735620 спрашивает, не ведёт ли небо сценарий: байт по 0x009B0FA0+0x19,
// а при нуле ещё и 0x0078EBA0, который смотрит на два слова по 0x009B41FC и
// 0x009B4220. Все три сажаются в ноль, и ответ выходит «не ведёт».
//
// Иначе тело зовёт 0x00735A30, а тот через 0x0078B2C0 уходит в **импорт** по
// 0x008900A4 — часы. Стенд импортов не разрешает, и ответ у часов к тому же
// разный на двух вызовах подряд, так что сравнивать там нечего по
// построению. Эта ветвь остаётся за разбором намеренно, и в ней ровно одна
// строка: фаза берётся у сценария как есть.
//
// Всё остальное проверяется. Порогов у фазы четыре — два отскока и два зажима,
// и полярности у них разные: отскок вниз бьёт по строгому «меньше», отскок
// вверх по строгому «больше», нижний зажим отдаёт не-число порогу, верхний
// оставляет не-число на месте. Набор поэтому кладёт фазу на каждую границу
// точно и по обе стороны от неё, а не-число проводит через все пять полей.
//
// Шаг фазы гасится нулём в поле +0x00 там, где спрашивается граница: тогда
// новая фаза равна старой в точности, и порог задаётся числом, а не суммой.

namespace nfs::math {
void NFS_THISCALL AdvanceSkyPhase_769360(void* self);
}  // namespace nfs::math

namespace {

using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::MakeWritable;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = void NFS_THISCALL(void*);

const unsigned kModeSlot = 0x00925e90u;
const unsigned kSkySlot = 0x009b0fa0u;
const unsigned kFirstGate = 0x009b41fcu;
const unsigned kSecondGate = 0x009b4220u;
const unsigned kRuntimeSlot = 0x009259bcu;

Twin<0x190> g_self;

void Prepare(unsigned mode, float runtime, float scale, int travel, float phase,
             float first, float second) {
    g_self.Fill(0x4b);
    g_self.Seed(0x00u, scale);
    g_self.SeedWord(0x04u, static_cast<unsigned>(travel));
    g_self.Seed(0x08u, phase);
    g_self.Seed(0x0cu, first);
    g_self.Seed(0x10u, second);
    for (unsigned i = 0; i < 3; ++i) {
        g_self.Seed(0x170u + i * 4u, 0.0f);
        g_self.Seed(0x180u + i * 4u, 0.0f);
    }
    g_self.SeedWord(0x17cu, 0u);
    g_self.SeedWord(0x18cu, 0u);

    *reinterpret_cast<unsigned*>(kModeSlot) = mode;
    *reinterpret_cast<float*>(kRuntimeSlot) = runtime;
}

int Run(const char* what, unsigned label) {
    char name[96];
    snprintf(name, sizeof name, "%s[%u]", what, label);

    ResetCoprocessor();
    nfs::math::AdvanceSkyPhase_769360(g_self.Ours());
    ResetCoprocessor();
    nfs::OriginalAt<Fn>(0x00769360u)(g_self.Theirs());

    return g_self.Compare(name);
}

// Границы фазы: 0.05 и 0.35 снизу, 0.95 и 0.65 сверху. Каждая берётся точно и
// с обеих сторон, шагом в один и в несколько последних битов.
const float kPhases[] = {
    0.0f,
    0.05f,
    0.049999997f,
    0.050000004f,
    0.35f,
    0.34999996f,
    0.35000005f,
    0.5f,
    0.65f,
    0.6499999f,
    0.65000004f,
    0.95f,
    0.94999993f,
    0.95000005f,
    1.0f,
    -0.5f,
    1.5f,
    0.123f,
    0.777f,
};
const unsigned kPhaseCount = sizeof(kPhases) / sizeof(kPhases[0]);

// Углы: обе оси, включая те, что уводят синус за его таблицу.
const float kAngles[] = {0.0f,  0.3f,  1.5707964f, 3.14159274f,
                         -0.7f, 6.28f, 100.0f,     -100.0f};
const unsigned kAngleCount = sizeof(kAngles) / sizeof(kAngles[0]);

int SkyPhaseCase() {
    if (!MakeWritable(kModeSlot, 4) || !MakeWritable(kSkySlot, 0x20) ||
        !MakeWritable(kFirstGate, 4) || !MakeWritable(kSecondGate, 4) ||
        !MakeWritable(kRuntimeSlot, 4)) {
        printf("    глобали не открылись на запись\n");
        return 1;
    }
    // Небо ведут часы, а не сценарий: иначе тело уходит в импорт.
    *reinterpret_cast<unsigned char*>(kSkySlot + 0x19u) = 0u;
    *reinterpret_cast<int*>(kFirstGate) = 0;
    *reinterpret_cast<int*>(kSecondGate) = 0;

    int bad = 0;
    unsigned label = 0;

    // Границы фазы при погашенном шаге, в обоих полосах.
    static const unsigned kModes[] = {3u, 0u, 2u, 4u};
    for (unsigned m = 0; m < sizeof(kModes) / sizeof(kModes[0]); ++m) {
        for (unsigned p = 0; p < kPhaseCount; ++p) {
            Prepare(kModes[m], 1.0f, 0.0f, 1, kPhases[p], 0.3f, -0.7f);
            bad += Run("граница фазы", label++);
        }
    }

    // Шаг: время, множитель и направление хода. Направление отражается на
    // отскоке, поэтому берётся по обе стороны нуля и нулём.
    static const float kRuntimes[] = {0.0f, 1.0f, 16.6666f, -8.0f, 1000.0f};
    static const float kScales[] = {0.0f, 1.0f, -1.0f, 60.0f, 0.001f};
    static const int kTravels[] = {0, 1, -1, 60, -60, 100000};
    for (unsigned r = 0; r < sizeof(kRuntimes) / sizeof(kRuntimes[0]); ++r) {
        for (unsigned s = 0; s < sizeof(kScales) / sizeof(kScales[0]); ++s) {
            for (unsigned t = 0; t < sizeof(kTravels) / sizeof(kTravels[0]);
                 ++t) {
                Prepare(3u, kRuntimes[r], kScales[s], kTravels[t], 0.5f, 0.3f,
                        -0.7f);
                bad += Run("шаг", label++);
            }
        }
    }

    // У самого порога шага. Оригинал сторожит пол по **широкой** сумме
    // (`fcom` над тем, что осталось на стеке после `fst`), а потолок — по
    // **записанной** (`fld DWORD PTR [esp+0x18]`), и различие между двумя
    // сторожами видно только там, где точная сумма и её округление до
    // четырёх байт лежат по разные стороны порога. Такой вход не приходит
    // сам: время подобрано так, чтобы шаг вышел долей последнего бита фазы.
    //
    // При полосе 0.35 потолок таким входом не берётся вовсе — 1 − 0.35f
    // приходится **ровно на середину** между двумя соседними числами, и ни
    // одно значение не может лежать ниже него и округляться выше. Строки для
    // этой полосы стоя́т ради пола.
    static const struct {
        unsigned mode;
        float runtime;
        float phase;
    } kEdges[] = {
        {0u, 2.95042969e-06f, 0.049999997f},
        {0u, 1.11758698e-06f, 0.049999997f},
        {0u, 2.36034375e-05f, 0.949999988f},
        {0u, 8.94069581e-06f, 0.949999988f},
        {3u, 2.36034375e-05f, 0.349999964f},
        {3u, 8.94069581e-06f, 0.349999964f},
        {3u, 2.36034375e-05f, 0.649999976f},
        {3u, 8.94069581e-06f, 0.649999976f},
    };
    for (unsigned e = 0; e < sizeof(kEdges) / sizeof(kEdges[0]); ++e) {
        Prepare(kEdges[e].mode, kEdges[e].runtime, 1.0f, 1, kEdges[e].phase,
                0.3f, -0.7f);
        bad += Run("у порога шага", label++);
    }

    // Углы: обе оси по всей решётке, при фазе посередине полосы.
    for (unsigned a = 0; a < kAngleCount; ++a) {
        for (unsigned b = 0; b < kAngleCount; ++b) {
            Prepare(3u, 1.0f, 0.0f, 1, 0.5f, kAngles[a], kAngles[b]);
            bad += Run("углы", label++);
        }
    }

    // Особые значения по одному на прогон: множитель, фаза, обе оси и время.
    static const unsigned kCells[] = {0x00u, 0x08u, 0x0cu, 0x10u};
    for (unsigned c = 0; c < sizeof(kCells) / sizeof(kCells[0]); ++c) {
        for (unsigned v = 0; v < kValueCount; ++v) {
            Prepare(3u, 1.0f, 1.0f, 1, 0.5f, 0.3f, -0.7f);
            g_self.Seed(kCells[c], kValues[v]);
            bad += Run("особое в объекте", label++);
        }
    }
    for (unsigned v = 0; v < kValueCount; ++v) {
        Prepare(3u, kValues[v], 1.0f, 1, 0.5f, 0.3f, -0.7f);
        bad += Run("особое во времени", label++);
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00769360, "AdvanceSkyPhase", SkyPhaseCase);
