// Разбор 0x0066C610 -- скорость, которую показал бы спидометр при заданных
// оборотах.
//
// Функция считает и ничего не трогает: три её аргумента -- обёртки, у которых
// по +0x8 лежит запись атрибутов, а сами записи стенд кладёт своими. Наружу
// она уходит дважды, и оба раза в то, что уже подменено у нас, -- в
// Attrib_ArrayGetCount (`movzx eax,WORD PTR [ecx+2]; ret`) и в
// Attrib_DefaultValuePtr (`mov eax,0x9205e0; ret`). Обе живут внутри образа,
// обе читают только то, что им дали, поэтому обе стороны зовут одно и то же.
//
// Ответ снимается во всю ширину регистра: у оригинала он не одной ширины --
// путь с ограничителем отдаёт широкое произведение прямо с регистрового
// стека, путь без ограничителя перечитывает округлённые четыре байта из
// кадра. Сравнение по `float` округлило бы нашу сторону так же, как её
// округлил GCC, и молчало бы ровно там, где вопрос и стои́т.
//
// Набора особых значений здесь мало по построению. Через тело идут четыре
// деления и одиннадцать умножений, и всё, что проверяют степени двойки, --
// ветвление; округление посреди цепочки слышно только на неудобных числах,
// поэтому ниже стои́т решётка десятичных долей и отдельно пара «красная зона
// почти равна холостым», которая выносит младший бит наверх.

#include "twin.h"

namespace nfs::attrib {
long double Physics_Info_Speedometer(void* transmission, void* engine, void* tires,
                               float rpm, unsigned gear);
}  // namespace nfs::attrib

