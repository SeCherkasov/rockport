#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "game/string/byte_string.h"

// Разборы тринадцатой партии. Взято то, что считает по своим аргументам или
// по данным, лежащим в образе; функции, которым нужен рантайм-глобал из
// неинициализированной части (0x0099222C, 0x009C218C, 0x0091D904, 0x009885D0)
// или импорт, сюда не попали — стенд переносит только те байты секций, что
// есть в файле.
//
// Хеш-таблица 0x0090DD48 и её счётчики 0x0090DD00 в файле есть и обнулены,
// поэтому цепочку проверить можно; разбор восстанавливает обе области перед
// каждым прогоном, иначе вторая сторона увидит следы первой.

namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
void TransformVector_401670(const void* vector, const void* matrix, void* out);
float InverseLerp_401ae0(float value, float low, float high);
}  // namespace nfs::math

namespace nfs::frontend {
void* NFS_THISCALL RecordAt_56dbe0(void* self, int index);
void* NFS_THISCALL RecordAt_56f100(void* self, unsigned char index);
void* NFS_THISCALL RecordAt_56f120(void* self, unsigned char index);
void* NFS_THISCALL FindRecord_56ecc0(void* self, unsigned key);
bool Matches_514da0(const void* object, const void* expected);
unsigned NFS_THISCALL IndexOf_586ca0(void* self, const void* wanted);
bool NFS_THISCALL TestOrClaim_5dca70(void* self, unsigned key, unsigned mask);
void NFS_THISCALL Push_56e300(void* self, void* value);
void NFS_THISCALL Construct_5881c0(void* self, void* first, void* second);
}  // namespace nfs::frontend

namespace nfs::net {
void* FieldAt8cc_847b60(const void* object);
void* Dereference_83e2e0(void*, void** cell);
void* ElementAt_83e3b0(const void* container, int index);
}  // namespace nfs::net

namespace nfs::anim {
void* NFS_THISCALL FindByField_44a670(void* self, const void* wanted);
}  // namespace nfs::anim

namespace nfs::file {
void* FindSorted_4fb210(unsigned key, void* base, int count, unsigned offset,
                        unsigned stride);
void NFS_THISCALL Chain_45d600(void* node, unsigned key, void* second,
                               void* third);
}  // namespace nfs::file

namespace nfs::memory {
void NFS_THISCALL Release_45f2e0(void* self, void* block);
}  // namespace nfs::memory

namespace nfs::lua {
void WriteZeroTag_605eb0(void* stream);
void WriteTag3_605ed0(void* stream, unsigned payload);
}  // namespace nfs::lua

namespace nfs::audio {
void NFS_THISCALL Construct_4b02b0(void* self, void* first, void* second,
                                   int milliseconds, void* fourth);
}  // namespace nfs::audio

