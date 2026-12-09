#include "game/stl/algorithms/fillrecords.h"
#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "game/message/observers/subscription_storage.h"

// Разборы семнадцатой партии, блок 2: двадцать семь подмен, двадцать шесть
// различных тел.
//
// Как и в шестнадцатой партии, обе стороны работают по ОДНОМУ адресу: сперва
// наша реализация от исходного состояния буфера, снимок; потом Reseed и
// оригинал; потом CompareArena. Так сравниваются и содержимое, и ответ.
//
// Глобальные слова образа, которые подмены читают (0x0091CAE0, 0x0091CAE4,
// 0x0091CB10, 0x009885C8, 0x0091DFF8, 0x009885D0), разбор выставляет сам и
// возвращает как было.
//
// Чего разбор НЕ делает и почему:
//   0x006E9C60 и 0x006E8B60 не зовутся с ключом, которого нет в списке, и с
//     пустым списком: оригинал в обоих случаях пишет по нулю;
//   0x00650350 не зовётся с годным потоком HUFF -- за ним стоит настоящий
//     разжиматель Хаффмана, годного потока к нему не подобрать; арм зовётся с
//     заголовком, который его разжиматель отвергает по байту версии;
//   0x00653B10 не зовётся с кольцом, наложенным на поле суммы +8: раскладка
//     невозможная, а расхождение на ней было бы настоящим;
//   0x00592410 не ведётся дальше первого шага с нулевым напарником: оригинал
//     на втором круге читает по адресу 4.

namespace nfs::message {
// Ровно то же определение, что в leaves17.cpp: 0x80 байт по значению, ради
// которых у оригинала `ret 0x80`.
struct Payload_6211d0 {
    unsigned word[32];
};
}  // namespace nfs::message

namespace nfs::frontend {
bool Test_525b20(unsigned char allow);
void* NFS_THISCALL feDialogConfig_feDialogConfig(void* self);
unsigned char NFS_THISCALL Classify_56d750(const void* self);
unsigned NFS_STDCALL HashFor_56e010(unsigned code);
unsigned CodeFor_5768a0(int code);
unsigned MapCode_5769c0(unsigned code);
unsigned NFS_THISCALL Reserve_576c50(void* self, void* first, void* second);
void* NFS_THISCALL Reset_581c20(void* self);
void NFS_THISCALL Init_5890f0(void* self, unsigned char flag);
void* NFS_THISCALL Counterpart_592410(void* self, const void* key);
int NFS_THISCALL PopCount_5de330(const void* self);
}  // namespace nfs::frontend

namespace nfs::attrib {
void* NFS_THISCALL Resolve_5c8140(void* self);
}  // namespace nfs::attrib

namespace nfs::race {
void* NFS_THISCALL CopyTriple_5db5e0(void* self, void* out);
void NFS_THISCALL Advance_5e1780(void* self);
}  // namespace nfs::race

namespace nfs::lua {
void PopEntriesAbove_60b9d0(void* owner, void* mark);
}  // namespace nfs::lua

namespace nfs::message {
void* NFS_THISCALL Construct_6211d0(void* self, Payload_6211d0 payload);
void* NFS_THISCALL Construct_6227d0(void* self, unsigned a00, unsigned a01,
                                    unsigned a02, unsigned a03, unsigned a04,
                                    unsigned a05, unsigned a06, unsigned a07,
                                    unsigned a08, unsigned a09, unsigned a10,
                                    unsigned a11, unsigned a12, unsigned a13,
                                    unsigned a14);
}  // namespace nfs::message

namespace nfs::file {
int LZDecompress(const void* source, void* destination);
}  // namespace nfs::file

namespace nfs::math {
void NFS_THISCALL Average_Record(void* self, float value);
void NFS_THISCALL Average_Flush(void* self, float value);
}  // namespace nfs::math

namespace nfs::sim {
void* NFS_THISCALL Store_6e9c60(void* self, void* key, unsigned value);
}  // namespace nfs::sim

namespace nfs::frontend {
void* NFS_THISCALL Construct_5951e0(void* self, unsigned first, unsigned second,
                                    unsigned third, unsigned fourth);
}  // namespace nfs::frontend