namespace {

using ::nfs::diff::CompareWideOne;
using ::nfs::diff::kInf;
using ::nfs::diff::kNaN;
using ::nfs::diff::kNegInf;
using ::nfs::diff::kNegZero;
using ::nfs::diff::kQuietValueCount;
using ::nfs::diff::kQuietValues;

using SpeedometerFn = long double(void*, void*, void*, float, unsigned);

// Всё, чем можно двигать. Записи собираются из этого набора заново перед
// каждым вызовом -- обе стороны обязаны увидеть одни и те же байты, а не одну
// и ту же историю.
struct Inputs {
    float    gear_ratio;
    float    final_drive;
    float    red_line;
    float    idle;
    float    rpm;
    float    aspect_front;
    float    aspect_rear;
    float    width_front;
    float    width_rear;
    float    rim_front;
    float    rim_rear;
    float    limiter;
    unsigned gear;
    unsigned gear_count;
    unsigned limiter_count;
};

// Одна связка: три обёртки и три записи. Смещения все из дизассемблера --
// передаточное число берётся элементом массива по +0x0 записи коробки, главная
// пара лежит по +0x80 там же; красная зона и холостые -- +0x58 и +0x5C записи
// двигателя, ограничитель -- первый элемент массива по +0x2C той же записи;
// профиль, ширина и посадочный диаметр покрышки -- пары по +0x28, +0x40 и
// +0x30, младший индекс передний.
struct Rig {
    unsigned char transmission_record[0x100];
    unsigned char engine_record[0x100];
    unsigned char tire_record[0x100];
    void*         transmission[4];
    void*         engine[4];
    void*         tires[4];
};

void Put(unsigned char* record, unsigned offset, float value) {
    memcpy(record + offset, &value, sizeof value);
}

void Build(Rig& rig, const Inputs& in) {
    memset(&rig, 0, sizeof rig);

    // Массив передаточных: заголовок по +0x0, число -- полуслово по +0x2,
    // элементы с +0x8. Кладём все восемь одинаковыми, кроме запрошенного, --
    // так видно, что читается именно запрошенный.
    rig.transmission_record[2] = static_cast<unsigned char>(in.gear_count);
    for (unsigned i = 0; i < 8; ++i) {
        Put(rig.transmission_record, 0x08u + i * 4u, -3.0f);
    }
    if (in.gear < 8) {
        Put(rig.transmission_record, 0x08u + in.gear * 4u, in.gear_ratio);
    }
    Put(rig.transmission_record, 0x80u, in.final_drive);

    Put(rig.engine_record, 0x58u, in.red_line);
    Put(rig.engine_record, 0x5cu, in.idle);
    rig.engine_record[0x2eu] = static_cast<unsigned char>(in.limiter_count);
    Put(rig.engine_record, 0x34u, in.limiter);
    Put(rig.engine_record, 0x38u, -1.0f);

    Put(rig.tire_record, 0x28u, in.aspect_front);
    Put(rig.tire_record, 0x2cu, in.aspect_rear);
    Put(rig.tire_record, 0x40u, in.width_front);
    Put(rig.tire_record, 0x44u, in.width_rear);
    Put(rig.tire_record, 0x30u, in.rim_front);
    Put(rig.tire_record, 0x34u, in.rim_rear);

    rig.transmission[2] = rig.transmission_record;
    rig.engine[2] = rig.engine_record;
    rig.tires[2] = rig.tire_record;
}

int RunOne(const char* what, unsigned index, const Inputs& in) {
    SpeedometerFn* const original = reinterpret_cast<SpeedometerFn*>(0x0066c610);

    Rig mine;
    Build(mine, in);
    const long double ours = ::nfs::attrib::Physics_Info_Speedometer(
        mine.transmission, mine.engine, mine.tires, in.rpm, in.gear);

    Rig theirs_rig;
    Build(theirs_rig, in);
    const long double theirs =
        original(theirs_rig.transmission, theirs_rig.engine, theirs_rig.tires,
                 in.rpm, in.gear);

    return CompareWideOne(what, index, ours, theirs);
}

// Обычная машина: третья передача, четыре тысячи оборотов, ограничитель на сто
// шестьдесят миль в час. От неё отходят все прогоны ниже.
Inputs Base() {
    Inputs in;
    in.gear_ratio = 1.68f;
    in.final_drive = 3.42f;
    in.red_line = 7000.0f;
    in.idle = 800.0f;
    in.rpm = 4000.0f;
    in.aspect_front = 55.0f;
    in.aspect_rear = 50.0f;
    in.width_front = 225.0f;
    in.width_rear = 245.0f;
    in.rim_front = 17.0f;
    in.rim_rear = 18.0f;
    in.limiter = 160.0f;
    in.gear = 3;
    in.gear_count = 8;
    in.limiter_count = 2;
    return in;
}

int SpeedometerCase() {
    int bad = 0;
    unsigned label = 0;

    // Именованные положения. Каждое ставит вопрос, которого решётка не задаёт:
    // куда уходит не-число на каждой из четырёх развилок, что делает задняя
    // передача с отрицательным числом, и обе ветви ограничителя.
    {
        struct Named {
            const char* what;
            Inputs      in;
        };
        Named named[24];
        unsigned count = 0;

        named[count].what = "обычная"; named[count].in = Base(); ++count;

        // Задняя: передаточное отрицательно, и модуль берётся `fchs`.
        named[count].what = "задняя";
        named[count].in = Base();
        named[count].in.gear_ratio = -2.9f;
        named[count].in.gear = 0;
        ++count;

        // Нейтраль: передаточное ноль, деления не будет.
        named[count].what = "нейтраль";
        named[count].in = Base();
        named[count].in.gear_ratio = 0.0f;
        ++count;

        named[count].what = "минус ноль";
        named[count].in = Base();
        named[count].in.gear_ratio = kNegZero;
        ++count;

        // Передача за концом массива: читается ноль из образа.
        named[count].what = "передача за концом";
        named[count].in = Base();
        named[count].in.gear = 6;
        named[count].in.gear_count = 4;
        ++count;

        // Пустой массив передач.
        named[count].what = "передач нет";
        named[count].in = Base();
        named[count].in.gear_count = 0;
        named[count].in.gear = 0;
        ++count;

        // Красная зона ниже холостых: диапазон отрицателен.
        named[count].what = "зона ниже холостых";
        named[count].in = Base();
        named[count].in.red_line = 700.0f;
        ++count;

        // Ровно равны: диапазон ноль.
        named[count].what = "зона равна холостым";
        named[count].in = Base();
        named[count].in.red_line = 800.0f;
        ++count;

        // Почти равны: диапазон -- разность двух близких чисел, и его
        // округление до float слышно на ответе.
        named[count].what = "зона почти равна холостым";
        named[count].in = Base();
        named[count].in.red_line = 800.0001f;
        ++count;

        named[count].what = "не-число в передаточном";
        named[count].in = Base();
        named[count].in.gear_ratio = kNaN;
        ++count;

        named[count].what = "не-число в главной паре";
        named[count].in = Base();
        named[count].in.final_drive = kNaN;
        ++count;

        named[count].what = "не-число в красной зоне";
        named[count].in = Base();
        named[count].in.red_line = kNaN;
        ++count;

        named[count].what = "не-число в оборотах";
        named[count].in = Base();
        named[count].in.rpm = kNaN;
        ++count;

        named[count].what = "не-число в ограничителе";
        named[count].in = Base();
        named[count].in.limiter = kNaN;
        ++count;

        named[count].what = "ограничитель ноль";
        named[count].in = Base();
        named[count].in.limiter = 0.0f;
        ++count;

        named[count].what = "ограничитель отрицателен";
        named[count].in = Base();
        named[count].in.limiter = -5.0f;
        ++count;

        named[count].what = "ограничителя нет";
        named[count].in = Base();
        named[count].in.limiter_count = 0;
        ++count;

        // Ограничитель ровно на посчитанной скорости: обе стороны сравнения
        // сходятся, и выбор идёт по «равно», которое маска 0x5 уводит к
        // ограничителю.
        named[count].what = "ограничитель ниже скорости";
        named[count].in = Base();
        named[count].in.limiter = 1.0f;
        ++count;

        named[count].what = "ограничитель выше скорости";
        named[count].in = Base();
        named[count].in.limiter = 4000.0f;
        ++count;

        named[count].what = "обороты ниже холостых";
        named[count].in = Base();
        named[count].in.rpm = 100.0f;
        ++count;

        named[count].what = "бесконечные обороты";
        named[count].in = Base();
        named[count].in.rpm = kInf;
        ++count;

        named[count].what = "минус бесконечность в главной паре";
        named[count].in = Base();
        named[count].in.final_drive = kNegInf;
        ++count;

        // Колесо нулевого радиуса: скорость ноль при работающих делениях.
        named[count].what = "колесо нулевое";
        named[count].in = Base();
        named[count].in.aspect_front = 0.0f;
        named[count].in.aspect_rear = 0.0f;
        named[count].in.rim_front = 0.0f;
        named[count].in.rim_rear = 0.0f;
        ++count;

        // Доли, на которых слышно каждое из трёх округлений покрышки.
        named[count].what = "доли в покрышке";
        named[count].in = Base();
        named[count].in.aspect_front = 55.3f;
        named[count].in.aspect_rear = 50.7f;
        named[count].in.width_front = 225.1f;
        named[count].in.width_rear = 245.35f;
        named[count].in.rim_front = 17.3f;
        named[count].in.rim_rear = 18.7f;
        ++count;

        for (unsigned i = 0; i < count; ++i) {
            bad += RunOne(named[i].what, label++, named[i].in);
        }
    }

    // Особые значения по одному в каждое поле, какое их принимает. Сигнальный
    // NaN сюда не идёт: через тело он проходит один, но у ответа с
    // ограничителем в одном выражении оказываются два не-числа, и правило
    // выбора у x87 своё.
    {
        for (unsigned v = 0; v < kQuietValueCount; ++v) {
            const float value = kQuietValues[v];

            Inputs in = Base();
            in.gear_ratio = value;
            bad += RunOne("особые: передаточное", label++, in);

            in = Base();
            in.final_drive = value;
            bad += RunOne("особые: главная пара", label++, in);

            in = Base();
            in.red_line = value;
            bad += RunOne("особые: красная зона", label++, in);

            in = Base();
            in.idle = value;
            bad += RunOne("особые: холостые", label++, in);

            in = Base();
            in.rpm = value;
            bad += RunOne("особые: обороты", label++, in);

            in = Base();
            in.aspect_rear = value;
            bad += RunOne("особые: профиль", label++, in);

            in = Base();
            in.width_rear = value;
            bad += RunOne("особые: ширина", label++, in);

            in = Base();
            in.rim_rear = value;
            bad += RunOne("особые: посадочный", label++, in);

            in = Base();
            in.limiter = value;
            bad += RunOne("особые: ограничитель", label++, in);
        }
    }

    // Решётка неудобных чисел. Округление посреди цепочки на степенях двойки
    // не слышно по построению, и без этой части разбор отвечал бы не на тот
    // вопрос.
    {
        const float grid[] = {
            0.1f,   0.3f,     0.7f,    0.35f,   1.1f,     2.7f,
            3.42f,  4.11f,    13.7f,   0.0001f, 1234.5f,  0.9999f,
            1e-20f, 1e20f,    -0.35f,  -13.7f,
        };
        const unsigned grid_count = sizeof(grid) / sizeof(grid[0]);

        for (unsigned g = 0; g < grid_count; ++g) {
            const float value = grid[g];

            Inputs in = Base();
            in.gear_ratio = value;
            bad += RunOne("доли: передаточное", label++, in);

            in = Base();
            in.final_drive = value;
            bad += RunOne("доли: главная пара", label++, in);

            in = Base();
            in.rpm = value * 1000.0f;
            bad += RunOne("доли: обороты", label++, in);

            in = Base();
            in.idle = value * 100.0f;
            bad += RunOne("доли: холостые", label++, in);

            in = Base();
            in.red_line = value * 1000.0f;
            bad += RunOne("доли: красная зона", label++, in);

            in = Base();
            in.aspect_front = value * 10.0f;
            in.aspect_rear = value * 11.0f;
            bad += RunOne("доли: профиль", label++, in);

            in = Base();
            in.width_front = value * 100.0f;
            in.width_rear = value * 111.0f;
            bad += RunOne("доли: ширина", label++, in);

            in = Base();
            in.rim_front = value * 3.0f;
            in.rim_rear = value * 3.7f;
            bad += RunOne("доли: посадочный", label++, in);

            // Ограничитель рядом с посчитанной скоростью: пара сравнивается
            // широким против округлённого, и решает младший бит.
            in = Base();
            in.limiter = value * 20.0f;
            bad += RunOne("доли: ограничитель", label++, in);
        }
    }

    // Красная зона, подведённая вплотную к холостым: диапазон -- разность
    // близких чисел, которую оригинал округляет до float, а делит на неё
    // широкое. Здесь округление и слышно.
    {
        const float steps[] = {
            0.5f, 0.25f, 0.125f, 0.1f, 0.03f, 0.007f, 1e-4f, 1e-6f,
        };
        const unsigned step_count = sizeof(steps) / sizeof(steps[0]);
        for (unsigned s = 0; s < step_count; ++s) {
            Inputs in = Base();
            in.idle = 6543.21f;
            in.red_line = 6543.21f + steps[s];
            in.rpm = 6543.21f + steps[s] * 0.5f;
            bad += RunOne("узкий диапазон", label++, in);
        }
    }

    // Каждая передача массива по очереди, включая ту, что за его концом.
    {
        for (unsigned gear = 0; gear < 10; ++gear) {
            Inputs in = Base();
            in.gear = gear;
            in.gear_count = 6;
            in.gear_ratio = 4.1f - static_cast<float>(gear) * 0.37f;
            bad += RunOne("передача", label++, in);
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0066c610, "Speedometer", SpeedometerCase);
