#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom15.cpp — четырёх подмен пятнадцатой полосы:
// поворота точки кватернионом, поиска ключа в таблице, развёртки кватерниона
// из самого объекта в аффинную матрицу и переноса девяти коротких слов в три
// строки с разным масштабом.
//
// Наружу полоса не зовёт вовсе. Из образа берутся единица по 0x0089096C,
// одна миллионная по 0x00896ABC, четверть по 0x008910F0 и одна
// шестнадцатая по 0x008B493C.
//
// Что здесь надо проверить нарочно:
//
// **Ширина ответа у поиска.** Все четыре выхода оригинала кончаются на `fadd`
// или `fld` и сразу `ret 0x4` — 0x0065345E, 0x006534E0, 0x006534F5 и
// 0x00653524, — то есть ответ остаётся в st(0) во всю ширину регистра.
// Сравнивать его как `float` значит округлить обе стороны одинаково и не
// увидеть ничего; поэтому здесь свой `CompareWide` на десяти значащих байтах.
//
// **Полярность всех четырёх сравнений поиска.** Каждое стои́т маской 0x5:
// `jp` на 0x00653458, 0x0065346D и 0x006534B0, `jnp` на 0x006534A3. У первых
// трёх «больше», «равно» и «несравнимы» уходят одной веткой — это обычное
// `<`; у четвёртого ту же тройку оставляют на месте, и это тоже обычное `<`,
// только с не-числом, проходящим порог насквозь. Проверяется это ключом и
// таблицей, в которых стои́т не-число.
//
// **Округление посреди выражения.** У поворота точки семь величин из десяти
// оригинал кладёт в слоты кадра (0x0048DED9, 0x0048DEE2, 0x0048DEEB,
// 0x0048DEF6, 0x0048DEFE, 0x0048DF06, 0x0048DF0F) и три держит на стеке; у
// развёртки в слотах лежат восемь (0x00466B05, 0x00466B0C, 0x00466B14,
// 0x00466B1D, 0x00466B26, 0x00466B30, 0x00466B3A, 0x00466B43), а два
// последних произведения остаются широкими. Слышно это только на неудобных
// числах, поэтому решётка десятичных долей здесь обязательна.
//
// **Наложение приёмника на источник.** Поворот точки читает вектор из памяти
// заново под каждую составляющую и первую кладёт прежде, чем прочитает
// вектор во второй раз, — приёмник, лежащий поверх источника, у него меняет
// ответ. Перенос коротких слов, наоборот, читает колонку целиком до первой
// записи. Обе стороны проверяются приёмником вплотную, поверх и со сдвигом
// внутрь источника: полное совпадение адресов такую разницу не ловит.