namespace {

// Байтовые узоры: заполнять буферы нулями — значит не заметить, что поле не
// записано вовсе.
void Fill(void* buffer, unsigned bytes, unsigned char seed) {
    unsigned char* out = static_cast<unsigned char*>(buffer);
    for (unsigned i = 0; i < bytes; ++i) {
        out[i] = static_cast<unsigned char>(seed + i * 7u);
    }
}

// --------------------------------------------------------- матрица 4x4 ----

int CopyMatrixCase() {
    using Fn = void(void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00444fe0);

    static const float kValues[16] = {
        1.0f, -2.5f, 3.25e30f, -0.0f,
        0.0f, 1e-38f, 16777217.0f, -1.0f,
        3.14159f, -1e-45f, 2.0f, 0.5f,
        1e38f, -3.5f, 0.125f, 7.0f,
    };

    int bad = 0;
    float ours[16], theirs[16];
    Fill(ours, sizeof(ours), 0x5a);
    Fill(theirs, sizeof(theirs), 0x5a);
    nfs::math::CopyMatrix4x4_444fe0(ours, kValues);
    original(theirs, kValues);
    bad += nfs::diff::CompareWords("matrix copy", ours, theirs, sizeof(ours));

    // Вызов на месте: оригинал вычитывает строку целиком до первой записи,
    // так что источник и приёмник могут совпасть.
    float self_a[16], self_b[16];
    memcpy(self_a, kValues, sizeof(kValues));
    memcpy(self_b, kValues, sizeof(kValues));
    nfs::math::CopyMatrix4x4_444fe0(self_a, self_a);
    original(self_b, self_b);
    bad += nfs::diff::CompareWords("matrix in place", self_a, self_b,
                                   sizeof(self_a));

    // Приёмник на строку выше источника — перекрытие между строками.
    float slide_a[20], slide_b[20];
    for (unsigned i = 0; i < 20; ++i) {
        slide_a[i] = slide_b[i] = static_cast<float>(i) * 1.5f - 3.0f;
    }
    nfs::math::CopyMatrix4x4_444fe0(slide_a, slide_a + 4);
    original(slide_b, slide_b + 4);
    bad += nfs::diff::CompareWords("matrix overlap", slide_a, slide_b,
                                   sizeof(slide_a));
    return bad;
}

// ------------------------------------------------------------- вектор ----

int TransformVectorCase() {
    using Fn = void(const void*, const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00401670);

    static const float kMatrix[12] = {
        0.5f, -1.25f, 3.0f, 0.0f,
        2.0f, 0.125f, -7.5f, 0.0f,
        -0.75f, 1e20f, 1e-20f, 0.0f,
    };
    static const float kVectors[][3] = {
        {1.0f, 2.0f, 3.0f},
        {0.0f, 0.0f, 0.0f},
        {-0.0f, 1e-30f, 1e30f},
        {1e20f, -1e20f, 1.0f},
        {0.1f, 0.2f, 0.3f},
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kVectors) / sizeof(kVectors[0]); ++i) {
        float ours[3], theirs[3];
        nfs::math::TransformVector_401670(kVectors[i], kMatrix, ours);
        original(kVectors[i], kMatrix, theirs);
        char what[64];
        snprintf(what, sizeof(what), "transform[%u]", i);
        bad += nfs::diff::CompareFloats(what, ours, theirs, 3);

        // На месте: выход совпадает со входом.
        float a[3], b[3];
        memcpy(a, kVectors[i], sizeof(a));
        memcpy(b, kVectors[i], sizeof(b));
        nfs::math::TransformVector_401670(a, kMatrix, a);
        original(b, kMatrix, b);
        snprintf(what, sizeof(what), "transform in place[%u]", i);
        bad += nfs::diff::CompareFloats(what, a, b, 3);
    }
    return bad;
}

// --------------------------------------------------------- inverse lerp ----

int InverseLerpCase() {
    using Fn = float(float, float, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00401ae0);

    static const float kRuns[][3] = {
        {5.0f, 0.0f, 10.0f},        // середина
        {0.0f, 0.0f, 1.0f},         // нижняя граница
        {1.0f, 0.0f, 1.0f},         // верхняя граница
        {-5.0f, 0.0f, 10.0f},       // зажим снизу
        {50.0f, 0.0f, 10.0f},       // зажим сверху
        {1.0f, 2.0f, 2.0f},         // нулевой размах
        {1.0f, 2.0f, 2.0000005f},   // размах ровно у эпсилона
        {1.0f, 2.0f, 2.0000021f},   // размах чуть выше эпсилона
        {1.0f, 5.0f, 2.0f},         // перевёрнутый размах
        {1e30f, -1e30f, 1e30f},     // предельные значения
        {0.3f, 0.1f, 0.7f},         // дробное
        {1e-40f, 0.0f, 1e-38f},     // денормализованные
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kRuns) / sizeof(kRuns[0]); ++i) {
        const float ours = nfs::math::InverseLerp_401ae0(
            kRuns[i][0], kRuns[i][1], kRuns[i][2]);
        const float theirs = original(kRuns[i][0], kRuns[i][1], kRuns[i][2]);
        char what[64];
        snprintf(what, sizeof(what), "inverse lerp[%u]", i);
        bad += nfs::diff::CompareFloats(what, &ours, &theirs, 1);
    }
    return bad;
}

// ------------------------------------------------------ адресация записей ----