namespace {

using nfs::diff::CompareWords;

// ------------------------------------------------------------ инструменты ----

// Арены хватает всем: самый широкий здесь -- 0x00576C50 с таблицей из 0x3F
// записей по двенадцать байт, и 0x00650350, которому нужны два блока подряд.
const unsigned kArena = 0x2000;

unsigned char gWork[kArena];
unsigned char gSeed[kArena];
unsigned char gOurs[kArena];

void Reseed() {
    memcpy(gWork, gSeed, sizeof gWork);
}

void KeepOurs() {
    memcpy(gOurs, gWork, sizeof gOurs);
}

int CompareArena(const char* what) {
    return CompareWords(what, gOurs, gWork, sizeof gWork);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

// Слово образа, взятое на время разбора и возвращённое на выходе.
class Borrowed {
public:
    explicit Borrowed(unsigned address)
        : slot_(&Global<unsigned>(address)), was_(*slot_) {}
    ~Borrowed() { *slot_ = was_; }
    void Set(unsigned value) { *slot_ = value; }
    void Set(const void* value) {
        *slot_ = static_cast<unsigned>(reinterpret_cast<unsigned long>(value));
    }

private:
    unsigned* slot_;
    unsigned was_;
};

// Заполнить арену чем-то узнаваемым: нули прячут промах в поле, которого
// никто не пишет.
void Sprinkle() {
    for (unsigned index = 0; index < kArena; ++index) {
        gSeed[index] = static_cast<unsigned char>(0x40u + (index * 7u) % 0xa0u);
    }
}

char* Work(unsigned offset) {
    return reinterpret_cast<char*>(gWork) + offset;
}

float FromBits(unsigned bits) {
    return __builtin_bit_cast(float, bits);
}

// Однобайтовые ответы сравниваются расширенными: CompareWords меряет
// четвёрками байт и на длине 1 не сравнивает ничего.
int CompareByte(const char* what, unsigned ours, unsigned theirs) {
    return CompareWords(what, &ours, &theirs, sizeof ours);
}

// ------------------------------------------------- заливки и копирования ----
//
// Три заливки одного шаблона (три слова, девять, одиннадцать) и одно
// копирование. У всех трёх заливок проверка на нулевой приёмник стоит ВНУТРИ
// цикла, а приёмник двигается независимо от неё, поэтому нулевой приёмник со
// счётом 1 -- законная ветка: она ничего не пишет и отдаёт 0x0C, 0x24 или
// 0x2C. Со счётом 2 она же писала бы по адресу 0x0C, и туда разбор не идёт.
//
// Наложение источника на приёмник обязательно: заливка читает источник заново
// каждый круг, а копирование пишет свои четыре слова в порядке
// чтение-запись-чтение-запись. Один порядок с оригиналом виден только так.

struct FillShape {
    unsigned dest;    // смещение приёмника в арене
    unsigned value;   // смещение источника
    unsigned count;
};

const FillShape kFills[] = {
    {0x100u, 0x600u, 0u},   // счёт ноль -- ответ ноль, не приёмник
    {0x100u, 0x600u, 1u},
    {0x100u, 0x600u, 3u},
    {0x100u, 0x104u, 3u},   // источник внутри приёмника, вперёд
    {0x104u, 0x100u, 3u},   // приёмник внутри источника, назад
    {0x100u, 0x100u, 2u},   // источник и приёмник -- одно
};

template <class Item>
int OneFill(const char* tag, unsigned address,
            Item* (*ours)(Item*, unsigned, const Item*)) {
    using FillFn = Item*(Item*, unsigned, const Item*);
    FillFn* const original = nfs::OriginalAt<FillFn>(address);

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned s = 0; s < sizeof kFills / sizeof kFills[0]; ++s) {
        const FillShape& shape = kFills[s];
        Reseed();
        void* const ourAnswer =
            ours(reinterpret_cast<Item*>(Work(shape.dest)), shape.count,
                 reinterpret_cast<const Item*>(Work(shape.value)));
        KeepOurs();
        Reseed();
        void* const theirAnswer =
            original(reinterpret_cast<Item*>(Work(shape.dest)), shape.count,
                 reinterpret_cast<const Item*>(Work(shape.value)));
        snprintf(what, sizeof what, "%s[%u] ret", tag, s);
        bad += CompareWords(what, &ourAnswer, &theirAnswer, sizeof ourAnswer);
        snprintf(what, sizeof what, "%s[%u] mem", tag, s);
        bad += CompareArena(what);
    }

    // Нулевой приёмник: круг проходит, не написав, и приёмник всё равно
    // сдвигается на шаг.
    Reseed();
    void* const ourNull = ours(nullptr, 1u, reinterpret_cast<const Item*>(Work(0x600)));
    void* const theirNull = original(nullptr, 1u, reinterpret_cast<const Item*>(Work(0x600)));
    snprintf(what, sizeof what, "%s null", tag);
    bad += CompareWords(what, &ourNull, &theirNull, sizeof ourNull);
    return bad;
}

int Fill41dd00Case() {
    return OneFill("fill3", 0x0041dd00u, nfs::stl::FillThreeWordRecords);
}

int Fill6dd990Case() {
    return OneFill("fill3'", 0x006dd990u, nfs::stl::FillThreeWordRecords);
}

int Fill65d300Case() {
    return OneFill("fill9", 0x0065d300u, nfs::message::ConstructSubscriptions);
}

int Fill706bd0Case() {
    return OneFill("fill11", 0x00706bd0u, nfs::stl::FillElevenWordRecords);
}

int Copy6ec150Case() {
    using Fn = void*(const void*, const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x006ec150);

    // Смещения кратны шестнадцати: элемент у этого копирования шестнадцать
    // байт, а условие выхода -- РАВЕНСТВО указателей, не «меньше». Невыровненный
    // конец увёл бы обе стороны в одинаковый бесконечный цикл, и разбор ничего
    // бы не сказал.
    struct Shape { unsigned first, last, dest; };
    static const Shape kShapes[] = {
        {0x200u, 0x200u, 0x400u},   // пустой участок -- приёмник не тронут
        {0x200u, 0x210u, 0x400u},   // один элемент
        {0x200u, 0x230u, 0x400u},   // три
        {0x200u, 0x230u, 0x210u},   // приёмник внутри участка, вперёд
        {0x210u, 0x240u, 0x200u},   // приёмник ниже участка, назад
        {0x200u, 0x230u, 0x200u},   // приёмник и есть участок
    };

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned s = 0; s < sizeof kShapes / sizeof kShapes[0]; ++s) {
        Reseed();
        void* const ours = nfs::stl::AssignFourWordRecords(
            Work(kShapes[s].first), Work(kShapes[s].last),
            Work(kShapes[s].dest));
        KeepOurs();
        Reseed();
        void* const theirs = original(Work(kShapes[s].first),
                                      Work(kShapes[s].last),
                                      Work(kShapes[s].dest));
        snprintf(what, sizeof what, "copy16[%u] ret", s);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        snprintf(what, sizeof what, "copy16[%u] mem", s);
        bad += CompareArena(what);
    }
    return bad;
}

// -------------------------------------------------------- 0x00525B20 ----
//
// Предикат над четырьмя глобальными. Восемь байт на +2 сканируются до первого
// ненулевого, и только он получает три вопроса подряд; всё остальное отвечает
// «в 0x0091CAE4 что-то лежит». Ответ -- один al, поэтому сравнивается
// расширенным.

int Test525b20Case() {
    using Fn = bool(unsigned char);
    Fn* const original = nfs::OriginalAt<Fn>(0x00525b20);

    Borrowed state(0x0091cae0);
    Borrowed tail(0x0091cae4);
    Borrowed first(0x009885c8);
    Borrowed second(0x0091cb10);

    // head -- байт [0]; hit -- индекс ненулевого байта в восьмёрке (8 значит
    // «все нули»); allow, а также два указателя, гасящих последнюю ветку.
    struct Shape {
        unsigned char head;
        unsigned      hit;
        unsigned char allow;
        unsigned      firstSlot;
        unsigned      secondSlot;
        unsigned      tailSlot;
    };
    static const Shape kShapes[] = {
        {1u, 8u, 1u, 0u, 0u, 0u},          // голова занята -- сразу к 0x91CAE4
        {1u, 8u, 1u, 0u, 0u, 0x1234u},
        {0u, 8u, 1u, 0u, 0u, 0u},          // вся восьмёрка пуста
        {0u, 8u, 1u, 0u, 0u, 0x1234u},
        {0u, 0u, 0u, 0u, 0u, 0u},          // нашли байт, но allow погашен
        {0u, 0u, 0u, 0u, 0u, 0x1234u},
        {0u, 0u, 1u, 0x1234u, 0u, 0u},     // 0x9885C8 занят
        {0u, 0u, 1u, 0u, 0x1234u, 0u},     // 0x91CB10 занят
        {0u, 0u, 1u, 0u, 0u, 0u},          // оба пусты -- единственная «1»
        {0u, 3u, 1u, 0u, 0u, 0u},          // байт в середине восьмёрки
        {0u, 7u, 1u, 0u, 0u, 0u},          // байт на последнем месте
        {0u, 7u, 1u, 0u, 0u, 0x1234u},
    };

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned s = 0; s < sizeof kShapes / sizeof kShapes[0]; ++s) {
        const Shape& shape = kShapes[s];
        Reseed();
        unsigned char* const block =
            reinterpret_cast<unsigned char*>(Work(0x100));
        block[0] = shape.head;
        block[1] = 0x5au;   // не читается никем -- пусть будет видно
        for (unsigned index = 0; index < 8u; ++index) {
            block[2 + index] = index == shape.hit ? 0x7fu : 0u;
        }
        memcpy(gSeed, gWork, sizeof gSeed);

        state.Set(block);
        tail.Set(shape.tailSlot);
        first.Set(shape.firstSlot);
        second.Set(shape.secondSlot);

        const unsigned ours =
            nfs::frontend::Test_525b20(shape.allow) ? 1u : 0u;
        KeepOurs();
        Reseed();
        const unsigned theirs = original(shape.allow) ? 1u : 0u;
        snprintf(what, sizeof what, "test525b20[%u]", s);
        bad += CompareByte(what, ours, theirs);
        snprintf(what, sizeof what, "test525b20[%u] mem", s);
        bad += CompareArena(what);
    }
    Sprinkle();
    return bad;
}

