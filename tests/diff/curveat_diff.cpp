// Разбор 0x00672FE0 -- чтение кривой атрибута в точке.
//
// Функция считает и ничего своего не трогает: единственный её аргумент-объект
// -- обёртка, у которой по +0x8 лежит запись, и запись стенд кладёт свою.
// Наружу она уходит в три места, и все три живут внутри образа и читают только
// то, что им дали: Attrib_ArrayGetCount (`movzx eax,WORD PTR [ecx+2]; ret`),
// Attrib_DefaultValuePtr (`mov eax,0x9205e0; ret`) и _ftol.
//
// Ответ снимается во всю ширину: у оригинала он приходит с регистрового стека
// на трёх путях из четырёх, и сравнение по `float` округлило бы нашу сторону
// ровно так же, как её округлил бы GCC.
//
// Особые значения проверяют четыре развилки -- два зажима, пустую таблицу и
// выход индекса за её конец. Округление посреди цепочки они не проверяют
// вовсе, поэтому ниже стои́т решётка десятичных долей: у оригинала округляются
// только зажатый вход и дробная часть, а отношение, положение по таблице и
// сама смесь остаются широкими.
//
// Отрицательный индекс проверяется отдельно и нарочно. _ftol отвечает знаковым
// числом, а обе поправки `fadd DWORD PTR ds:0x891214` говорят, что дальше оно
// беззнаковое: правый конец диапазона левее левого даёт отрицательное
// положение, а оно -- индекс за концом любой таблицы.

#include "twin.h"

namespace nfs::attrib {
long double Physics_Info_Torque(void* holder, float at);
}  // namespace nfs::attrib