int RecordAtCase() {
    using SignedFn = void* NFS_THISCALL(void*, int);
    using ByteFn = void* NFS_THISCALL(void*, unsigned char);
    SignedFn* const original56dbe0 = nfs::OriginalAt<SignedFn>(0x0056dbe0);
    ByteFn* const original56f100 = nfs::OriginalAt<ByteFn>(0x0056f100);
    ByteFn* const original56f120 = nfs::OriginalAt<ByteFn>(0x0056f120);

    int bad = 0;
    unsigned char object[0x10000];
    Fill(object, sizeof(object), 0x11);
    // Индекс-заместитель для 0x0056DBE0 и метка занятости для 0x0056F120.
    *reinterpret_cast<int*>(object + 0x18) = 4;

    static const int kIndexes[] = {0, 1, 5, 10, 11, 12, 100, -1};
    for (unsigned i = 0; i < sizeof(kIndexes) / sizeof(kIndexes[0]); ++i) {
        const void* const ours =
            nfs::frontend::RecordAt_56dbe0(object, kIndexes[i]);
        const void* const theirs = original56dbe0(object, kIndexes[i]);
        char what[64];
        snprintf(what, sizeof(what), "record24[%d]", kIndexes[i]);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
    }

    static const unsigned char kBytes[] = {0, 1, 0x4a, 0x4b, 0x4c, 0x19,
                                           0x1a, 0xff};
    for (unsigned i = 0; i < sizeof(kBytes) / sizeof(kBytes[0]); ++i) {
        const void* a = nfs::frontend::RecordAt_56f100(object, kBytes[i]);
        const void* b = original56f100(object, kBytes[i]);
        char what[64];
        snprintf(what, sizeof(what), "record408[%u]", kBytes[i]);
        bad += nfs::diff::CompareWords(what, &a, &b, sizeof(a));
    }

    // Первый байт записи решает, свободна ли она: и 0xFF, и не 0xFF.
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (unsigned char index = 0; index < 0x1a; ++index) {
            object[0x8728 + index * 0x38] = pass ? 0xff : 0x20;
        }
        for (unsigned i = 0; i < sizeof(kBytes) / sizeof(kBytes[0]); ++i) {
            const void* a = nfs::frontend::RecordAt_56f120(object, kBytes[i]);
            const void* b = original56f120(object, kBytes[i]);
            char what[64];
            snprintf(what, sizeof(what), "record56[%u,%u]", pass, kBytes[i]);
            bad += nfs::diff::CompareWords(what, &a, &b, sizeof(a));
        }
    }
    return bad;
}

int FindRecordCase() {
    using Fn = void* NFS_THISCALL(void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x0056ecc0);

    int bad = 0;
    unsigned char table[0xc8 * 0x14];
    Fill(table, sizeof(table), 0x33);
    for (unsigned i = 0; i < 0xc8; ++i) {
        *reinterpret_cast<unsigned*>(table + i * 0x14) = 0x1000u + i;
    }

    // Первая запись, средняя, последняя, отсутствующая.
    static const unsigned kKeys[] = {0x1000u, 0x1064u, 0x10c7u, 0x9999u, 0u};
    for (unsigned i = 0; i < sizeof(kKeys) / sizeof(kKeys[0]); ++i) {
        const void* a = nfs::frontend::FindRecord_56ecc0(table, kKeys[i]);
        const void* b = original(table, kKeys[i]);
        char what[64];
        snprintf(what, sizeof(what), "find record[%u]", i);
        bad += nfs::diff::CompareWords(what, &a, &b, sizeof(a));
    }
    return bad;
}

// ------------------------------------------------------- мелкие выборки ----