// -------------------------------------------- конструкторы и обнуления ----

int Construct56c5e0Case() {
    using Fn = void* NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0056c5e0);

    Sprinkle();
    Reseed();
    void* const ours = nfs::frontend::feDialogConfig_feDialogConfig(Work(0x40));
    KeepOurs();
    Reseed();
    void* const theirs = original(Work(0x40));
    int bad = CompareWords("ctor56c5e0 ret", &ours, &theirs, sizeof ours);
    // Дыра на +0x233 и +0x234 нигде не пишется; узнаваемая заливка арены --
    // единственное, чем эту дыру видно.
    bad += CompareArena("ctor56c5e0 mem");
    return bad;
}

int Reset581c20Case() {
    using Fn = void* NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00581c20);

    Sprinkle();
    Reseed();
    void* const ours = nfs::frontend::Reset_581c20(Work(0x40));
    KeepOurs();
    Reseed();
    void* const theirs = original(Work(0x40));
    int bad = CompareWords("reset581c20 ret", &ours, &theirs, sizeof ours);
    // Два байта над заливкой (+0x116, +0x117) и всё от +0x195 -- не тронуты.
    bad += CompareArena("reset581c20 mem");
    return bad;
}

int Init5890f0Case() {
    using Fn = void NFS_THISCALL(void*, unsigned char);
    Fn* const original = nfs::OriginalAt<Fn>(0x005890f0);

    // Ответа у нашей стороны нет: в leaves17.cpp она объявлена void, тогда как
    // оригинал оставляет в eax this. Сравнивается только память.
    static const unsigned char kFlags[] = {0u, 1u, 0x7fu, 0xffu};

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned f = 0; f < sizeof kFlags / sizeof kFlags[0]; ++f) {
        Reseed();
        nfs::frontend::Init_5890f0(Work(0x40), kFlags[f]);
        KeepOurs();
        Reseed();
        original(Work(0x40), kFlags[f]);
        snprintf(what, sizeof what, "init5890f0[%u] mem", f);
        bad += CompareArena(what);
    }
    return bad;
}

int Construct5951e0Case() {
    using Fn = void* NFS_THISCALL(void*, unsigned, unsigned, unsigned,
                                  unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x005951e0);

    static const unsigned kArgs[][4] = {
        {0u, 0u, 0u, 0u},
        {1u, 0xffffffffu, 0x80000000u, 0x7fffffffu},
        {0x7fffffffu, 0x80000000u, 0xffffffffu, 1u},
        {0xdeadbeefu, 0x12345678u, 0xa5a5a5a5u, 0x5a5a5a5au},
    };

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned a = 0; a < sizeof kArgs / sizeof kArgs[0]; ++a) {
        Reseed();
        void* const ours = nfs::frontend::Construct_5951e0(
            Work(0x40), kArgs[a][0], kArgs[a][1], kArgs[a][2], kArgs[a][3]);
        KeepOurs();
        Reseed();
        void* const theirs = original(Work(0x40), kArgs[a][0], kArgs[a][1],
                                      kArgs[a][2], kArgs[a][3]);
        snprintf(what, sizeof what, "ctor5951e0[%u] ret", a);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        // +4 и +8 оригинал не пишет -- заливка арены это и показывает.
        snprintf(what, sizeof what, "ctor5951e0[%u] mem", a);
        bad += CompareArena(what);
    }
    return bad;
}

int Construct6211d0Case() {
    using Fn = void* NFS_THISCALL(void*, nfs::message::Payload_6211d0);
    Fn* const original = nfs::OriginalAt<Fn>(0x006211d0);

    // Сто двадцать восемь байт по значению: у оригинала `ret 0x80`, и если наша
    // сторона снимет со стека не столько, кадр стенда съедет тут же.
    nfs::message::Payload_6211d0 payload;
    for (unsigned index = 0; index < 32u; ++index) {
        payload.word[index] = 0x11110000u + index;
    }
    payload.word[0] = 0u;
    payload.word[1] = 0xffffffffu;
    payload.word[2] = 0x80000000u;
    payload.word[31] = 0x7fffffffu;

    Sprinkle();
    Reseed();
    void* const ours = nfs::message::Construct_6211d0(Work(0x40), payload);
    KeepOurs();
    Reseed();
    void* const theirs = original(Work(0x40), payload);
    int bad = CompareWords("ctor6211d0 ret", &ours, &theirs, sizeof ours);
    bad += CompareArena("ctor6211d0 mem");
    return bad;
}

