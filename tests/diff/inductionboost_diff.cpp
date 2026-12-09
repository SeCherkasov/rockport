// Разбор 0x0066BCC0 -- наддув.
//
// Функция считает и никуда не уходит: читает две записи атрибутов, зовёт точку
// включения 0x0066BC60 (наша, math/fields.cpp -- у неё свой разбор в этом же
// стенде) и зажим 0x00401AE0 (наш, math/copymatrix4x4.cpp), и кладёт ответ на
// стек сопроцессора. Внешнего состояния у них нет вовсе, поэтому стенд покрывает их
// целиком, а не одну ветвь.
//
// Ветвей у 0x0066BCC0 семь, и решётка сама по себе через них не проведёт:
// «оба конца не больше нуля» отсекает всё тело, «обороты ниже точки включения»
// уводит в разрежение, а «разрежение не отрицательно» отсекает и его. Поэтому
// ниже сперва идут именованные положения -- по одному на каждую развилку и на
// каждый вход не-числа, -- и только потом решётки.
//
// Округлений внутри пять, и слышны они только на неудобных числах: доли,
// близкие пары и значения, у которых разность выносит младший бит наверх. К
// ним добавлена отдельная решётка «обороты у самой точки включения»: там
// округление точки решает, в какую из двух ветвей уйдёт вызов.
//
// Ответ снимается во всю ширину регистра -- обе функции кончают арифметикой
// прямо в `ret`, -- а выходное слово сверяется отдельно, как float.

#include "twin.h"

namespace nfs::car {
long double InductionBoost_66bcc0(void* engine, void* induction, float rpm,
                                  float spool, void* tunings, float* pressure);
}  // namespace nfs::car