int SmallAccessorsCase() {
    using FieldFn = void*(const void*);
    using CellFn = void*(void*, void**);
    using ElementFn = void*(const void*, int);
    using MatchFn = bool(const void*, const void*);

    int bad = 0;
    unsigned char object[0x1000];
    Fill(object, sizeof(object), 0x77);

    const void* a = nfs::net::FieldAt8cc_847b60(object);
    const void* b = nfs::OriginalAt<FieldFn>(0x00847b60)(object);
    bad += nfs::diff::CompareWords("field 0x8cc", &a, &b, sizeof(a));

    void* cell = object;
    void** cells[] = {&cell, nullptr};
    for (unsigned i = 0; i < 2; ++i) {
        const void* x = nfs::net::Dereference_83e2e0(object, cells[i]);
        const void* y = nfs::OriginalAt<CellFn>(0x0083e2e0)(object, cells[i]);
        char what[64];
        snprintf(what, sizeof(what), "dereference[%u]", i);
        bad += nfs::diff::CompareWords(what, &x, &y, sizeof(x));
    }

    // Контейнер: счётчик на +0x18, таблица указателей на +0x40, каждый из
    // которых указывает на ячейку с ответом.
    unsigned char container[0x60];
    unsigned targets[4] = {0x1111u, 0x2222u, 0x3333u, 0x4444u};
    void* table[4] = {&targets[0], &targets[1], &targets[2], &targets[3]};
    Fill(container, sizeof(container), 0x21);
    *reinterpret_cast<int*>(container + 0x18) = 4;
    *reinterpret_cast<void***>(container + 0x40) = table;

    static const int kIndexes[] = {0, 1, 3, 4, 100, -1};
    for (unsigned i = 0; i < sizeof(kIndexes) / sizeof(kIndexes[0]); ++i) {
        const void* x = nfs::net::ElementAt_83e3b0(container, kIndexes[i]);
        const void* y =
            nfs::OriginalAt<ElementFn>(0x0083e3b0)(container, kIndexes[i]);
        char what[64];
        snprintf(what, sizeof(what), "element[%d]", kIndexes[i]);
        bad += nfs::diff::CompareWords(what, &x, &y, sizeof(x));
    }
    const void* nothing_a = nfs::net::ElementAt_83e3b0(nullptr, 0);
    const void* nothing_b = nfs::OriginalAt<ElementFn>(0x0083e3b0)(nullptr, 0);
    bad += nfs::diff::CompareWords("element null", &nothing_a, &nothing_b,
                                   sizeof(nothing_a));

    // Совпадение по +0x54 -> +0x30.
    unsigned char holder[0x60], member[0x40];
    Fill(holder, sizeof(holder), 0x40);
    Fill(member, sizeof(member), 0x60);
    void* const expected = &table[2];
    *reinterpret_cast<void**>(holder + 0x54) = member;
    *reinterpret_cast<void**>(member + 0x30) = expected;

    const void* const others[] = {expected, &table[1], nullptr};
    for (unsigned i = 0; i < 3; ++i) {
        const bool x = nfs::frontend::Matches_514da0(holder, others[i]);
        const bool y = nfs::OriginalAt<MatchFn>(0x00514da0)(holder, others[i]);
        char what[64];
        snprintf(what, sizeof(what), "matches[%u]", i);
        bad += nfs::diff::CompareWords(what, &x, &y, sizeof(x));
    }
    *reinterpret_cast<void**>(holder + 0x54) = nullptr;
    const bool x = nfs::frontend::Matches_514da0(holder, expected);
    const bool y = nfs::OriginalAt<MatchFn>(0x00514da0)(holder, expected);
    bad += nfs::diff::CompareWords("matches no member", &x, &y, sizeof(x));
    const bool nx = nfs::frontend::Matches_514da0(nullptr, expected);
    const bool ny = nfs::OriginalAt<MatchFn>(0x00514da0)(nullptr, expected);
    bad += nfs::diff::CompareWords("matches null", &nx, &ny, sizeof(nx));
    return bad;
}

// ------------------------------------------------------------- списки ----

// Узлы связаны через второе слово, а указатели смотрят на это слово, а не на
// начало узла — отсюда вычитание четырёх у обеих сторон.
struct Node {
    void* payload;   // +0x0, у 0x0044A670 поле +0xC отсчитывается отсюда
    void* next;      // +0x4 — то, на что указывают ссылки
    void* spare;     // +0x8
    void* keyed;     // +0xC
};

int ListWalkCase() {
    using IndexFn = unsigned NFS_THISCALL(void*, const void*);
    using FindFn = void* NFS_THISCALL(void*, const void*);
    IndexFn* const original586ca0 = nfs::OriginalAt<IndexFn>(0x00586ca0);
    FindFn* const original44a670 = nfs::OriginalAt<FindFn>(0x0044a670);

    int bad = 0;
    unsigned char object[0x40];
    Fill(object, sizeof(object), 0x05);

    Node nodes[3];
    unsigned marks[4] = {0xa1u, 0xb2u, 0xc3u, 0xd4u};
    for (unsigned i = 0; i < 3; ++i) {
        nodes[i].payload = nullptr;
        nodes[i].spare = nullptr;
        nodes[i].keyed = &marks[i];
    }
    // Кольцо: голова -> 0 -> 1 -> 2 -> голова, ссылки на поле +0x4.
    void** const head10 = reinterpret_cast<void**>(object + 0x10);
    nodes[0].next = &nodes[1].next;
    nodes[1].next = &nodes[2].next;
    nodes[2].next = head10;
    *head10 = &nodes[0].next;

    const void* const wanted[] = {&nodes[0], &nodes[1], &nodes[2], object};
    for (unsigned i = 0; i < 4; ++i) {
        const unsigned p = nfs::frontend::IndexOf_586ca0(object, wanted[i]);
        const unsigned q = original586ca0(object, wanted[i]);
        char what[64];
        snprintf(what, sizeof(what), "index of[%u]", i);
        bad += nfs::diff::CompareWords(what, &p, &q, sizeof(p));
    }
    // Пустой список: голова указывает на собственное поле.
    *head10 = head10;
    const unsigned e1 = nfs::frontend::IndexOf_586ca0(object, &nodes[0]);
    const unsigned e2 = original586ca0(object, &nodes[0]);
    bad += nfs::diff::CompareWords("index of empty", &e1, &e2, sizeof(e1));

    // Тот же обход, но список на +0x4 и поиск по полю +0xC.
    void** const head4 = reinterpret_cast<void**>(object + 4);
    nodes[2].next = head4;
    *head4 = &nodes[0].next;
    const void* const keys[] = {&marks[0], &marks[1], &marks[2], &marks[3]};
    for (unsigned i = 0; i < 4; ++i) {
        const void* p = nfs::anim::FindByField_44a670(object, keys[i]);
        const void* q = original44a670(object, keys[i]);
        char what[64];
        snprintf(what, sizeof(what), "find by field[%u]", i);
        bad += nfs::diff::CompareWords(what, &p, &q, sizeof(p));
    }
    *head4 = head4;
    const void* f1 = nfs::anim::FindByField_44a670(object, &marks[0]);
    const void* f2 = original44a670(object, &marks[0]);
    bad += nfs::diff::CompareWords("find by field empty", &f1, &f2, sizeof(f1));
    return bad;
}