namespace nfs::math {

void TurnPointByQuaternion(const void* quaternion, const void* vector,
                           void* result);
long double NFS_THISCALL LocateInKeyTable(const void* self, float key);
void NFS_THISCALL QuaternionSelfToAffine(const void* self, void* result);
void* NFS_THISCALL TransposePackedShortsScaled(const void* self, void* result);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareBool;
using ::nfs::diff::CompareWords;
using ::nfs::diff::kQuietValueCount;
using ::nfs::diff::kQuietValues;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::Twin;

// Один блок под все три указателя разом: только так проверяется наложение.
// Кватернион по 0x00, вектор по 0x40, приёмник по 0x80 (врозь), 0x40
// (поверх) или 0x44 (со сдвигом внутрь).
Twin<0x100> g_block;
Twin<0x40> g_keys;
Twin<0x20> g_object;

const float kPlain[] = {0.1f,  -0.3f,  0.35f, 0.7f,  0.75f, -2.5f,
                        1.0f,  -1.0f,  0.5f,  3.0f,  -7.5f, 0.0f,
                        0.9f,  1e-8f,  0.45f, 0.55f, 2.25f, 0.25f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

// Ответ поиска снимается во всю ширину регистра: сужение обеих сторон
// округлило бы нашу ровно так же, как её округлил GCC, и они сошлись бы.
int CompareWide(const char* what, unsigned index, long double ours,
                long double theirs) {
    char label[80];
    snprintf(label, sizeof label, "%s[%u]", what, index);
    return CompareWords(label, &ours, &theirs, 10);
}

// ------------------------------------------------------------- 0x0048DEC0

int TurnPointByQuaternionCase() {
    using Fn = void(const void*, const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0048dec0u);

    // Три раскладки приёмника: врозь, поверх вектора и со сдвигом на слово
    // внутрь него. Третья и есть та, что ловит разный порядок чтений.
    const unsigned kPlaces[] = {0x80, 0x40, 0x44};

    int bad = 0;
    char name[80];

    for (unsigned place = 0; place < 3; ++place) {
        for (unsigned base = 0; base < kPlainCount; ++base) {
            g_block.Fill(0xcd);
            for (unsigned part = 0; part < 4; ++part) {
                g_block.Seed(part * 4, kPlain[(base + part) % kPlainCount]);
                g_block.Seed(0x40 + part * 4,
                             kPlain[(base + part * 5 + 2) % kPlainCount]);
            }

            void* const mine =
                static_cast<char*>(g_block.Ours()) + kPlaces[place];
            void* const theirs =
                static_cast<char*>(g_block.Theirs()) + kPlaces[place];
            nfs::math::TurnPointByQuaternion(g_block.Ours(),
                                             static_cast<char*>(g_block.Ours()) +
                                                 0x40,
                                             mine);
            original(g_block.Theirs(),
                     static_cast<char*>(g_block.Theirs()) + 0x40, theirs);
            snprintf(name, sizeof name, "TurnPointByQuaternion[%u.%u]", place,
                     base);
            bad += g_block.Compare(name);
        }
    }

    // Особые значения по одному на прогон: по очереди в каждой составляющей
    // кватерниона и вектора.
    for (unsigned where = 0; where < 8; ++where) {
        for (unsigned base = 0; base < kValueCount; ++base) {
            g_block.Fill(0xcd);
            for (unsigned part = 0; part < 4; ++part) {
                g_block.Seed(part * 4, kPlain[(base + part) % kPlainCount]);
                g_block.Seed(0x40 + part * 4,
                             kPlain[(base + part * 3) % kPlainCount]);
            }
            g_block.Seed(where < 4 ? where * 4 : 0x40 + (where - 4) * 4,
                         kValues[base]);

            nfs::math::TurnPointByQuaternion(
                g_block.Ours(), static_cast<char*>(g_block.Ours()) + 0x40,
                static_cast<char*>(g_block.Ours()) + 0x80);
            original(g_block.Theirs(),
                     static_cast<char*>(g_block.Theirs()) + 0x40,
                     static_cast<char*>(g_block.Theirs()) + 0x80);
            snprintf(name, sizeof name, "TurnPointByQuaternion.special[%u.%u]",
                     where, base);
            bad += g_block.Compare(name);
        }
    }
    return bad;
}

// ------------------------------------------------------------- 0x00653440

// Разложить объект поиска: длина по 0x00, смещение ответа по 0x04, делитель
// по 0x0C, таблица по 0x10.
void SeedSearch(unsigned count, float base, float step) {
    g_object.Fill(0xcd);
    g_object.SeedWord(0x00, count);
    g_object.Seed(0x04, base);
    g_object.Seed(0x0c, step);
    g_object.SeedPointer(0x10, g_keys);
}

int LocateInKeyTableCase() {
    using Fn = long double NFS_THISCALL(const void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00653440u);

    // Возрастающая, убывающая и немонотонная строки: у первых двух смена
    // знака разности приходит один раз, у третьей — несколько.
    const float kRows[3][8] = {
        {0.0f, 1.0f, 2.0f, 3.5f, 4.25f, 6.0f, 9.0f, 12.5f},
        {12.5f, 9.0f, 6.0f, 4.25f, 3.5f, 2.0f, 1.0f, 0.0f},
        {1.0f, -0.5f, 2.25f, -3.0f, 0.35f, 0.7f, -1.0f, 5.0f},
    };

    // Ключи: точное попадание в каждый узел (ранний выход и выход по
    // индексу), попадание в пределах миллионной, между узлами (наклон),
    // до начала и за концом.
    const float kKeys[] = {
        0.0f,     1.0f,      2.0f,      3.5f,      12.5f,
        1.0000004f, 2.0000005f, 0.5f,    2.75f,     4.0f,
        -1.0f,    -100.0f,   100.0f,    -0.5f,     0.35f,
        5.0f,     -3.0f,     0.7f,      9.0f,      6.0f,
    };
    const unsigned kKeyCount = sizeof(kKeys) / sizeof(kKeys[0]);

    int bad = 0;
    unsigned label = 0;

    for (unsigned row = 0; row < 3; ++row) {
        for (unsigned count = 0; count <= 8; ++count) {
            for (unsigned key = 0; key < kKeyCount; ++key) {
                g_keys.Fill(0xcd);
                for (unsigned entry = 0; entry < 8; ++entry) {
                    g_keys.Seed(entry * 4, kRows[row][entry]);
                }
                SeedSearch(count, 0.25f, 4.0f);

                const long double mine =
                    nfs::math::LocateInKeyTable(g_object.Ours(), kKeys[key]);
                const long double theirs =
                    original(g_object.Theirs(), kKeys[key]);
                bad += CompareWide("LocateInKeyTable", label++, mine, theirs);
                bad += g_object.Compare("LocateInKeyTable");
                bad += g_keys.Compare("LocateInKeyTable");
            }
        }
    }

    // Особые значения: ключом и в каждом месте строки по очереди.
    for (unsigned where = 0; where < 6; ++where) {
        for (unsigned base = 0; base < kValueCount; ++base) {
            g_keys.Fill(0xcd);
            for (unsigned entry = 0; entry < 6; ++entry) {
                g_keys.Seed(entry * 4, kPlain[(base + entry) % kPlainCount]);
            }
            if (where != 0) { g_keys.Seed((where - 1) * 4, kValues[base]); }
            SeedSearch(6, -0.75f, 2.5f);

            const float key = where == 0 ? kValues[base] : 0.35f;
            const long double mine =
                nfs::math::LocateInKeyTable(g_object.Ours(), key);
            const long double theirs = original(g_object.Theirs(), key);
            bad += CompareWide("LocateInKeyTable.special", label++, mine,
                               theirs);
            bad += g_keys.Compare("LocateInKeyTable.special");
        }
    }

    // Неудобные делитель и смещение: они стоя́т в самом конце всех четырёх
    // выходов, и округление там видно только на них.
    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned key = 0; key < kKeyCount; ++key) {
            g_keys.Fill(0xcd);
            for (unsigned entry = 0; entry < 8; ++entry) {
                g_keys.Seed(entry * 4, kRows[0][entry]);
            }
            SeedSearch(8, kPlain[base],
                       kPlain[(base + 3) % kPlainCount] + 0.125f);

            const long double mine =
                nfs::math::LocateInKeyTable(g_object.Ours(), kKeys[key]);
            const long double theirs = original(g_object.Theirs(), kKeys[key]);
            bad += CompareWide("LocateInKeyTable.scale", label++, mine, theirs);
        }
    }
    return bad;
}