int Construct6227d0Case() {
    using Fn = void* NFS_THISCALL(void*, unsigned, unsigned, unsigned, unsigned,
                                  unsigned, unsigned, unsigned, unsigned,
                                  unsigned, unsigned, unsigned, unsigned,
                                  unsigned, unsigned, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x006227d0);

    // Пятнадцать аргументов, `ret 0x3C`. Каждый должен лечь в своё поле, и
    // ошибка на одно место видна только если все пятнадцать различны.
    static const unsigned kSets[][15] = {
        {0x1000u, 0x1001u, 0x1002u, 0x1003u, 0x1004u, 0x1005u, 0x1006u,
         0x1007u, 0x1008u, 0x1009u, 0x100au, 0x100bu, 0x100cu, 0x100du,
         0x100eu},
        {0u, 0xffffffffu, 0x80000000u, 0x7fffffffu, 1u, 0u, 0xffffffffu,
         0x80000000u, 0x7fffffffu, 1u, 0u, 0xffffffffu, 0x80000000u,
         0x7fffffffu, 1u},
    };

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned s = 0; s < sizeof kSets / sizeof kSets[0]; ++s) {
        const unsigned* const a = kSets[s];
        Reseed();
        void* const ours = nfs::message::Construct_6227d0(
            Work(0x40), a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8],
            a[9], a[10], a[11], a[12], a[13], a[14]);
        KeepOurs();
        Reseed();
        void* const theirs = original(Work(0x40), a[0], a[1], a[2], a[3], a[4],
                                      a[5], a[6], a[7], a[8], a[9], a[10],
                                      a[11], a[12], a[13], a[14]);
        snprintf(what, sizeof what, "ctor6227d0[%u] ret", s);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        snprintf(what, sizeof what, "ctor6227d0[%u] mem", s);
        bad += CompareArena(what);
    }
    return bad;
}

// ------------------------------------------------- таблицы кодов и хешей ----
//
// Три функции, у которых всё тело -- таблица переходов в образе. Наши
// реализации таблицу переписали в switch; сравнение идёт по всей области
// определения и по обе стороны её границы, потому что граница проверяется
// БЕЗЗНАКОВЫМ `ja` и отрицательный аргумент уходит в default.

int Classify56d750Case() {
    using Fn = unsigned char NFS_THISCALL(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0056d750);

    int bad = 0;
    char what[64];
    for (unsigned value = 0; value < 0x100u; ++value) {
        const unsigned char byte = static_cast<unsigned char>(value);
        const unsigned ours = nfs::frontend::Classify_56d750(&byte);
        const unsigned theirs = original(&byte);
        snprintf(what, sizeof what, "classify[%02x]", value);
        bad += CompareByte(what, ours, theirs);
    }
    return bad;
}

int HashFor56e010Case() {
    using Fn = unsigned NFS_STDCALL(unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x0056e010);

    static const unsigned kCodes[] = {
        0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u,
        0x7fffffffu, 0x80000000u, 0xffffffffu,
    };
    int bad = 0;
    char what[64];
    for (unsigned c = 0; c < sizeof kCodes / sizeof kCodes[0]; ++c) {
        const unsigned ours = nfs::frontend::HashFor_56e010(kCodes[c]);
        const unsigned theirs = original(kCodes[c]);
        snprintf(what, sizeof what, "hash56e010[%u]", c);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
    }
    return bad;
}

int CodeFor5768a0Case() {
    using Fn = unsigned(int);
    Fn* const original = nfs::OriginalAt<Fn>(0x005768a0);

    int bad = 0;
    char what[64];
    // Область определения 23..132; берётся с запасом в обе стороны.
    for (int code = -4; code <= 140; ++code) {
        const unsigned ours = nfs::frontend::CodeFor_5768a0(code);
        const unsigned theirs = original(code);
        snprintf(what, sizeof what, "code5768a0[%d]", code);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
    }
    static const int kEdges[] = {
        0x7fffffff, static_cast<int>(0x80000000u), -1, 0,
    };
    for (unsigned e = 0; e < sizeof kEdges / sizeof kEdges[0]; ++e) {
        const unsigned ours = nfs::frontend::CodeFor_5768a0(kEdges[e]);
        const unsigned theirs = original(kEdges[e]);
        snprintf(what, sizeof what, "code5768a0 edge[%u]", e);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
    }
    return bad;
}

int MapCode5769c0Case() {
    using Fn = unsigned(unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x005769c0);

    static const unsigned kCodes[] = {
        0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u,
        0x7fffffffu, 0x80000000u, 0xffffffffu,
    };
    int bad = 0;
    char what[64];
    for (unsigned c = 0; c < sizeof kCodes / sizeof kCodes[0]; ++c) {
        const unsigned ours = nfs::frontend::MapCode_5769c0(kCodes[c]);
        const unsigned theirs = original(kCodes[c]);
        snprintf(what, sizeof what, "map5769c0[%u]", c);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
    }
    return bad;
}

// -------------------------------------------------------- 0x00576C50 ----
//
// Первый свободный слот таблицы из двенадцатибайтовых записей. Счётчик
// сравнивается с 0x3F ПОСЛЕ увеличения, поэтому запись 0x3F не просматривается
// никогда, и когда заняты 0..0x3E, ответ -- голое число 0x3F, а не адрес.

int Reserve576c50Case() {
    using Fn = unsigned NFS_THISCALL(void*, void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00576c50);

    static const unsigned kBusy[] = {0u, 1u, 0x3du, 0x3eu, 0x3fu};

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned b = 0; b < sizeof kBusy / sizeof kBusy[0]; ++b) {
        Reseed();
        char* const table = Work(0x100);
        for (unsigned index = 0; index < 0x40u; ++index) {
            At<void*>(table, index * 0xcu) =
                index < kBusy[b] ? reinterpret_cast<void*>(0x1000u + index)
                                 : nullptr;
        }
        memcpy(gSeed, gWork, sizeof gSeed);

        void* const first = reinterpret_cast<void*>(0xaaaa0001u);
        void* const second = reinterpret_cast<void*>(0xbbbb0002u);
        const unsigned ours =
            nfs::frontend::Reserve_576c50(table, first, second);
        KeepOurs();
        Reseed();
        const unsigned theirs = original(table, first, second);
        snprintf(what, sizeof what, "reserve[%u] ret", b);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        snprintf(what, sizeof what, "reserve[%u] mem", b);
        bad += CompareArena(what);
    }

    // Нулевой указатель, записанный в слот, снова делает его свободным --
    // проверка идёт по первому полю, а не по счётчику.
    {
        Reseed();
        char* const table = Work(0x100);
        for (unsigned index = 0; index < 0x40u; ++index) {
            At<void*>(table, index * 0xcu) = nullptr;
        }
        memcpy(gSeed, gWork, sizeof gSeed);
        const unsigned ours = nfs::frontend::Reserve_576c50(table, nullptr,
                                                           nullptr);
        KeepOurs();
        Reseed();
        const unsigned theirs = original(table, nullptr, nullptr);
        bad += CompareWords("reserve null ret", &ours, &theirs, sizeof ours);
        bad += CompareArena("reserve null mem");
    }
    Sprinkle();
    return bad;
}

// -------------------------------------------------------- 0x00592410 ----
//
// Два списка идут в ногу, ответ -- узел второго, стоящий там, где в первом
// стоит ключ. Узел -- это звено минус четыре, поэтому звено узла A лежит по
// адресу A+4 и держит адрес СЛЕДУЮЩЕГО звена. Часовой первого списка --
// звено self+8 (узел self+4), второго -- звено self+0x10 (узел self+0xC).