// ---------------------------------------------------------- таблицы бит ----

int TestOrClaimCase() {
    using Fn = bool NFS_THISCALL(void*, unsigned, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x005dca70);

    int bad = 0;
    // (число записей, ключ, маска, сколько записей занято)
    static const unsigned kRuns[][4] = {
        {4u, 0x11u, 0xffu, 4u},     // найден первый
        {4u, 0x33u, 0x0fu, 4u},     // найден третий
        {4u, 0x99u, 0xffu, 2u},     // свободный слот занимается
        {4u, 0x99u, 0xffu, 4u},     // таблица полна — запись за концом
        {0u, 0x11u, 0xffu, 0u},     // пустая таблица
        {4u, 0x22u, 0x00u, 4u},     // нулевая маска
    };

    for (unsigned r = 0; r < sizeof(kRuns) / sizeof(kRuns[0]); ++r) {
        // Запас на запись за концом: оригинал туда пишет, и это надо
        // сравнивать, а не ловить как порчу чужой памяти.
        unsigned char ours[0x40 + 0x10 + 0x10];
        unsigned char theirs[sizeof(ours)];
        unsigned char self_a[0x40], self_b[0x40];

        for (unsigned pass = 0; pass < 2; ++pass) {
            unsigned char* const records = pass ? theirs : ours;
            unsigned char* const self = pass ? self_b : self_a;
            Fill(records, sizeof(ours), 0x88);
            Fill(self, 0x40, 0x0c);
            for (unsigned i = 0; i < 4; ++i) {
                const bool used = i < kRuns[r][3];
                *reinterpret_cast<unsigned*>(records + i * 0x10) =
                    used ? 0x11u * (i + 1) : 0u;
                *reinterpret_cast<unsigned*>(records + i * 0x10 + 4) =
                    0x0fu << i;
            }
            *reinterpret_cast<unsigned*>(self) = kRuns[r][0];
            *reinterpret_cast<unsigned char**>(self + 0x3c) = records;
        }

        const bool a = nfs::frontend::TestOrClaim_5dca70(self_a, kRuns[r][1],
                                                        kRuns[r][2]);
        const bool b = original(self_b, kRuns[r][1], kRuns[r][2]);
        char what[64];
        snprintf(what, sizeof(what), "claim[%u]", r);
        bad += nfs::diff::CompareWords(what, &a, &b, sizeof(a));
        snprintf(what, sizeof(what), "claim records[%u]", r);
        bad += nfs::diff::CompareWords(what, ours, theirs, sizeof(ours));
    }
    return bad;
}

// ------------------------------------------------------- бинарный поиск ----