// ------------------------------------------------------------- 0x00466AF0

int QuaternionSelfToAffineCase() {
    using Fn = void NFS_THISCALL(const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00466af0u);

    // Кватернион по 0x00, матрица по 0x40 (врозь), 0x00 (поверх) или 0x04
    // (со сдвигом внутрь): все чтения оригинала стоя́т выше первой записи,
    // и наложение обязано быть безразличным.
    const unsigned kPlaces[] = {0x40, 0x00, 0x04};

    int bad = 0;
    char name[80];

    for (unsigned place = 0; place < 3; ++place) {
        for (unsigned base = 0; base < kPlainCount; ++base) {
            g_block.Fill(0xcd);
            for (unsigned part = 0; part < 4; ++part) {
                g_block.Seed(part * 4, kPlain[(base + part * 4) % kPlainCount]);
            }

            nfs::math::QuaternionSelfToAffine(
                g_block.Ours(),
                static_cast<char*>(g_block.Ours()) + kPlaces[place]);
            original(g_block.Theirs(),
                     static_cast<char*>(g_block.Theirs()) + kPlaces[place]);
            snprintf(name, sizeof name, "QuaternionSelfToAffine[%u.%u]", place,
                     base);
            bad += g_block.Compare(name);
        }
    }

    for (unsigned where = 0; where < 4; ++where) {
        for (unsigned base = 0; base < kValueCount; ++base) {
            g_block.Fill(0xcd);
            for (unsigned part = 0; part < 4; ++part) {
                g_block.Seed(part * 4, kPlain[(base + part) % kPlainCount]);
            }
            g_block.Seed(where * 4, kValues[base]);

            nfs::math::QuaternionSelfToAffine(
                g_block.Ours(), static_cast<char*>(g_block.Ours()) + 0x40);
            original(g_block.Theirs(),
                     static_cast<char*>(g_block.Theirs()) + 0x40);
            snprintf(name, sizeof name,
                     "QuaternionSelfToAffine.special[%u.%u]", where, base);
            bad += g_block.Compare(name);
        }
    }
    return bad;
}