int Counterpart592410Case() {
    using Fn = void* NFS_THISCALL(void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00592410);

    int bad = 0;
    char what[64];
    Sprinkle();

    // Оба списка по три узла. Формы 0..3 отличаются только ключом.
    static const unsigned kFirst[3] = {0x100u, 0x140u, 0x180u};
    static const unsigned kSecond[3] = {0x200u, 0x240u, 0x280u};

    for (unsigned shape = 0; shape < 9u; ++shape) {
        Reseed();
        char* const self = Work(0x40);

        for (unsigned index = 0; index < 3u; ++index) {
            char* const node = Work(kFirst[index]);
            At<char*>(node, 4) = index + 1u < 3u
                                    ? Work(kFirst[index + 1]) + 4
                                    : self + 8;
            char* const other = Work(kSecond[index]);
            At<char*>(other, 4) = index + 1u < 3u
                                      ? Work(kSecond[index + 1]) + 4
                                      : self + 0x10;
        }
        At<char*>(self, 8) = Work(kFirst[0]) + 4;
        At<char*>(self, 0x10) = Work(kSecond[0]) + 4;
        At<char*>(self, 0x28) = Work(kSecond[0]);

        const void* key = Work(kFirst[0]);
        switch (shape) {
            case 0: key = Work(kFirst[0]); break;   // напарник -- первый
            case 1: key = Work(kFirst[1]); break;   // второй
            case 2: key = Work(kFirst[2]); break;   // третий
            case 3:
                // Ключа в списке нет: первый список упирается в часовой,
                // второй по дороге доходит до своего -- обе ветки «ноль».
                key = Work(0x700);
                break;
            case 4:
                At<char*>(self, 8) = self + 8;      // первый список пуст
                key = Work(kFirst[0]);
                break;
            case 5:
                At<char*>(self, 0x10) = self + 0x10;  // второй список пуст
                key = Work(kFirst[0]);
                break;
            case 6: key = nullptr; break;           // ключ пуст
            case 7:
                // Звено первого списка нулевое: узел выходит нулевым, и
                // оригинал уцелеет только потому, что напарник уже стоит на
                // часовом второго списка. Дальше эту форму вести нельзя.
                At<char*>(self, 8) = nullptr;
                At<char*>(self, 0x28) = self + 0xc;
                key = Work(0x700);
                break;
            case 8:
                // Напарник кончается раньше: [B0+4] нулевой, поэтому на втором
                // круге он стал бы нулевым, -- но первый список к тому времени
                // уже упёрся в часовой.
                At<char*>(self, 8) = Work(kFirst[0]) + 4;
                At<char*>(Work(kFirst[0]), 4) = self + 8;
                At<char*>(Work(kSecond[0]), 4) = nullptr;
                key = Work(0x700);
                break;
            default: break;
        }
        memcpy(gSeed, gWork, sizeof gSeed);

        void* const ours = nfs::frontend::Counterpart_592410(self, key);
        KeepOurs();
        Reseed();
        void* const theirs = original(self, key);
        snprintf(what, sizeof what, "counterpart[%u] ret", shape);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        snprintf(what, sizeof what, "counterpart[%u] mem", shape);
        bad += CompareArena(what);
    }
    Sprinkle();
    return bad;
}

// -------------------------------------------------- мелкие аксессоры ----

int Resolve5c8140Case() {
    using Fn = void* NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005c8140);

    // Бит 1 байта +4 решает, множится значение на шестнадцать и прибавляется к
    // this или отдаётся как есть. Значения взяты так, чтобы сдвиг и переполнял.
    static const unsigned kValues[] = {
        0u, 1u, 2u, 0x0fffffffu, 0x10000000u, 0x7fffffffu, 0x80000000u,
        0xffffffffu,
    };
    static const unsigned char kFlags[] = {0x00u, 0x02u, 0xfdu, 0xffu};

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned v = 0; v < sizeof kValues / sizeof kValues[0]; ++v) {
        for (unsigned f = 0; f < sizeof kFlags / sizeof kFlags[0]; ++f) {
            Reseed();
            char* const self = Work(0x100);
            At<unsigned char>(self, 4) = kFlags[f];
            At<unsigned>(self, 0xc) = kValues[v];
            memcpy(gSeed, gWork, sizeof gSeed);
            void* const ours = nfs::attrib::Resolve_5c8140(self);
            KeepOurs();
            Reseed();
            void* const theirs = original(self);
            snprintf(what, sizeof what, "resolve[%u,%u]", v, f);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "resolve[%u,%u] mem", v, f);
            bad += CompareArena(what);
        }
    }
    Sprinkle();
    return bad;
}

int CopyTriple5db5e0Case() {
    using Fn = void* NFS_THISCALL(void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005db5e0);

    // Три слова с +0x58, чередуя чтение и запись. Приёмник берётся и врозь, и
    // внахлёст в обе стороны, и ровно на источнике -- порядок виден только так.
    static const int kOffsets[] = {0x200, 0x5c, 0x54, 0x58, 0x60, 0x50};

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned o = 0; o < sizeof kOffsets / sizeof kOffsets[0]; ++o) {
        Reseed();
        char* const self = Work(0x100);
        void* const out = self + kOffsets[o];
        memcpy(gSeed, gWork, sizeof gSeed);
        void* const ours = nfs::race::CopyTriple_5db5e0(self, out);
        KeepOurs();
        Reseed();
        void* const theirs = original(self, out);
        snprintf(what, sizeof what, "triple[%u] ret", o);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        snprintf(what, sizeof what, "triple[%u] mem", o);
        bad += CompareArena(what);
    }
    Sprinkle();
    return bad;
}

int PopCount5de330Case() {
    using Fn = int NFS_THISCALL(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005de330);

    // Сдвиг ЛОГИЧЕСКИЙ, поэтому 0x80000000 и 0xFFFFFFFF цикл кончают; знаковый
    // сдвиг зациклил бы обе стороны одинаково и разбор бы промолчал -- значит
    // важно, чтобы ответ на них был не только получен, но и сверен.
    static const unsigned kValues[] = {
        0u, 1u, 2u, 3u, 0x80000000u, 0x7fffffffu, 0xffffffffu, 0xa5a5a5a5u,
        0x00000080u, 0x40000000u,
    };
    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned v = 0; v < sizeof kValues / sizeof kValues[0]; ++v) {
        Reseed();
        char* const self = Work(0x100);
        At<unsigned>(self, 0) = kValues[v];
        memcpy(gSeed, gWork, sizeof gSeed);
        const int ours = nfs::frontend::PopCount_5de330(self);
        KeepOurs();
        Reseed();
        const int theirs = original(self);
        snprintf(what, sizeof what, "popcount[%u]", v);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        snprintf(what, sizeof what, "popcount[%u] mem", v);
        bad += CompareArena(what);
    }
    Sprinkle();
    return bad;
}