int FindSortedCase() {
    using Fn = void*(unsigned, void*, int, unsigned, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x004fb210);

    int bad = 0;
    const unsigned stride = 0x18;
    const unsigned offset = 0x8;
    unsigned char table[16 * 0x18];
    Fill(table, sizeof(table), 0x44);
    // Отсортированные ключи с повторами — чтобы откат назад отработал.
    static const unsigned kKeys[16] = {
        1u, 3u, 3u, 3u, 5u, 7u, 9u, 9u,
        11u, 13u, 15u, 15u, 15u, 15u, 17u, 19u,
    };
    for (unsigned i = 0; i < 16; ++i) {
        *reinterpret_cast<unsigned*>(table + i * stride + offset) = kKeys[i];
    }

    static const unsigned kWanted[] = {1u, 3u, 5u, 9u, 15u, 19u, 0u, 4u, 20u};
    for (unsigned i = 0; i < sizeof(kWanted) / sizeof(kWanted[0]); ++i) {
        const void* a =
            nfs::file::FindSorted_4fb210(kWanted[i], table, 16, offset,
                                             stride);
        const void* b = original(kWanted[i], table, 16, offset, stride);
        char what[64];
        snprintf(what, sizeof(what), "sorted[%u]", kWanted[i]);
        bad += nfs::diff::CompareWords(what, &a, &b, sizeof(a));
    }

    // Отказы: пустая база, неположительный счётчик, поле не влезает в запись.
    struct { unsigned key; void* base; int count; unsigned off; unsigned st; }
    const kRefusals[] = {
        {3u, nullptr, 16, offset, stride},
        {3u, table, 0, offset, stride},
        {3u, table, -1, offset, stride},
        {3u, table, 16, stride - 3u, stride},
        {3u, table, 1, offset, stride},
    };
    for (unsigned i = 0; i < sizeof(kRefusals) / sizeof(kRefusals[0]); ++i) {
        const void* a = nfs::file::FindSorted_4fb210(
            kRefusals[i].key, kRefusals[i].base, kRefusals[i].count,
            kRefusals[i].off, kRefusals[i].st);
        const void* b = original(kRefusals[i].key, kRefusals[i].base,
                                 kRefusals[i].count, kRefusals[i].off,
                                 kRefusals[i].st);
        char what[64];
        snprintf(what, sizeof(what), "sorted refusal[%u]", i);
        bad += nfs::diff::CompareWords(what, &a, &b, sizeof(a));
    }
    return bad;
}

// ---------------------------------------------------------- запись полей ----

int FieldWritersCase() {
    using PushFn = void NFS_THISCALL(void*, void*);
    using StreamFn = void(void*);
    using TagFn = void(void*, unsigned);

    int bad = 0;
    unsigned char ours[0x80], theirs[0x80];
    void* const value = &ours[0x40];

    Fill(ours, sizeof(ours), 0x30);
    Fill(theirs, sizeof(theirs), 0x30);
    nfs::frontend::Push_56e300(ours, value);
    nfs::OriginalAt<PushFn>(0x0056e300)(theirs, value);
    bad += nfs::diff::CompareWords("push", ours, theirs, sizeof(ours));

    Fill(ours, sizeof(ours), 0x50);
    Fill(theirs, sizeof(theirs), 0x50);
    unsigned char block_a[0x20], block_b[0x20];
    Fill(block_a, sizeof(block_a), 0x90);
    Fill(block_b, sizeof(block_b), 0x90);
    *reinterpret_cast<void**>(ours + 0x10) = &ours[0x60];
    *reinterpret_cast<void**>(theirs + 0x10) = &theirs[0x60];
    *reinterpret_cast<int*>(ours + 0x18) = 7;
    *reinterpret_cast<int*>(theirs + 0x18) = 7;
    nfs::memory::Release_45f2e0(ours, block_a);
    nfs::OriginalAt<PushFn>(0x0045f2e0)(theirs, block_b);
    // Голова свободного списка — свой адрес у каждой стороны, поэтому поле
    // +0x10 сравнивается смещением, а не значением.
    const unsigned off_a = static_cast<unsigned>(
        *reinterpret_cast<unsigned char**>(ours + 0x10) - block_a);
    const unsigned off_b = static_cast<unsigned>(
        *reinterpret_cast<unsigned char**>(theirs + 0x10) - block_b);
    bad += nfs::diff::CompareWords("release head", &off_a, &off_b,
                                   sizeof(off_a));
    bad += nfs::diff::CompareWords("release count", ours + 0x18,
                                   theirs + 0x18, 4);
    const unsigned link_a = static_cast<unsigned>(
        *reinterpret_cast<unsigned char**>(block_a) - ours);
    const unsigned link_b = static_cast<unsigned>(
        *reinterpret_cast<unsigned char**>(block_b) - theirs);
    bad += nfs::diff::CompareWords("release link", &link_a, &link_b,
                                   sizeof(link_a));

    // Поток команд: тег без полезной нагрузки и тег 3 с одним словом.
    for (unsigned kind = 0; kind < 2; ++kind) {
        unsigned char stream_a[0x40], stream_b[0x40];
        unsigned char state_a[0x10], state_b[0x10];
        Fill(stream_a, sizeof(stream_a), 0x6a);
        Fill(stream_b, sizeof(stream_b), 0x6a);
        Fill(state_a, sizeof(state_a), 0x1d);
        Fill(state_b, sizeof(state_b), 0x1d);
        *reinterpret_cast<unsigned char**>(state_a + 8) = stream_a + 0x10;
        *reinterpret_cast<unsigned char**>(state_b + 8) = stream_b + 0x10;

        if (kind == 0) {
            nfs::lua::WriteZeroTag_605eb0(state_a);
            nfs::OriginalAt<StreamFn>(0x00605eb0)(state_b);
        } else {
            nfs::lua::WriteTag3_605ed0(state_a, 0xfeedfaceu);
            nfs::OriginalAt<TagFn>(0x00605ed0)(state_b, 0xfeedfaceu);
        }
        char what[64];
        snprintf(what, sizeof(what), "stream bytes[%u]", kind);
        bad += nfs::diff::CompareWords(what, stream_a, stream_b,
                                       sizeof(stream_a));
        const unsigned cursor_a = static_cast<unsigned>(
            *reinterpret_cast<unsigned char**>(state_a + 8) - stream_a);
        const unsigned cursor_b = static_cast<unsigned>(
            *reinterpret_cast<unsigned char**>(state_b + 8) - stream_b);
        snprintf(what, sizeof(what), "stream cursor[%u]", kind);
        bad += nfs::diff::CompareWords(what, &cursor_a, &cursor_b,
                                       sizeof(cursor_a));
    }
    return bad;
}