namespace {

using ::nfs::diff::CompareWideOne;
using ::nfs::diff::CompareWords;
using ::nfs::diff::kNaN;
using ::nfs::diff::kNegZero;
using ::nfs::diff::kQuietValueCount;
using ::nfs::diff::kQuietValues;

using BoostFn = long double(void*, void*, float, float, void*, float*);

struct Inputs {
    float spool_point;   // +0x0C записи наддува
    float low_boost;     // +0x00
    float high_boost;    // +0x18
    float vacuum;        // +0x08
    float psi;           // +0x14
    float red_line;      // +0x58 записи двигателя
    float idle;          // +0x5C
    float tuning;        // +0x18 набора настроек
    float rpm;           // третий аргумент
    float spool;         // четвёртый
    bool  with_tunings;
    bool  with_pressure;
};

struct Rig {
    unsigned char engine_record[0x80];
    unsigned char induction_record[0x40];
    unsigned char tunings[0x40];
    void*         engine[4];
    void*         induction[4];
};

void Put(unsigned char* record, unsigned offset, float value) {
    memcpy(record + offset, &value, sizeof value);
}

void Build(Rig& rig, const Inputs& in) {
    memset(&rig, 0, sizeof rig);

    Put(rig.engine_record, 0x58u, in.red_line);
    Put(rig.engine_record, 0x5cu, in.idle);

    Put(rig.induction_record, 0x00u, in.low_boost);
    Put(rig.induction_record, 0x08u, in.vacuum);
    Put(rig.induction_record, 0x0cu, in.spool_point);
    Put(rig.induction_record, 0x14u, in.psi);
    Put(rig.induction_record, 0x18u, in.high_boost);

    Put(rig.tunings, 0x18u, in.tuning);

    rig.engine[2] = rig.engine_record;
    rig.induction[2] = rig.induction_record;
}

int RunBoost(const char* what, unsigned index, const Inputs& in) {
    BoostFn* const original = reinterpret_cast<BoostFn*>(0x0066bcc0);

    // Выходное слово заливается разным мусором с обеих сторон: путь, который
    // его не пишет вовсе, обязан быть виден как расхождение, а не совпасть по
    // случайности.
    float our_pressure = 0.0f;
    float their_pressure = 0.0f;
    const unsigned fill = 0xdeadbeefu;
    memcpy(&our_pressure, &fill, sizeof fill);
    memcpy(&their_pressure, &fill, sizeof fill);

    Rig mine;
    Build(mine, in);
    const long double ours = ::nfs::car::InductionBoost_66bcc0(
        mine.engine, mine.induction, in.rpm, in.spool,
        in.with_tunings ? mine.tunings : nullptr,
        in.with_pressure ? &our_pressure : nullptr);

    Rig theirs_rig;
    Build(theirs_rig, in);
    const long double theirs =
        original(theirs_rig.engine, theirs_rig.induction, in.rpm, in.spool,
                 in.with_tunings ? theirs_rig.tunings : nullptr,
                 in.with_pressure ? &their_pressure : nullptr);

    int bad = CompareWideOne(what, index, ours, theirs);

    char label[96];
    snprintf(label, sizeof label, "%s[%u].psi", what, index);
    bad += CompareWords(label, &our_pressure, &their_pressure,
                        sizeof our_pressure);
    return bad;
}

// Обычный наддув: включается на трети диапазона, полтора бара сверху и треть
// снизу, слабое разрежение под точкой включения.
Inputs Base() {
    Inputs in;
    in.spool_point = 0.35f;
    in.low_boost = 0.3f;
    in.high_boost = 1.5f;
    in.vacuum = -0.2f;
    in.psi = 14.7f;
    in.red_line = 7000.0f;
    in.idle = 800.0f;
    in.tuning = 0.0f;
    in.rpm = 4000.0f;
    in.spool = 0.7f;
    in.with_tunings = false;
    in.with_pressure = true;
    return in;
}

int InductionBoostCase() {
    int bad = 0;
    unsigned label = 0;

    bad += RunBoost("обычный", label++, Base());

    {
        Inputs in = Base(); in.with_pressure = false;
        bad += RunBoost("без давления", label++, in);
    }
    {
        // Оба конца не больше нуля: тело обходится целиком, ответ -- зажатый
        // четвёртый аргумент на нуле.
        Inputs in = Base(); in.high_boost = 0.0f; in.low_boost = 0.0f;
        bad += RunBoost("концов нет", label++, in);
    }
    {
        Inputs in = Base(); in.high_boost = -1.0f; in.low_boost = -1.0f;
        bad += RunBoost("концы отрицательны", label++, in);
    }
    {
        // Только нижний конец положителен.
        Inputs in = Base(); in.high_boost = 0.0f;
        bad += RunBoost("только нижний", label++, in);
    }
    {
        Inputs in = Base(); in.low_boost = 0.0f;
        bad += RunBoost("только верхний", label++, in);
    }
    {
        // Не-число в концах: `test ah,0x41` уводит его вместе с нулём.
        Inputs in = Base(); in.high_boost = kNaN; in.low_boost = kNaN;
        bad += RunBoost("концы не-число", label++, in);
    }
    {
        Inputs in = Base(); in.high_boost = kNaN;
        bad += RunBoost("верхний не-число", label++, in);
    }
    {
        // Обороты ниже точки включения и разрежение отрицательно: вторая ветвь
        // целиком, с отрицанием выходного слова.
        Inputs in = Base(); in.rpm = 1200.0f;
        bad += RunBoost("разрежение", label++, in);
    }
    {
        Inputs in = Base(); in.rpm = 1200.0f; in.vacuum = 0.0f;
        bad += RunBoost("разрежения нет", label++, in);
    }
    {
        Inputs in = Base(); in.rpm = 1200.0f; in.vacuum = kNegZero;
        bad += RunBoost("разрежение минус ноль", label++, in);
    }
    {
        Inputs in = Base(); in.rpm = 1200.0f; in.vacuum = kNaN;
        bad += RunBoost("разрежение не-число", label++, in);
    }
    {
        Inputs in = Base(); in.rpm = 1200.0f; in.vacuum = 0.5f;
        bad += RunBoost("разрежение положительно", label++, in);
    }
    {
        // Не-число в оборотах: `test ah,0x1; jne` уводит его во вторую ветвь.
        Inputs in = Base(); in.rpm = kNaN;
        bad += RunBoost("обороты не-число", label++, in);
    }
    {
        // Четвёртый аргумент за единицей, ниже нуля и не-число: три исхода
        // зажима, и не-число уходит в единицу.
        Inputs in = Base(); in.spool = 1.5f;
        bad += RunBoost("зажим сверху", label++, in);
        in = Base(); in.spool = 1.0f;
        bad += RunBoost("зажим ровно единица", label++, in);
        in = Base(); in.spool = -0.5f;
        bad += RunBoost("зажим снизу", label++, in);
        in = Base(); in.spool = kNegZero;
        bad += RunBoost("зажим минус ноль", label++, in);
        in = Base(); in.spool = kNaN;
        bad += RunBoost("зажим не-число", label++, in);
    }
    {
        // Настройка режет нижний конец и поднимает верхний; при достаточно
        // большой отрицательной она уводит нижний под ноль уже после сторожа.
        Inputs in = Base(); in.with_tunings = true; in.tuning = 0.8f;
        bad += RunBoost("настройка вверх", label++, in);
        in = Base(); in.with_tunings = true; in.tuning = -0.8f;
        bad += RunBoost("настройка вниз", label++, in);
        in = Base(); in.with_tunings = true; in.tuning = -8.0f;
        bad += RunBoost("настройка переворачивает", label++, in);
        in = Base(); in.with_tunings = true; in.tuning = kNaN;
        bad += RunBoost("настройка не-число", label++, in);
    }
    {
        // Верхний конец ниже нижнего: наибольший из двух выбирается сравнением
        // `test ah,0x41; jne`, и не-число там достаётся нижнему.
        Inputs in = Base(); in.high_boost = 0.2f; in.low_boost = 1.4f;
        bad += RunBoost("верхний ниже нижнего", label++, in);
    }
    {
        Inputs in = Base(); in.red_line = 800.0f;
        bad += RunBoost("зона равна холостым", label++, in);
        in = Base(); in.red_line = 800.0001f;
        bad += RunBoost("зона почти равна холостым", label++, in);
        in = Base(); in.red_line = 700.0f;
        bad += RunBoost("зона ниже холостых", label++, in);
    }

    // Особые значения по каждому входу порознь, в обеих ветвях.
    for (unsigned v = 0; v < kQuietValueCount; ++v) {
        static const float where[2] = {4000.0f, 1200.0f};
        for (unsigned b = 0; b < 2; ++b) {
            Inputs in = Base(); in.rpm = where[b]; in.with_tunings = true;
            in.high_boost = kQuietValues[v];
            bad += RunBoost("особое: верхний", label++, in);

            in = Base(); in.rpm = where[b]; in.with_tunings = true;
            in.low_boost = kQuietValues[v];
            bad += RunBoost("особое: нижний", label++, in);

            in = Base(); in.rpm = where[b];
            in.vacuum = kQuietValues[v];
            bad += RunBoost("особое: разрежение", label++, in);

            in = Base(); in.rpm = where[b];
            in.psi = kQuietValues[v];
            bad += RunBoost("особое: давление", label++, in);

            in = Base(); in.rpm = where[b];
            in.spool_point = kQuietValues[v];
            bad += RunBoost("особое: точка", label++, in);

            in = Base(); in.rpm = where[b];
            in.spool = kQuietValues[v];
            bad += RunBoost("особое: зажим", label++, in);

            in = Base();
            in.rpm = kQuietValues[v];
            bad += RunBoost("особое: обороты", label++, in);
        }
    }

    // Решётка долей по шести полям сразу: пять округлений внутри слышны только
    // здесь.
    {
        static const float steps[16] = {
            0.1f,   0.3f,   0.7f,   0.35f, 0.07f,  0.13f,  0.29f,  0.61f,
            0.83f,  0.97f,  0.011f, 0.999f, 0.4444f, 0.5555f, 0.6666f, 0.8888f};
        for (unsigned s = 0; s < 16; ++s) {
            Inputs in = Base();
            in.with_tunings = true;
            in.spool_point = steps[s];
            in.low_boost = steps[15 - s];
            in.high_boost = steps[(s + 5) % 16] * 3.0f;
            in.vacuum = -steps[(s + 9) % 16];
            in.psi = steps[(s + 3) % 16] * 21.0f;
            in.tuning = steps[(s + 7) % 16] - 0.5f;
            in.spool = steps[(s + 11) % 16];
            in.idle = 812.34f;
            in.red_line = 6987.65f;
            in.rpm = 812.34f + (6987.65f - 812.34f) * steps[s];
            bad += RunBoost("доли", label++, in);
        }
    }

    // Обороты у самой точки включения: округление точки решает, какая из двух
    // ветвей достанется вызову, и пары ниже стоя́т по обе стороны от неё.
    {
        static const float nudge[7] = {-1.0f,   -0.001f, -0.0f, 0.0f,
                                       0.0001f, 0.001f,  1.0f};
        for (unsigned n = 0; n < 7; ++n) {
            Inputs in = Base();
            in.idle = 812.34f;
            in.red_line = 6987.65f;
            in.spool_point = 0.35f;
            const float point = 812.34f + (6987.65f - 812.34f) * 0.35f;
            in.rpm = point + nudge[n];
            bad += RunBoost("у точки включения", label++, in);
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0066bcc0, "InductionBoost", InductionBoostCase);