// -------------------------------------------------------- 0x005E1780 ----
//
// Курсор на +0 шагает по цепочке +0x24, пока маска-слово на +0x18 не
// встретится с фильтром на +4; часовой лежит в 0x0091DFF8. Первый шаг делается
// до всякой проверки. Маска берётся ЧЕРЕЗ movzx со слова, поэтому фильтр из
// старшей половины дворда не совпадает ни с чем.

int Advance5e1780Case() {
    using Fn = void NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005e1780);

    Borrowed sentinel(0x0091dff8);

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned shape = 0; shape < 5u; ++shape) {
        Reseed();
        char* const self = Work(0x40);
        char* const guard = Work(0xf00);
        char* const start = Work(0x100);
        char* const nodes[3] = {Work(0x200), Work(0x300), Work(0x400)};
        sentinel.Set(guard);

        At<char*>(self, 0) = start;
        At<char*>(start, 0x24) = shape == 0 ? guard : nodes[0];
        for (unsigned index = 0; index < 3u; ++index) {
            At<char*>(nodes[index], 0x24) =
                index + 1u < 3u ? nodes[index + 1] : guard;
            At<unsigned short>(nodes[index], 0x18) = 0x0001u << index;
        }
        switch (shape) {
            case 0: At<unsigned>(self, 4) = 0xffffffffu; break;  // сразу часовой
            case 1: At<unsigned>(self, 4) = 0x0001u; break;      // первый узел
            case 2: At<unsigned>(self, 4) = 0x0004u; break;      // третий узел
            case 3: At<unsigned>(self, 4) = 0u; break;           // никогда
            case 4:
                // Фильтр целиком в старшей половине: слово-маска расширено
                // нулями, встречи не будет ни на одном узле.
                At<unsigned>(self, 4) = 0x00010000u;
                for (unsigned index = 0; index < 3u; ++index) {
                    At<unsigned short>(nodes[index], 0x18) = 0xffffu;
                }
                break;
            default: break;
        }
        memcpy(gSeed, gWork, sizeof gSeed);

        nfs::race::Advance_5e1780(self);
        KeepOurs();
        Reseed();
        original(self);
        snprintf(what, sizeof what, "advance5e1780[%u] mem", shape);
        bad += CompareArena(what);
    }
    Sprinkle();
    return bad;
}

// -------------------------------------------------------- 0x0060B9D0 ----
//
// Список на +0x48 владельца; узел выбрасывается, пока указатель на +8 стоит НЕ
// НИЖЕ метки (сравнение беззнаковое). Перед выбросом восемь байт, на которые
// он смотрел, переезжают внутрь узла на +0xC, и указатель нацеливается туда.
// Голова на +0x48 записывается до проверки, поэтому она обновляется и на
// последнем круге.

int PopEntries60b9d0Case() {
    using Fn = void(void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0060b9d0);

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned shape = 0; shape < 6u; ++shape) {
        Reseed();
        char* const owner = Work(0x40);
        char* const nodes[3] = {Work(0x100), Work(0x200), Work(0x300)};
        // Указатели идут вниз, чтобы метка могла разрезать список посередине.
        char* const slots[3] = {Work(0x620), Work(0x610), Work(0x600)};

        for (unsigned index = 0; index < 3u; ++index) {
            At<char*>(nodes[index], 0) =
                index + 1u < 3u ? nodes[index + 1] : nullptr;
            At<char*>(nodes[index], 8) = slots[index];
        }
        At<char*>(owner, 0x48) = nodes[0];

        char* mark = Work(0x700);
        switch (shape) {
            case 0: At<char*>(owner, 0x48) = nullptr; break;  // списка нет
            case 1: mark = Work(0x700); break;                // ни один не выше
            case 2: mark = Work(0x610); break;                // выбросить два
            case 3: mark = Work(0x000); break;                // выбросить все
            case 4: mark = Work(0x620); break;                // ровно граница
            case 5:
                // Узел уже смотрит внутрь себя: перенос восьми байт становится
                // записью на месте, и порядок «прочитать, потом записать»
                // виден именно здесь.
                mark = Work(0x000);
                for (unsigned index = 0; index < 3u; ++index) {
                    At<char*>(nodes[index], 8) = nodes[index] + 0xc;
                }
                break;
            default: break;
        }
        memcpy(gSeed, gWork, sizeof gSeed);

        nfs::lua::PopEntriesAbove_60b9d0(owner, mark);
        KeepOurs();
        Reseed();
        original(owner, mark);
        snprintf(what, sizeof what, "popabove[%u] mem", shape);
        bad += CompareArena(what);
    }
    Sprinkle();
    return bad;
}

// -------------------------------------------------------- 0x00650350 ----
//
// Развилка по тегу в начале блока. Каждый из четырёх разжимателей сам проверяет
// свою магию, поэтому годный заголовок принимает только тот, кому он адресован,
// -- на этом развилка и разводится. Три из четырёх адресов разведены годным
// заголовком, для HUFF годного потока не подобрать (см. шапку файла), и он
// зовётся с байтом версии, который его разжиматель отвергает.
//
// Заголовки читались из самих разжимателей:
//   COMP 0x006501F0: магия +0, слово +6 == 1 -- сырая копия [+0x10, +0xC) в
//     приёмник, ответ -- длина;
//   RAWW 0x00650160: магия +0, байт +4 == 1, длина +8, данные с +0x10;
//   JDLZ 0x0064DB40: магия +0, байт +4 == 2 (НЕ 1), размер ответа +8,
//     размер сжатого +0xC. Годный пример содержит один литерал 'Z':
//     размеры 1/0x13, обе плоскости флагов нулевые.