// ------------------------------------------------------------- 0x0073D1B0

int TransposePackedShortsScaledCase() {
    using Fn = void* NFS_THISCALL(const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0073d1b0u);

    const short kWords[] = {0,      1,     -1,     2,      -2,    0x7fff,
                            static_cast<short>(0x8000), 0x0100, -0x0100,
                            0x1234, -0x4321, 100,   -100,   0x3fff};
    const unsigned kWordCount = sizeof(kWords) / sizeof(kWords[0]);

    // Источник по 0x00 (восемнадцать байт), приёмник по 0x40 (врозь), 0x00
    // (поверх) или 0x08 (со сдвигом внутрь источника).
    const unsigned kPlaces[] = {0x40, 0x00, 0x08};

    int bad = 0;
    char name[80];

    for (unsigned place = 0; place < 3; ++place) {
        for (unsigned base = 0; base < kWordCount; ++base) {
            for (unsigned step = 1; step < 4; ++step) {
                g_block.Fill(0xa5);
                for (unsigned word = 0; word < 9; ++word) {
                    g_block.SeedShort(
                        word * 2, kWords[(base + word * step) % kWordCount]);
                }

                void* const mine =
                    static_cast<char*>(g_block.Ours()) + kPlaces[place];
                void* const theirs =
                    static_cast<char*>(g_block.Theirs()) + kPlaces[place];
                void* const back =
                    nfs::math::TransposePackedShortsScaled(g_block.Ours(),
                                                           mine);
                void* const backTheirs =
                    original(g_block.Theirs(), theirs);
                snprintf(name, sizeof name,
                         "TransposePackedShortsScaled[%u.%u.%u]", place, base,
                         step);
                bad += CompareBool(name, 0, back == mine, backTheirs == theirs);
                bad += g_block.Compare(name);
            }
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0048dec0, "TurnPointByQuaternion", TurnPointByQuaternionCase);
NFS_DIFF_CASE(0x00653440, "LocateInKeyTable", LocateInKeyTableCase);
NFS_DIFF_CASE(0x00466af0, "QuaternionSelfToAffine", QuaternionSelfToAffineCase);
NFS_DIFF_CASE(0x0073d1b0, "TransposePackedShortsScaled",
              TransposePackedShortsScaledCase);
