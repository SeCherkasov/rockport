#include "case.h"
#include "core/original.h"
#include "game/attrib/legacy/uspline.h"
#include "twin.h"

// Разборы дорожной геометрии: тех девяти тел, по которым ведут машину трафик
// и полиция, — кривизна пути и её плоская половина, ближайший поворот, шаг
// таблицы, рампа поворота, параметр отрезка, упакованная доля, дополнение
// поля и скользящее среднее. Доля поля (0x0046EBF0) — того же семейства и
// того же дня, но разобрана она там, где лежит её тело: geom4_diff.cpp.
//
// Заведён 6 сентября 2026, после того как `make width` показал у всех
// десяти расхождение ширины. Образец у них один: оригинал держит
// промежуточное значение в st(0) во всю ширину и кладёт рядом округлённую
// копию инструкцией `fst`, а сравнение сразу за складом читает широкую,
// тогда как всё ниже — комбинации, зажим, ответ — читает узкую. Одной
// переменной этого не записать, и до правки обе стороны у нас читали одно и
// то же число. Проверялось это глазами по дизассемблеру; здесь оно
// проверяется байтами.
//
// Ответ снимается во всю ширину регистра, а не как `float`: почти у всех
// хотя бы один выход кончается арифметикой без склада, и сужение обеих
// сторон округлило бы нашу ровно так же, как её округлил бы GCC, — то есть
// погасило бы именно то расхождение, ради которого разбор написан. Там, где
// наше объявление осталось узким, указатель приводится к широкой подписи:
// ответ лежит в st(0) при обоих типах.
//
// Проверено контрастом, а не прогоном: с телами по состоянию на HEAD
// (4dec954) разбор печатает сотни расхождений — 166 у скользящего среднего,
// 55 у параметра отрезка, 13 у ближайшего поворота, — а с исправленными
// сходится весь. Числа эти и есть доказательство того, что правки дня
// закрывают настоящее расхождение, а не переставляют запись.