int Decompress650350Case() {
    using Fn = int(const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00650350);

    int bad = 0;
    char what[64];
    Sprinkle();

    // Формы: 0 пустой источник, 1 пустой приёмник, 2 чужой тег,
    // 3 COMP годный, 4 RAWW годный, 5 JDLZ годный, 6 HUFF отвергнутый,
    // 7 RAWW с неверным байтом версии, 8 JDLZ с неверным байтом версии.
    for (unsigned shape = 0; shape < 9u; ++shape) {
        Reseed();
        char* const source = Work(0x100);
        char* const dest = Work(0x800);
        const unsigned kPayload = 0x30u;   // байт полезной части

        for (unsigned index = 0; index < kPayload; ++index) {
            source[0x10 + index] = static_cast<char>(0xc0u + index);
        }
        At<unsigned>(source, 4) = 0u;
        At<unsigned>(source, 8) = 0u;
        At<unsigned>(source, 0xc) = 0u;

        switch (shape) {
            case 2: At<unsigned>(source, 0) = 0x11223344u; break;
            case 3:
                At<unsigned>(source, 0) = 0x504d4f43u;         // 'COMP'
                At<unsigned short>(source, 6) = 1u;
                At<unsigned>(source, 0xc) = 0x10u + kPayload;
                break;
            case 4:
                At<unsigned>(source, 0) = 0x57574152u;         // 'RAWW'
                At<unsigned char>(source, 4) = 1u;
                At<unsigned>(source, 8) = kPayload;
                break;
            case 5:
                At<unsigned>(source, 0) = 0x5a4c444au;         // 'JDLZ'
                At<unsigned char>(source, 4) = 2u;
                At<unsigned>(source, 8) = 1u;                  // один литерал
                At<unsigned>(source, 0xc) = 0x13u;
                At<unsigned char>(source, 0x10) = 0u;
                At<unsigned char>(source, 0x11) = 0u;
                At<unsigned char>(source, 0x12) = 'Z';
                break;
            case 6:
                At<unsigned>(source, 0) = 0x46465548u;         // 'HUFF'
                At<unsigned char>(source, 4) = 0u;             // не 1 -- отказ
                break;
            case 7:
                At<unsigned>(source, 0) = 0x57574152u;
                At<unsigned char>(source, 4) = 0u;             // не 1 -- отказ
                At<unsigned>(source, 8) = kPayload;
                break;
            case 8:
                At<unsigned>(source, 0) = 0x5a4c444au;
                At<unsigned char>(source, 4) = 1u;             // не 2 -- отказ
                At<unsigned>(source, 0xc) = 0x12u;
                break;
            default: At<unsigned>(source, 0) = 0x57574152u; break;
        }
        memcpy(gSeed, gWork, sizeof gSeed);

        const void* const from = shape == 0 ? nullptr : source;
        void* const to = shape == 1 ? nullptr : dest;

        const int ours = nfs::file::LZDecompress(from, to);
        KeepOurs();
        Reseed();
        const int theirs = original(from, to);
        snprintf(what, sizeof what, "unpack[%u] ret", shape);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        snprintf(what, sizeof what, "unpack[%u] mem", shape);
        bad += CompareArena(what);
    }
    Sprinkle();
    return bad;
}

// ------------------------------------------------- кольцо средних (0x653B10) ----
//
// +5 ёмкость, +6 счёт, +7 курсор записи, +8 сумма, +0xC среднее, +0x10 кольцо.
// Сумма не пересчитывается: новый образец прибавляется, вытесняемый вычитается.
// Среднее делит сумму, ПРОЧИТАННУЮ ИЗ ПАМЯТИ (`fdivr [ecx+8]`), а не регистр.
//
// Кольцо лежит в арене, чтобы сравнивалось и оно. Наложить кольцо на +8 нельзя
// -- см. шапку файла.

const unsigned kSpecialBits[] = {
    0x00000000u,   // 0.0f
    0x80000000u,   // -0.0f
    0x3f800000u,   // 1.0f
    0xbf800000u,   // -1.0f
    0x7f800000u,   // +INF
    0xff800000u,   // -INF
    0x7fc00000u,   // тихий NaN
    0x00000001u,   // денормал
    0x7f7fffffu,   // почти предел
    0x33d6bf95u,   // 1e-7f
};

int PushSample653b10Case() {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00653b10);

    static const unsigned char kCapacities[] = {1u, 2u, 4u};
    const unsigned kSpecials = sizeof kSpecialBits / sizeof kSpecialBits[0];

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned c = 0; c < sizeof kCapacities / sizeof kCapacities[0]; ++c) {
        for (unsigned s = 0; s < kSpecials; ++s) {
            Reseed();
            char* const self = Work(0x40);
            char* const ring = Work(0x200);
            At<unsigned char>(self, 5) = kCapacities[c];
            At<unsigned char>(self, 6) = 0u;
            At<unsigned char>(self, 7) = 0u;
            At<float>(self, 8) = 0.0f;
            At<float>(self, 0xc) = 0.0f;
            At<char*>(self, 0x10) = ring;
            for (unsigned index = 0; index < 8u; ++index) {
                At<float>(ring, index * 4u) = 0.0f;
            }
            memcpy(gSeed, gWork, sizeof gSeed);

            // Пять образцов: серия длиннее ёмкости, чтобы курсор обошёл
            // кольцо, счёт упёрся в ёмкость и вытеснение заработало.
            float series[5];
            for (unsigned step = 0; step < 5u; ++step) {
                series[step] = FromBits(kSpecialBits[(s + step) % kSpecials]);
            }

            for (unsigned step = 0; step < 5u; ++step) {
                nfs::math::Average_Record(self, series[step]);
            }
            KeepOurs();
            Reseed();
            for (unsigned step = 0; step < 5u; ++step) {
                original(self, series[step]);
            }
            snprintf(what, sizeof what, "push[%u,%u] mem", c, s);
            bad += CompareArena(what);
        }
    }

    // Ёмкость ноль: счёт не растёт, деление идёт на ноль, курсор гасится --
    // `inc al` даёт 1, а `cmp al,dl` с нулём не даёт «ниже».
    {
        Reseed();
        char* const self = Work(0x40);
        char* const ring = Work(0x200);
        At<unsigned char>(self, 5) = 0u;
        At<unsigned char>(self, 6) = 0u;
        At<unsigned char>(self, 7) = 0u;
        At<float>(self, 8) = 0.0f;
        At<float>(self, 0xc) = 0.0f;
        At<char*>(self, 0x10) = ring;
        At<float>(ring, 0) = 0.0f;
        memcpy(gSeed, gWork, sizeof gSeed);
        nfs::math::Average_Record(self, 1.0f);
        KeepOurs();
        Reseed();
        original(self, 1.0f);
        bad += CompareArena("push zero mem");
    }
    Sprinkle();
    return bad;
}