// -------------------------------------------------------- хеш-цепочка ----

int ChainCase() {
    using Fn = void NFS_THISCALL(void*, unsigned, void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045d600);

    void** const heads = reinterpret_cast<void**>(0x0090dd48u);
    unsigned char* const counts = reinterpret_cast<unsigned char*>(0x0090dd00u);

    int bad = 0;
    // Ключи, чьи свёртки садятся и в разные корзины, и в одну.
    static const unsigned kKeys[] = {
        0u, 1u, 0x40u, 0x1041u, 0xffffffffu, 0xdeadbeefu, 0x12345678u,
    };

    for (unsigned i = 0; i < sizeof(kKeys) / sizeof(kKeys[0]); ++i) {
        unsigned char node_a[0x20], node_b[0x20];
        void* const second = &node_a[0x18];
        void* const third = &node_b[0x18];

        // Каждая сторона видит одну и ту же исходную таблицу.
        for (unsigned pass = 0; pass < 2; ++pass) {
            for (unsigned bucket = 0; bucket < 64; ++bucket) {
                heads[bucket] = nullptr;
                counts[bucket] = static_cast<unsigned char>(bucket);
            }
            if (pass == 0) {
                Fill(node_a, sizeof(node_a), 0x70);
                nfs::file::Chain_45d600(node_a, kKeys[i], second, third);
            } else {
                Fill(node_b, sizeof(node_b), 0x70);
                original(node_b, kKeys[i], second, third);
            }
            // Снять корзину, в которую попал узел, сразу после прогона.
            static unsigned recorded_bucket[2];
            static unsigned char recorded_count[2];
            for (unsigned bucket = 0; bucket < 64; ++bucket) {
                if (heads[bucket] != nullptr) {
                    recorded_bucket[pass] = bucket;
                    recorded_count[pass] = counts[bucket];
                }
            }
            if (pass == 1) {
                char what[64];
                snprintf(what, sizeof(what), "chain bucket[%u]", i);
                bad += nfs::diff::CompareWords(what, &recorded_bucket[0],
                                               &recorded_bucket[1],
                                               sizeof(recorded_bucket[0]));
                snprintf(what, sizeof(what), "chain count[%u]", i);
                bad += nfs::diff::CompareWords(what, &recorded_count[0],
                                               &recorded_count[1],
                                               sizeof(recorded_count[0]));
                snprintf(what, sizeof(what), "chain node[%u]", i);
                bad += nfs::diff::CompareWords(what, node_a + 4, node_b + 4,
                                               0x1c - 4);
            }
        }
    }

    for (unsigned bucket = 0; bucket < 64; ++bucket) {
        heads[bucket] = nullptr;
        counts[bucket] = 0;
    }
    return bad;
}

// ------------------------------------------------------------ раскладки ----