namespace nfs::math {

float NFS_STDCALL NearestTurn(float reference, float angle);
long double NFS_STDCALL TableStepAt(const char* entry, const void* table);
float RampOfTurn(const void* self);
float NFS_THISCALL ComplementOfField(const void* self);
float NFS_THISCALL SegmentParameter(const void* self, unsigned);
float NFS_THISCALL ClampedPackedFraction(const void* self);
float NFS_THISCALL AverageAndClamp(void* self, float sample);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareWideOne;
using ::nfs::diff::kInf;
using ::nfs::diff::kNaN;
using ::nfs::diff::kNegInf;
using ::nfs::diff::kNegZero;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::Twin;

// Числа, на которых слышно округление посреди выражения: особые значения
// проверяют ветвление, а десятичные доли — ширину. Без вторых половина
// правок этого дня прошла бы стенд молча.
const float kOdd[] = {0.0f,   kNegZero, 0.1f,   0.3f,     0.7f,  0.35f,
                      1.0f,   -1.0f,    2.0f,   -0.25f,   0.5f,  1e-30f,
                      1e30f,  kInf,     kNegInf, kNaN,    3.3f,  -7.7f,
                      1.0f / 3.0f, 0.9999999f, 1.0000001f, 123.456f};
const unsigned kOddCount = sizeof(kOdd) / sizeof(kOdd[0]);

Twin<0x200> g_object;
Twin<0x400> g_table;

// ---------------------------------------------------------- 0x0046B980
//
// Ближайший из угла и того же угла на поворот в обе стороны. Чистая: ни
// объекта, ни глобалей — только два числа и константа 0x00890960.

int NearestTurnCase() {
    using Fn = long double NFS_STDCALL(float, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0046b980);
    Fn* const ours = reinterpret_cast<Fn*>(
        reinterpret_cast<void*>(&nfs::math::NearestTurn));

    // Углы, у которых разность с опорной точкой ложится по обе стороны от
    // ста восьмидесяти: там и решается, какой из трёх кандидатов ближе.
    const float kAngles[] = {0.0f,   1.0f,    -1.0f,   90.0f,  -90.0f,
                             179.9f, 180.0f,  180.1f,  270.0f, 359.9f,
                             360.0f, 361.0f,  -359.9f, 720.0f, 1e30f,
                             kNaN,   kInf,    kNegInf, kNegZero, 0.1f};
    const unsigned count = sizeof(kAngles) / sizeof(kAngles[0]);

    int bad = 0;
    unsigned label = 0;
    for (unsigned r = 0; r < count; ++r) {
        for (unsigned a = 0; a < count; ++a) {
            ::nfs::diff::ResetCoprocessor();
            const long double theirs = original(kAngles[r], kAngles[a]);
            ::nfs::diff::ResetCoprocessor();
            const long double mine = ours(kAngles[r], kAngles[a]);
            bad += CompareWideOne("NearestTurn", label++, mine, theirs);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0046E530
//
// Разность двух соседних записей таблицы, названных адресом одной из них.
// Записи по 0x84 байта начинаются на +0x28, число их — слово по +0x14, а
// само значение лежит по +0x38 внутри записи.

int TableStepAtCase() {
    using Fn = long double NFS_STDCALL(const char*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0046e530);

    const short counts[] = {0, 1, 2, 3};
    const int indices[] = {-2, -1, 0, 1, 2, 3, 4};

    int bad = 0;
    unsigned label = 0;
    for (unsigned c = 0; c < sizeof(counts) / sizeof(counts[0]); ++c) {
        for (unsigned i = 0; i < sizeof(indices) / sizeof(indices[0]); ++i) {
            g_table.Fill(0xcd);
            g_table.SeedShort(0x14, counts[c]);
            for (unsigned slot = 0; slot < 4; ++slot) {
                g_table.Seed(0x28 + slot * 0x84 + 0x38,
                             kOdd[(i * 5 + slot * 3) % kOddCount]);
            }

            const char* const theirEntry =
                static_cast<const char*>(g_table.Theirs()) + 0x28 +
                indices[i] * 0x84;
            const char* const ourEntry =
                static_cast<const char*>(g_table.Ours()) + 0x28 +
                indices[i] * 0x84;

            ::nfs::diff::ResetCoprocessor();
            const long double theirs = original(theirEntry, g_table.Theirs());
            ::nfs::diff::ResetCoprocessor();
            const long double mine =
                nfs::math::TableStepAt(ourEntry, g_table.Ours());
            bad += CompareWideOne("TableStepAt", label++, mine, theirs);
        }
    }

    // Отсутствующая таблица — не отдельный ответ: оригинал грузит ноль дважды
    // и падает в то же вычитание, которым кончается всякий другой путь.
    ::nfs::diff::ResetCoprocessor();
    const long double theirsNull = original(nullptr, nullptr);
    ::nfs::diff::ResetCoprocessor();
    const long double mineNull = nfs::math::TableStepAt(nullptr, nullptr);
    bad += CompareWideOne("TableStepAt", label++, mineNull, theirsNull);
    return bad;
}

// ---------------------------------------------------------- 0x0046EDB0
//
// Рампа поворота: сторож по +0x70, угол по +0x84, два склада `fst` подряд.

int RampOfTurnCase() {
    using Fn = long double(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0046edb0);
    Fn* const ours = reinterpret_cast<Fn*>(
        reinterpret_cast<void*>(&nfs::math::RampOfTurn));

    int bad = 0;
    unsigned label = 0;
    for (unsigned g = 0; g < kOddCount; ++g) {
        for (unsigned t = 0; t < kOddCount; ++t) {
            g_object.Fill(0xcd);
            g_object.Seed(0x70, kOdd[g]);
            g_object.Seed(0x84, kOdd[t]);

            ::nfs::diff::ResetCoprocessor();
            const long double theirs = original(g_object.Theirs());
            ::nfs::diff::ResetCoprocessor();
            const long double mine = ours(g_object.Ours());
            bad += CompareWideOne("RampOfTurn", label++, mine, theirs);
            bad += g_object.Compare("RampOfTurn");
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x006B8950
//
// Дополнение поля +0x3c до единицы, зажатое в единичный отрезок.

int ComplementOfFieldCase() {
    using Fn = long double NFS_THISCALL(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x006b8950);
    Fn* const ours = reinterpret_cast<Fn*>(
        reinterpret_cast<void*>(&nfs::math::ComplementOfField));

    int bad = 0;
    unsigned label = 0;
    for (unsigned v = 0; v < kOddCount; ++v) {
        g_object.Fill(0xcd);
        g_object.Seed(0x3c, kOdd[v]);

        ::nfs::diff::ResetCoprocessor();
        const long double theirs = original(g_object.Theirs());
        ::nfs::diff::ResetCoprocessor();
        const long double mine = ours(g_object.Ours());
        bad += CompareWideOne("ComplementOfField", label++, mine, theirs);
        bad += g_object.Compare("ComplementOfField");
    }
    for (unsigned v = 0; v < kValueCount; ++v) {
        g_object.Fill(0xcd);
        g_object.Seed(0x3c, kValues[v]);

        ::nfs::diff::ResetCoprocessor();
        const long double theirs = original(g_object.Theirs());
        ::nfs::diff::ResetCoprocessor();
        const long double mine = ours(g_object.Ours());
        bad += CompareWideOne("ComplementOfField", label++, mine, theirs);
        bad += g_object.Compare("ComplementOfField");
    }
    return bad;
}

// ---------------------------------------------------------- 0x004B06D0
//
// Параметр отрезка: (+0x10 - +0x08) / (+0x0c - +0x08), зажатый.

int SegmentParameterCase() {
    using Fn = long double NFS_THISCALL(const void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x004b06d0);
    Fn* const ours = reinterpret_cast<Fn*>(
        reinterpret_cast<void*>(&nfs::math::SegmentParameter));

    int bad = 0;
    unsigned label = 0;
    for (unsigned a = 0; a < kOddCount; ++a) {
        for (unsigned b = 0; b < kOddCount; ++b) {
            g_object.Fill(0xcd);
            g_object.Seed(0x08, kOdd[a]);
            g_object.Seed(0x0c, kOdd[b]);
            g_object.Seed(0x10, kOdd[(a + b) % kOddCount]);

            ::nfs::diff::ResetCoprocessor();
            const long double theirs = original(g_object.Theirs(), 0);
            ::nfs::diff::ResetCoprocessor();
            const long double mine = ours(g_object.Ours(), 0);
            bad += CompareWideOne("SegmentParameter", label++, mine, theirs);
            bad += g_object.Compare("SegmentParameter");
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x005DB4D0
//
// Упакованное полуслово по +0x10, развёрнутое в долю и зажатое в знаковый
// единичный отрезок.

int ClampedPackedFractionCase() {
    using Fn = long double NFS_THISCALL(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005db4d0);
    Fn* const ours = reinterpret_cast<Fn*>(
        reinterpret_cast<void*>(&nfs::math::ClampedPackedFraction));

    const short kPacked[] = {0, 1, -1, 100, -100, 4095, -4096, 16383,
                             -16384, 32767, -32768, 8191, -8192, 3, -3};

    int bad = 0;
    unsigned label = 0;
    for (unsigned v = 0; v < sizeof(kPacked) / sizeof(kPacked[0]); ++v) {
        g_object.Fill(0xcd);
        g_object.SeedShort(0x10, kPacked[v]);

        ::nfs::diff::ResetCoprocessor();
        const long double theirs = original(g_object.Theirs());
        ::nfs::diff::ResetCoprocessor();
        const long double mine = ours(g_object.Ours());
        bad += CompareWideOne("ClampedPackedFraction", label++, mine, theirs);
        bad += g_object.Compare("ClampedPackedFraction");
    }
    return bad;
}

// ---------------------------------------------------------- 0x00700DB0
//
// Скользящее среднее по +0x28: два склада одной суммы — в поле и в слот, —
// сторож по нерасплющенной, зажим и ответ по слоту. Поле пишется трижды, и
// сравнивается оно вместе со всем буфером.

int AverageAndClampCase() {
    using Fn = long double NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00700db0);
    Fn* const ours = reinterpret_cast<Fn*>(
        reinterpret_cast<void*>(&nfs::math::AverageAndClamp));

    int bad = 0;
    unsigned label = 0;
    for (unsigned h = 0; h < kOddCount; ++h) {
        for (unsigned s = 0; s < kOddCount; ++s) {
            g_object.Fill(0xcd);
            g_object.Seed(0x28, kOdd[h]);

            ::nfs::diff::ResetCoprocessor();
            const long double theirs = original(g_object.Theirs(), kOdd[s]);
            ::nfs::diff::ResetCoprocessor();
            const long double mine = ours(g_object.Ours(), kOdd[s]);
            bad += CompareWideOne("AverageAndClamp", label++, mine, theirs);
            bad += g_object.Compare("AverageAndClamp");
        }
    }
    return bad;
}

// ------------------------------------------- 0x005D2D50 и 0x005D2E60
//
// Кривизна пути в точке -- то, по чему ведут машину и трафик, и полиция.
// Обе читают у объекта матрицу базиса (шестнадцать float с нуля) и слово по
// +0x60, которым выбирается одна из двух матриц Безье, считают первую и
// вторую производные кубика и делят векторное произведение на куб длины
// касательной.
//
// Плоская из двух (0x005D2E60) кладёт двумерное произведение в слот
// (`fstp DWORD PTR [esp+0x24]` на 0x005D2EAA) и читает его обратно делимым,
// тогда как делитель остаётся широким; ответ обе оставляют в st(0)
// неокруглённым -- `fdiv` на 0x005D2E2C и `fdivr` на 0x005D2EFB, -- и потому
// снимается он во всю ширину.
Twin<0x100> g_node;

int CurvatureCase(const char* what, unsigned address,
                  long double (NFS_THISCALL* ours)(void*, float)) {
    using Fn = long double NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    const float kBasis[] = {0.0f,  1.0f,   -1.0f,  0.5f,   0.1f,  0.3f,
                            2.0f,  -0.25f, 3.3f,   -7.7f,  100.0f, 1e-8f};
    const unsigned basisCount = sizeof(kBasis) / sizeof(kBasis[0]);
    const float kParams[] = {0.0f, 0.1f, 0.25f, 1.0f / 3.0f, 0.5f, 0.7f,
                             1.0f, 2.0f, -1.0f, kNaN, kInf, kNegZero};
    const unsigned kinds[] = {0, 1, 2};

    int bad = 0;
    unsigned label = 0;
    for (unsigned k = 0; k < 3; ++k) {
        for (unsigned seed = 0; seed < basisCount; ++seed) {
            for (unsigned p = 0;
                 p < sizeof(kParams) / sizeof(kParams[0]); ++p) {
                g_node.Fill(0xcd);
                for (unsigned cell = 0; cell < 16; ++cell) {
                    g_node.Seed(cell * 4,
                                kBasis[(seed + cell * 5) % basisCount]);
                }
                g_node.SeedWord(0x60, kinds[k]);

                ::nfs::diff::ResetCoprocessor();
                const long double theirs =
                    original(g_node.Theirs(), kParams[p]);
                ::nfs::diff::ResetCoprocessor();
                const long double mine = ours(g_node.Ours(), kParams[p]);
                bad += CompareWideOne(what, label++, mine, theirs);
                bad += g_node.Compare(what);
            }
        }
    }
    return bad;
}

// Keep parameter transport raw; the generated test calls must also be checked
// for integer argument copies before interpreting signaling-NaN results.
const unsigned kSplineParameterWords[] = {
    0x00000000u, 0x80000000u, 0x00000001u, 0x00800000u,
    0x3dcccccdu, 0x3eaaaaabu, 0x3f000000u, 0x3f7fffffu,
    0x3f800000u, 0x3f800001u, 0xbf800000u, 0x40000000u,
    0x7f800000u, 0xff800000u, 0x7fc12345u, 0x7f812345u,
};
const unsigned kSplineParameterCount =
    sizeof(kSplineParameterWords) / sizeof(kSplineParameterWords[0]);

void SeedSplineBoundary(unsigned fixture, unsigned kind) {
    // Zero derivatives exercise the cap; fractional and small control matrices
    // exercise polynomial rounding and the small-denominator branch.
    const float matrices[3][16] = {
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0.1f, -0.3f, 0.7f, 0, 1.0f / 3.0f, 0.5f, -0.25f, 0,
         -1.0f, 2.0f, 0.35f, 0, 3.3f, -7.7f, 1.25f, 1},
        {1e-8f, -3e-8f, 7e-8f, 0, 2e-8f, 5e-8f, -4e-8f, 0,
         -1e-8f, 2e-8f, 3e-8f, 0, 0.1f, -0.3f, 0.7f, 1},
    };
    g_node.Fill(0xcd);
    for (unsigned cell = 0; cell < 16; ++cell) {
        g_node.Seed(cell * 4, matrices[fixture][cell]);
    }
    g_node.SeedWord(0x60, kind);
}

int CurvatureBoundaryCase(const char* what, unsigned address,
                         long double (NFS_THISCALL* ours)(void*, float)) {
    using Fn = long double NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(address);
    int bad = 0;
    unsigned label = 10000;
    for (unsigned kind = 0; kind < 3; ++kind) {
        for (unsigned fixture = 0; fixture < 3; ++fixture) {
            for (unsigned p = 0; p < kSplineParameterCount; ++p) {
                SeedSplineBoundary(fixture, kind);
                volatile unsigned parameter = kSplineParameterWords[p];
                ::nfs::diff::ResetCoprocessor();
                const long double theirs = original(
                    g_node.Theirs(), __builtin_bit_cast(float, parameter));
                ::nfs::diff::ResetCoprocessor();
                const long double mine = ours(
                    g_node.Ours(), __builtin_bit_cast(float, parameter));
                bad += CompareWideOne(what, label++, mine, theirs);
                bad += g_node.Compare(what);
            }
        }
    }
    return bad;
}

int SplineVectorBoundaryCase(const char* what, unsigned address,
                            void (NFS_THISCALL* ours)(void*, float, float*)) {
    using Fn = void NFS_THISCALL(void*, float, float*);
    Fn* const original = nfs::OriginalAt<Fn>(address);
    // Buffered matrix multiplication finishes before output writes. These
    // overlaps touch only matrix rows, leaving the subsequent kind read intact.
    const unsigned outputOffsets[] = {0x80, 0x00, 0x30};
    int bad = 0;
    for (unsigned kind = 0; kind < 3; ++kind) {
        for (unsigned fixture = 0; fixture < 3; ++fixture) {
            for (unsigned p = 0; p < kSplineParameterCount; ++p) {
                for (unsigned offset : outputOffsets) {
                    SeedSplineBoundary(fixture, kind);
                    auto* theirsBase = static_cast<unsigned char*>(g_node.Theirs());
                    auto* oursBase = static_cast<unsigned char*>(g_node.Ours());
                    volatile unsigned parameter = kSplineParameterWords[p];
                    ::nfs::diff::ResetCoprocessor();
                    original(theirsBase, __builtin_bit_cast(float, parameter),
                             reinterpret_cast<float*>(theirsBase + offset));
                    ::nfs::diff::ResetCoprocessor();
                    ours(oursBase, __builtin_bit_cast(float, parameter),
                         reinterpret_cast<float*>(oursBase + offset));
                    // Compare all four stored words and the entire arena guards.
                    bad += g_node.Compare(what);
                }
            }
        }
    }
    return bad;
}

int Spline5d0c70Case() {
    return SplineVectorBoundaryCase("USpline_EvaluateSpline", 0x005d0c70,
                                    &nfs::memory::USpline_EvaluateSpline);
}

int Tangent5d2d30Case() {
    return SplineVectorBoundaryCase("USpline_EvaluateTangent", 0x005d2d30,
                                    &nfs::memory::USpline_EvaluateTangent);
}

int Curvature5d2d50Case() {
    return CurvatureCase("Curvature_5d2d50", 0x005d2d50,
                         &nfs::attrib::Curvature_5d2d50) +
           CurvatureBoundaryCase("Curvature_5d2d50", 0x005d2d50,
                                  &nfs::attrib::Curvature_5d2d50);
}

int CurvatureXZ5d2e60Case() {
    return CurvatureCase("USpline_EvaluateCurvatureXZ", 0x005d2e60,
                         &nfs::attrib::USpline_EvaluateCurvatureXZ) +
           CurvatureBoundaryCase("USpline_EvaluateCurvatureXZ", 0x005d2e60,
                                  &nfs::attrib::USpline_EvaluateCurvatureXZ);
}

}  // namespace

NFS_DIFF_CASE(0x005d0c70, "USpline_EvaluateSpline", Spline5d0c70Case);
NFS_DIFF_CASE(0x005d2d30, "USpline_EvaluateTangent", Tangent5d2d30Case);
NFS_DIFF_CASE(0x005d2d50, "Curvature_5d2d50", Curvature5d2d50Case);
NFS_DIFF_CASE(0x005d2e60, "USpline_EvaluateCurvatureXZ", CurvatureXZ5d2e60Case);
NFS_DIFF_CASE(0x0046b980, "NearestTurn", NearestTurnCase);
NFS_DIFF_CASE(0x0046e530, "TableStepAt", TableStepAtCase);
NFS_DIFF_CASE(0x0046edb0, "RampOfTurn", RampOfTurnCase);
NFS_DIFF_CASE(0x006b8950, "ComplementOfField", ComplementOfFieldCase);
NFS_DIFF_CASE(0x004b06d0, "SegmentParameter", SegmentParameterCase);
NFS_DIFF_CASE(0x005db4d0, "ClampedPackedFraction", ClampedPackedFractionCase);
NFS_DIFF_CASE(0x00700db0, "AverageAndClamp", AverageAndClampCase);