int FillSamples653bb0Case() {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00653bb0);

    // Среднее на +0xC оригинал кладёт БИТАМИ через eax, а кольцо заполняет
    // через x87 (`fld`/`fstp`). Для сигнального NaN это разные ответы у самого
    // оригинала: в кольце он станет тихим, на +0xC останется сигнальным.
    // Поэтому сигнальный NaN здесь есть отдельно: если наша сторона положит на
    // +0xC тихий, расхождение настоящее и чинить надо реализацию.
    static const unsigned kBits[] = {
        0x00000000u, 0x80000000u, 0x3fc00000u, 0xbfc00000u,
        0x7f800000u, 0xff800000u, 0x7fc00000u, 0x7f800001u,  // сигнальный NaN
        0x00000001u, 0x7f7fffffu,
    };
    static const unsigned char kCapacities[] = {0u, 1u, 5u, 8u};

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned c = 0; c < sizeof kCapacities / sizeof kCapacities[0]; ++c) {
        for (unsigned b = 0; b < sizeof kBits / sizeof kBits[0]; ++b) {
            Reseed();
            char* const self = Work(0x40);
            char* const ring = Work(0x200);
            At<unsigned char>(self, 5) = kCapacities[c];
            At<unsigned char>(self, 6) = 0x33u;
            At<unsigned char>(self, 7) = 0x44u;   // курсор не трогается
            At<char*>(self, 0x10) = ring;
            for (unsigned index = 0; index < 16u; ++index) {
                At<float>(ring, index * 4u) = 0.0f;
            }
            memcpy(gSeed, gWork, sizeof gSeed);

            const float value = FromBits(kBits[b]);
            nfs::math::Average_Flush(self, value);
            KeepOurs();
            Reseed();
            original(self, value);
            snprintf(what, sizeof what, "fillsamples[%u,%u] mem", c, b);
            bad += CompareArena(what);
        }
    }
    Sprinkle();
    return bad;
}

// -------------------------------------- 0x006E9C60 и 0x006E8B60 ----
//
// Одно тело по двум адресам. Список начинается в 0x009885D0 и идёт через +0x14,
// ключ лежит на +0x20, значение кладётся в +0. Ключа, которого в списке нет,
// разбор не подаёт: оригинал в этом случае пишет по нулю.

int StoreCase(const char* tag, unsigned address) {
    using Fn = void* NFS_THISCALL(void*, void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    Borrowed head(0x009885d0);

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned wanted = 0; wanted < 3u; ++wanted) {
        Reseed();
        char* const nodes[3] = {Work(0x100), Work(0x200), Work(0x300)};
        for (unsigned index = 0; index < 3u; ++index) {
            At<char*>(nodes[index], 0x14) =
                index + 1u < 3u ? nodes[index + 1] : nullptr;
            At<void*>(nodes[index], 0x20) =
                reinterpret_cast<void*>(0x5000u + index);
            At<unsigned>(nodes[index], 0) = 0u;
        }
        memcpy(gSeed, gWork, sizeof gSeed);
        head.Set(nodes[0]);

        void* const key = reinterpret_cast<void*>(0x5000u + wanted);
        // Значение берётся граничным: младший байт ключа его не задевает.
        const unsigned value = wanted == 0 ? 0u
                             : wanted == 1 ? 0xffffffffu
                                           : 0x80000000u;
        void* const ours = nfs::sim::Store_6e9c60(Work(0x700), key, value);
        KeepOurs();
        Reseed();
        head.Set(nodes[0]);
        void* const theirs = original(Work(0x700), key, value);
        snprintf(what, sizeof what, "%s[%u] ret", tag, wanted);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        snprintf(what, sizeof what, "%s[%u] mem", tag, wanted);
        bad += CompareArena(what);
    }
    Sprinkle();
    return bad;
}

int Store6e9c60Case() { return StoreCase("store9c60", 0x006e9c60u); }
int Store6e8b60Case() { return StoreCase("store8b60", 0x006e8b60u); }

}  // namespace

NFS_DIFF_CASE(0x0041dd00, "FillThreeWordRecords", Fill41dd00Case);
NFS_DIFF_CASE(0x006dd990, "FillThreeWordRecords (0x6dd990)", Fill6dd990Case);
NFS_DIFF_CASE(0x0065d300, "Fill_65d300", Fill65d300Case);
NFS_DIFF_CASE(0x00706bd0, "FillElevenWordRecords", Fill706bd0Case);
NFS_DIFF_CASE(0x006ec150, "AssignFourWordRecords", Copy6ec150Case);
NFS_DIFF_CASE(0x00525b20, "Test_525b20", Test525b20Case);
NFS_DIFF_CASE(0x0056c5e0, "feDialogConfig_feDialogConfig", Construct56c5e0Case);
NFS_DIFF_CASE(0x0056d750, "Classify_56d750", Classify56d750Case);
NFS_DIFF_CASE(0x0056e010, "HashFor_56e010", HashFor56e010Case);
NFS_DIFF_CASE(0x005768a0, "CodeFor_5768a0", CodeFor5768a0Case);
NFS_DIFF_CASE(0x005769c0, "MapCode_5769c0", MapCode5769c0Case);
NFS_DIFF_CASE(0x00576c50, "Reserve_576c50", Reserve576c50Case);
NFS_DIFF_CASE(0x00581c20, "Reset_581c20", Reset581c20Case);
NFS_DIFF_CASE(0x005890f0, "Init_5890f0", Init5890f0Case);
NFS_DIFF_CASE(0x00592410, "Counterpart_592410", Counterpart592410Case);
NFS_DIFF_CASE(0x005951e0, "Construct_5951e0", Construct5951e0Case);
NFS_DIFF_CASE(0x005c8140, "Resolve_5c8140", Resolve5c8140Case);
NFS_DIFF_CASE(0x005db5e0, "CopyTriple_5db5e0", CopyTriple5db5e0Case);
NFS_DIFF_CASE(0x005de330, "PopCount_5de330", PopCount5de330Case);
NFS_DIFF_CASE(0x005e1780, "Advance_5e1780", Advance5e1780Case);
NFS_DIFF_CASE(0x0060b9d0, "PopEntriesAbove_60b9d0", PopEntries60b9d0Case);
NFS_DIFF_CASE(0x006211d0, "Construct_6211d0", Construct6211d0Case);
NFS_DIFF_CASE(0x006227d0, "Construct_6227d0", Construct6227d0Case);
NFS_DIFF_CASE(0x00650350, "LZDecompress", Decompress650350Case);
NFS_DIFF_CASE(0x00653b10, "Average_Record", PushSample653b10Case);
NFS_DIFF_CASE(0x00653bb0, "Average_Flush", FillSamples653bb0Case);
NFS_DIFF_CASE(0x006e9c60, "Store_6e9c60", Store6e9c60Case);
NFS_DIFF_CASE(0x006e8b60, "Store_6e9c60 (0x6e8b60)", Store6e8b60Case);