namespace {

using ::nfs::diff::CompareWideOne;
using ::nfs::diff::kInf;
using ::nfs::diff::kNaN;
using ::nfs::diff::kNegInf;
using ::nfs::diff::kNegZero;
using ::nfs::diff::kQuietValueCount;
using ::nfs::diff::kQuietValues;

using SampleFn = long double(void*, float);

const unsigned kMaxSamples = 12;

struct Inputs {
    float    at;
    float    upper;      // +0x58 записи
    float    lower;      // +0x5C
    float    right;      // +0x54
    unsigned count;
    float    sample[kMaxSamples];
};

struct Rig {
    unsigned char record[0x80];
    void*         holder[4];
};

void Put(unsigned char* record, unsigned offset, float value) {
    memcpy(record + offset, &value, sizeof value);
}

void Build(Rig& rig, const Inputs& in) {
    memset(&rig, 0, sizeof rig);
    rig.record[2] = static_cast<unsigned char>(in.count);
    for (unsigned i = 0; i < kMaxSamples; ++i) {
        Put(rig.record, 0x08u + i * 4u, in.sample[i]);
    }
    Put(rig.record, 0x54u, in.right);
    Put(rig.record, 0x58u, in.upper);
    Put(rig.record, 0x5cu, in.lower);
    rig.holder[2] = rig.record;
}

int RunOne(const char* what, unsigned index, const Inputs& in) {
    SampleFn* const original = reinterpret_cast<SampleFn*>(0x00672fe0);

    Rig mine;
    Build(mine, in);
    const long double ours = ::nfs::attrib::Physics_Info_Torque(mine.holder, in.at);

    Rig theirs_rig;
    Build(theirs_rig, in);
    const long double theirs = original(theirs_rig.holder, in.at);

    return CompareWideOne(what, index, ours, theirs);
}

Inputs Base() {
    Inputs in;
    in.at = 0.5f;
    in.upper = 1.0f;
    in.lower = 0.0f;
    in.right = 1.0f;
    in.count = 5;
    const float table[kMaxSamples] = {
        0.0f, 0.35f, 0.7f, 1.3f, 2.1f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    };
    for (unsigned i = 0; i < kMaxSamples; ++i) {
        in.sample[i] = table[i];
    }
    return in;
}

int CurveAtCase() {
    int bad = 0;
    unsigned label = 0;

    {
        struct Named {
            const char* what;
            Inputs      in;
        };
        Named named[26];
        unsigned count = 0;

        named[count].what = "середина"; named[count].in = Base(); ++count;

        named[count].what = "таблицы нет";
        named[count].in = Base(); named[count].in.count = 0; ++count;

        named[count].what = "один отсчёт";
        named[count].in = Base(); named[count].in.count = 1; ++count;

        named[count].what = "два отсчёта";
        named[count].in = Base(); named[count].in.count = 2; ++count;

        named[count].what = "левый край";
        named[count].in = Base(); named[count].in.at = 0.0f; ++count;

        named[count].what = "правый край";
        named[count].in = Base(); named[count].in.at = 1.0f; ++count;

        named[count].what = "левее левого";
        named[count].in = Base(); named[count].in.at = -3.5f; ++count;

        named[count].what = "правее правого";
        named[count].in = Base(); named[count].in.at = 7.25f; ++count;

        named[count].what = "вход не-число";
        named[count].in = Base(); named[count].in.at = kNaN; ++count;

        named[count].what = "вход бесконечен";
        named[count].in = Base(); named[count].in.at = kInf; ++count;

        named[count].what = "вход минус бесконечен";
        named[count].in = Base(); named[count].in.at = kNegInf; ++count;

        named[count].what = "минус ноль на входе";
        named[count].in = Base(); named[count].in.at = kNegZero; ++count;

        // Верхняя граница ниже нижней: оба зажима спорят, и порядок решает.
        named[count].what = "границы перевёрнуты";
        named[count].in = Base();
        named[count].in.upper = 0.25f;
        named[count].in.lower = 0.75f;
        ++count;

        named[count].what = "верхняя граница не-число";
        named[count].in = Base(); named[count].in.upper = kNaN; ++count;

        named[count].what = "нижняя граница не-число";
        named[count].in = Base(); named[count].in.lower = kNaN; ++count;

        // Правый конец диапазона равен левому: деление на ноль.
        named[count].what = "диапазон нулевой";
        named[count].in = Base(); named[count].in.right = 0.0f; ++count;

        // Правый конец левее левого: положение отрицательно, а индекс после
        // _ftol читается беззнаковым -- это отсчёт за концом таблицы.
        named[count].what = "диапазон перевёрнут";
        named[count].in = Base();
        named[count].in.right = -1.0f;
        named[count].in.lower = 0.0f;
        named[count].in.upper = 1.0f;
        named[count].in.at = 0.5f;
        ++count;

        named[count].what = "правый конец не-число";
        named[count].in = Base(); named[count].in.right = kNaN; ++count;

        named[count].what = "правый конец бесконечен";
        named[count].in = Base(); named[count].in.right = kInf; ++count;

        // Ровно на узле: дробная часть ноль, и правый сосед не читается.
        named[count].what = "на узле";
        named[count].in = Base(); named[count].in.at = 0.25f; ++count;

        named[count].what = "на последнем узле";
        named[count].in = Base(); named[count].in.at = 0.9999999f; ++count;

        named[count].what = "не-число в отсчёте";
        named[count].in = Base(); named[count].in.sample[2] = kNaN; ++count;

        named[count].what = "бесконечность в отсчёте";
        named[count].in = Base(); named[count].in.sample[3] = kInf; ++count;

        // Таблица длиннее, чтобы индекс ходил дальше.
        named[count].what = "двенадцать отсчётов";
        named[count].in = Base();
        named[count].in.count = kMaxSamples;
        for (unsigned i = 0; i < kMaxSamples; ++i) {
            named[count].in.sample[i] = 0.1f * static_cast<float>(i * i) - 0.3f;
        }
        ++count;

        named[count].what = "диапазон широкий";
        named[count].in = Base();
        named[count].in.lower = -1000.0f;
        named[count].in.upper = 1000.0f;
        named[count].in.right = 1000.0f;
        named[count].in.at = 137.7f;
        ++count;

        named[count].what = "диапазон крошечный";
        named[count].in = Base();
        named[count].in.lower = 0.0f;
        named[count].in.upper = 1e-6f;
        named[count].in.right = 1e-6f;
        named[count].in.at = 3e-7f;
        ++count;

        for (unsigned i = 0; i < count; ++i) {
            bad += RunOne(named[i].what, label++, named[i].in);
        }
    }

    // Особые значения по одному в каждое поле, какое их принимает.
    for (unsigned v = 0; v < kQuietValueCount; ++v) {
        const float value = kQuietValues[v];

        Inputs in = Base();
        in.at = value;
        bad += RunOne("особые: вход", label++, in);

        in = Base();
        in.upper = value;
        bad += RunOne("особые: верхняя", label++, in);

        in = Base();
        in.lower = value;
        bad += RunOne("особые: нижняя", label++, in);

        in = Base();
        in.right = value;
        bad += RunOne("особые: правый конец", label++, in);

        in = Base();
        in.sample[1] = value;
        in.sample[2] = value;
        bad += RunOne("особые: отсчёты", label++, in);
    }

    // Решётка неудобных чисел: округлений у оригинала два, и оба слышны только
    // на них.
    {
        const float grid[] = {
            0.1f,  0.3f,   0.7f,    0.35f,   0.05f,  0.111f,
            0.9f,  0.4999f, 0.5001f, 0.6667f, 0.8333f, 0.03125f,
            0.123456f, 0.987654f, 0.2f, 0.6f,
        };
        const unsigned grid_count = sizeof(grid) / sizeof(grid[0]);

        for (unsigned g = 0; g < grid_count; ++g) {
            Inputs in = Base();
            in.at = grid[g];
            bad += RunOne("доли: вход", label++, in);

            in = Base();
            in.at = grid[g];
            in.count = kMaxSamples;
            for (unsigned i = 0; i < kMaxSamples; ++i) {
                in.sample[i] = 0.3f + 0.7f * static_cast<float>(i) * grid[g];
            }
            bad += RunOne("доли: вход и отсчёты", label++, in);

            in = Base();
            in.lower = -grid[g];
            in.right = grid[g] * 3.0f;
            in.upper = grid[g] * 3.0f;
            in.at = grid[g];
            bad += RunOne("доли: диапазон", label++, in);
        }
    }

    // Число отсчётов подряд: индекс, дробь и удержание правого соседа у конца.
    for (unsigned n = 2; n <= kMaxSamples; ++n) {
        for (unsigned k = 0; k <= 8; ++k) {
            Inputs in = Base();
            in.count = n;
            in.at = static_cast<float>(k) * 0.13f;
            for (unsigned i = 0; i < kMaxSamples; ++i) {
                in.sample[i] = static_cast<float>(i) * 0.37f - 1.1f;
            }
            bad += RunOne("длина таблицы", label++, in);
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00672fe0, "SampleCurveAt", CurveAtCase);