int ConstructCase() {
    using TwoFn = void NFS_THISCALL(void*, void*, void*);
    using TimerFn = void NFS_THISCALL(void*, void*, void*, int, void*);

    int bad = 0;
    unsigned char ours[0x40], theirs[0x40];
    void* const first = &ours[0x30];
    void* const second = &theirs[0x30];

    Fill(ours, sizeof(ours), 0x13);
    Fill(theirs, sizeof(theirs), 0x13);
    nfs::frontend::Construct_5881c0(ours, first, second);
    nfs::OriginalAt<TwoFn>(0x005881c0)(theirs, first, second);
    bad += nfs::diff::CompareWords("construct 5881c0", ours, theirs,
                                   sizeof(ours));

    // Миллисекунды: ноль, отрицательные, обычные и такие, что произведение
    // с 0.001 не представимо точно.
    static const int kMilliseconds[] = {0, 1, -1, 1000, 7, 33, -5000,
                                        0x7fffffff, 16777217};
    for (unsigned i = 0; i < sizeof(kMilliseconds) / sizeof(kMilliseconds[0]);
         ++i) {
        Fill(ours, sizeof(ours), 0x27);
        Fill(theirs, sizeof(theirs), 0x27);
        nfs::audio::Construct_4b02b0(ours, first, second,
                                        kMilliseconds[i], second);
        nfs::OriginalAt<TimerFn>(0x004b02b0)(theirs, first, second,
                                             kMilliseconds[i], second);
        char what[64];
        snprintf(what, sizeof(what), "construct 4b02b0[%d]",
                 kMilliseconds[i]);
        bad += nfs::diff::CompareWords(what, ours, theirs, sizeof(ours));
    }
    return bad;
}

// -------------------------------------------------------------- строки ----

int StringCase() {
    using LenFn = unsigned(const char*);
    using CopyFn = int(char*, int, const char*);
    LenFn* const originalLen = nfs::OriginalAt<LenFn>(0x007d0cd0);
    CopyFn* const originalCopy = nfs::OriginalAt<CopyFn>(0x0083a630);

    static const char* const kTexts[] = {
        "", "a", "ab", "abc", "abcd", "abcde", "abcdef", "abcdefg",
        "abcdefgh", "abcdefghi",
        "a string long enough to cross several four-byte words in the scan",
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kTexts) / sizeof(kTexts[0]); ++i) {
        // Со сдвигом, чтобы попасть на каждое выравнивание входа.
        char padded[96];
        for (unsigned shift = 0; shift < 4; ++shift) {
            memset(padded, 0x7f, sizeof(padded));
            char* const text = padded + 8 + shift;
            unsigned length = 0;
            while (kTexts[i][length] != '\0') {
                text[length] = kTexts[i][length];
                ++length;
            }
            text[length] = '\0';

            const unsigned a = nfs::str::bytes::Length(text);
            const unsigned b = originalLen(text);
            char what[64];
            snprintf(what, sizeof(what), "strlen[%u,%u]", i, shift);
            bad += nfs::diff::CompareWords(what, &a, &b, sizeof(a));
        }
    }

    static const int kSizes[] = {-1, 0, 1, 2, 3, 8, 32};
    for (unsigned i = 0; i < sizeof(kTexts) / sizeof(kTexts[0]); ++i) {
        for (unsigned s = 0; s < sizeof(kSizes) / sizeof(kSizes[0]); ++s) {
            char out_a[64], out_b[64];
            memset(out_a, 0x2d, sizeof(out_a));
            memset(out_b, 0x2d, sizeof(out_b));
            const int a = nfs::str::bytes::CopyTerminated(out_a, kSizes[s], kTexts[i]);
            const int b = originalCopy(out_b, kSizes[s], kTexts[i]);
            char what[64];
            snprintf(what, sizeof(what), "copy bounded[%u,%d]", i, kSizes[s]);
            bad += nfs::diff::CompareWords(what, &a, &b, sizeof(a));
            snprintf(what, sizeof(what), "copy bounded bytes[%u,%d]", i,
                     kSizes[s]);
            bad += nfs::diff::CompareWords(what, out_a, out_b, sizeof(out_a));
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00444fe0, "CopyMatrix4x4_444fe0", CopyMatrixCase);
NFS_DIFF_CASE(0x00401670, "TransformVector_401670", TransformVectorCase);
NFS_DIFF_CASE(0x00401ae0, "InverseLerp_401ae0", InverseLerpCase);
NFS_DIFF_CASE(0x0056dbe0, "RecordAt (three shapes)", RecordAtCase);
NFS_DIFF_CASE(0x0056ecc0, "FindRecord_56ecc0", FindRecordCase);
NFS_DIFF_CASE(0x00847b60, "small accessors", SmallAccessorsCase);
NFS_DIFF_CASE(0x00586ca0, "list walks", ListWalkCase);
NFS_DIFF_CASE(0x005dca70, "TestOrClaim_5dca70", TestOrClaimCase);
NFS_DIFF_CASE(0x004fb210, "FindSorted_4fb210", FindSortedCase);
NFS_DIFF_CASE(0x0056e300, "field writers", FieldWritersCase);
NFS_DIFF_CASE(0x0045d600, "Chain_45d600", ChainCase);
NFS_DIFF_CASE(0x005881c0, "constructors", ConstructCase);
NFS_DIFF_CASE(0x007d0cd0, "strlen and bounded copy", StringCase);
