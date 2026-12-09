#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "twin.h"

// Разборы для листовых функций раунда 36.
//
// Сюда попало всё, что считает и никуда не уходит: корень, хеш, два счётчика,
// два обхода дерева и указательный аллокатор. Каждая из них читается за минуту
// и каждая всё равно здесь — ровно по той причине, по которой заведён стенд:
// ChangeBasis тоже читалась за минуту, трижды, и трижды неверно.
//
// Чего здесь нет и почему: MakeEntryCurrent зовёт неразобранную 0x005B7C30,
// которая трогает состояние игры; SingletonAt9B4C08 зовёт конструктор и
// портит собственный флаг на второй вызов; три обёртки форматирования уходят
// в оригинальную vsprintf, у которой внутри импорты.

namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str

namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node);
int CountOfEightByteRange(const void* self);
}  // namespace nfs::stl

namespace nfs::memory {
void* BumpAllocate(unsigned size);
void* AccountForBlock(void* block);
}  // namespace nfs::memory

namespace nfs::frontend {
void* NFS_THISCALL FindEntryByKey(void* self, const void* key);
void MarkSubtree(void* node);
void ClearSubtree(void* node);
}  // namespace nfs::frontend

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// -------------------------------------------------------------- корень

int SquareRootCase() {
    using Fn = decltype(nfs::math::SquareRootRaw);
    const unsigned addresses[] = {0x004010d0u, 0x004020c0u, 0x004692d0u,
                                  0x0048d210u, 0x0048d710u, 0x005b0f70u,
                                  0x005c5e80u};

    // Отрицательное и бесконечность здесь не крайние случаи, а весь смысл
    // разбора: библиотечный sqrtf на них ведёт себя иначе, чем голый fsqrt.
    const float seeds[] = {0.0f, -0.0f, 1.0f, 2.0f, 4.0f, 0.25f, 1e30f,
                           1e-30f, -1.0f, -1e30f, 3.4028235e38f,
                           __builtin_inff(), -__builtin_inff(),
                           __builtin_nanf(""), nfs::diff::kSignallingNaN,
                           nfs::diff::FromBits(1u),
                           nfs::diff::FromBits(0x007fffffu),
                           nfs::diff::FromBits(0x3f800001u), 0.1f, 7.5f};

    int bad = 0;
    for (unsigned address : addresses) {
        Fn* const original = nfs::OriginalAt<Fn>(address);
        for (unsigned i = 0; i < sizeof seeds / sizeof seeds[0]; ++i) {
            const long double theirs = original(seeds[i]);
            const long double ours = nfs::math::SquareRootRaw(seeds[i]);
            char what[64];
            snprintf(what, sizeof what, "корень 0x%08x из набора %u", address, i);
            bad += nfs::diff::CompareWideOne(what, 0, ours, theirs);
        }
    }
    return bad;
}

int LoadGlobalCase() {
    using Fn = float();
    const float theirs = nfs::OriginalAt<Fn>(0x006e8de0)();
    const float ours = nfs::math::LoadGlobal9885d8();
    return nfs::diff::CompareFloats("глобаль 0x9885d8", &ours, &theirs, 1);
}

// ---------------------------------------------------------------- хеш

int HashUpperUnsignedCase() {
    using Fn = unsigned(const char*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005af1c0);

    // Байты со старшим битом обязаны быть: именно на них эта функция
    // расходится с HashUpper из string.h, и именно ими она сюда попала.
    const char* const seeds[] = {
        "", "a", "A", "z", "Z", "{", "`", "abcdefghijklmnopqrstuvwxyz",
        "ABC def GHI", "\x80\x81\xff", "car\xc0\xff""race", "0123456789",
        "The quick brown fox", "\x7f\x80", nullptr,
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof seeds / sizeof seeds[0]; ++i) {
        const unsigned theirs = original(seeds[i]);
        const unsigned ours = nfs::str::HashUpperUnsigned(seeds[i]);
        char what[64];
        snprintf(what, sizeof what, "хеш набора %u", i);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, 4);
    }
    return bad;
}

// ------------------------------------------------------------- счётчики

int CountOfRangeCase() {
    using Fn = int(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00605a50);

    // Пара наоборот тоже нужна: сдвиг арифметический, и обратный порядок даёт
    // отрицательный ответ, а не громадный положительный.
    const int pairs[][2] = {
        {0, 0},        {0x80, 0},      {0, 0x80},     {0x1000, 0x800},
        {0x7ffffff8, 0}, {0, 0x7ffffff8}, {-8, 0},    {0x11, 0x1},
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof pairs / sizeof pairs[0]; ++i) {
        alignas(8) unsigned char object[0x20];
        memset(object, 0, sizeof object);
        At<int>(object, 0x8) = pairs[i][0];
        At<int>(object, 0xc) = pairs[i][1];

        const int theirs = original(object);
        const int ours = nfs::stl::CountOfEightByteRange(object);
        char what[48];
        snprintf(what, sizeof what, "счёт пары %u", i);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, 4);
    }
    return bad;
}

// Кольцо, в котором часовым служит сам объект.
struct Ring {
    void*        sentinel[2];
    struct Node { void* next; void* pad; } node[6];
};

void BuildRing(Ring& ring, unsigned count) {
    memset(&ring, 0, sizeof ring);
    void* previous = &ring;
    for (unsigned i = 0; i < count; ++i) {
        At<void*>(previous, 0) = &ring.node[i];
        previous = &ring.node[i];
    }
    At<void*>(previous, 0) = &ring;
}

int RingPositionCase() {
    using Fn = unsigned NFS_THISCALL(const void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045d3a0);

    int bad = 0;
    for (unsigned count = 0; count <= 6; ++count) {
        Ring ring;
        BuildRing(ring, count);

        // Каждый узел кольца, плюс null (спрашивает размер), плюс узел не из
        // кольца (не найден) — три разных выхода из одного `ret`.
        Ring other;
        BuildRing(other, 1);
        const void* keys[8];
        unsigned keyCount = 0;
        keys[keyCount++] = nullptr;
        keys[keyCount++] = &other.node[0];
        for (unsigned i = 0; i < count && keyCount < 8; ++i) {
            keys[keyCount++] = &ring.node[i];
        }

        for (unsigned k = 0; k < keyCount; ++k) {
            const unsigned theirs = original(&ring, keys[k]);
            const unsigned ours = nfs::stl::RingPositionOf(&ring, keys[k]);
            char what[64];
            snprintf(what, sizeof what, "кольцо из %u, ключ %u", count, k);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, 4);
        }
    }
    return bad;
}

// ---------------------------------------------------------- аллокатор

int BumpAllocateCase() {
    using Fn = void*(unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x00627400);

    unsigned* const top = reinterpret_cast<unsigned*>(0x00920390);
    const unsigned saved = *top;

    const unsigned sizes[] = {0, 1, 15, 16, 17, 0x100, 0xfff, 0xfffffff0u};
    const unsigned bases[] = {0x00000000u, 0x10000000u, 0xfffffff0u};

    int bad = 0;
    for (unsigned b = 0; b < sizeof bases / sizeof bases[0]; ++b) {
        for (unsigned i = 0; i < sizeof sizes / sizeof sizes[0]; ++i) {
            *top = bases[b];
            void* const theirs = original(sizes[i]);
            const unsigned theirsTop = *top;

            *top = bases[b];
            void* const ours = nfs::memory::BumpAllocate(sizes[i]);
            const unsigned oursTop = *top;

            char what[64];
            snprintf(what, sizeof what, "выдача %u из базы %u", i, b);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, 4);
            snprintf(what, sizeof what, "вершина %u из базы %u", i, b);
            bad += nfs::diff::CompareWords(what, &oursTop, &theirsTop, 4);
        }
    }

    *top = saved;
    return bad;
}

int AccountForBlockCase() {
    using Fn = void*(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00627420);

    unsigned* const total = reinterpret_cast<unsigned*>(0x00920394);
    const unsigned saved = *total;

    const unsigned sizes[] = {0, 1, 0x10, 0x1000, 0x7fffffffu, 0xffffffffu};

    int bad = 0;
    for (unsigned i = 0; i < sizeof sizes / sizeof sizes[0]; ++i) {
        alignas(8) unsigned char block[0x20];
        memset(block, 0, sizeof block);
        At<unsigned>(block, 4) = sizes[i];

        *total = 0x12345678u;
        void* const theirs = original(block);
        const unsigned theirsTotal = *total;

        *total = 0x12345678u;
        void* const ours = nfs::memory::AccountForBlock(block);
        const unsigned oursTotal = *total;

        char what[48];
        snprintf(what, sizeof what, "учёт %u, ответ", i);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, 4);
        snprintf(what, sizeof what, "учёт %u, сумма", i);
        bad += nfs::diff::CompareWords(what, &oursTotal, &theirsTotal, 4);
    }

    *total = saved;
    return bad;
}

// -------------------------------------------------------------- цепочка

struct Chain {
    alignas(8) unsigned char owner[0x60];
    struct Entry { unsigned char bytes[0x40]; } entry[5];
};

void BuildChain(Chain& chain, unsigned count) {
    memset(&chain, 0, sizeof chain);
    void* previous = nullptr;
    for (unsigned i = 0; i < count; ++i) {
        At<unsigned>(&chain.entry[i], 0x30) = 0x1000u + i;
        if (previous != nullptr) {
            At<void*>(previous, 0x4) = &chain.entry[i];
        } else {
            At<void*>(chain.owner, 0x4c) = &chain.entry[i];
        }
        previous = &chain.entry[i];
    }
}

int FindEntryCase() {
    using Fn = void* NFS_THISCALL(void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005b1360);

    int bad = 0;
    for (unsigned count = 0; count <= 5; ++count) {
        Chain chain;
        BuildChain(chain, count);

        // Каждый существующий ключ, отсутствующий и нулевой.
        for (unsigned k = 0; k <= count + 1; ++k) {
            const void* const key = reinterpret_cast<const void*>(
                k <= count ? 0x1000u + k : 0u);

            void* const theirs = original(chain.owner, key);
            void* const ours = nfs::frontend::FindEntryByKey(chain.owner, key);
            char what[64];
            snprintf(what, sizeof what, "цепочка из %u, ключ %u", count, k);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, 4);
        }
    }
    return bad;
}

// ---------------------------------------------------------------- дерево

// Узел обхода: тип на 0x18, флаги на 0x1C, число детей на 0x60, первый
// ребёнок на 0x64, следующий брат на 0x4.
struct Tree {
    struct Node { alignas(8) unsigned char bytes[0x80]; };
    Node root;
    Node child[3];
    Node grand[4];
};

void BuildTree(Tree& tree, int rootType, unsigned rootFlags, int childCount,
               unsigned childFlags) {
    memset(&tree, 0, sizeof tree);

    At<int>(&tree.root, 0x18) = rootType;
    At<unsigned>(&tree.root, 0x1c) = rootFlags;
    At<int>(&tree.root, 0x60) = childCount;
    At<void*>(&tree.root, 0x64) = &tree.child[0];

    for (unsigned i = 0; i < 3; ++i) {
        At<int>(&tree.child[i], 0x18) = i == 0 ? 5 : 4;
        At<unsigned>(&tree.child[i], 0x1c) = childFlags;
        At<int>(&tree.child[i], 0x60) = i == 0 ? 2 : 0;
        At<void*>(&tree.child[i], 0x64) = &tree.grand[0];
        if (i + 1 < 3) {
            At<void*>(&tree.child[i], 0x4) = &tree.child[i + 1];
        }
    }
    for (unsigned i = 0; i < 4; ++i) {
        At<int>(&tree.grand[i], 0x18) = 5;
        At<int>(&tree.grand[i], 0x60) = 0;
        if (i + 1 < 4) {
            At<void*>(&tree.grand[i], 0x4) = &tree.grand[i + 1];
        }
    }
}

int WalkCase(nfs::Address address, void (*ours)(void*), const char* label) {
    using Fn = void(void*);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    // Тип не пять — рекурсия не идёт; счёт ноль и отрицательный — цикл не
    // идёт; флаг 0x40 — ClearSubtree бросает и узел, и всё под ним.
    const int types[] = {5, 4};
    const int counts[] = {3, 0, -1};
    const unsigned flags[] = {0x0u, 0x40u, 0x1u, 0x2400001u, 0xffffffffu};

    int bad = 0;
    unsigned index = 0;
    for (unsigned t = 0; t < sizeof types / sizeof types[0]; ++t) {
        for (unsigned c = 0; c < sizeof counts / sizeof counts[0]; ++c) {
            for (unsigned f = 0; f < sizeof flags / sizeof flags[0]; ++f) {
                Tree theirs;
                Tree mine;
                BuildTree(theirs, types[t], flags[f], counts[c], flags[f]);
                BuildTree(mine, types[t], flags[f], counts[c], flags[f]);

                original(&theirs.root);
                ours(&mine.root);

                // Сравниваются флаги, а не структуры целиком: два дерева
                // лежат по разным адресам, и поля со ссылками на детей и
                // братьев расходятся именно поэтому, а не по существу.
                // Обход не трогает ничего, кроме 0x1C, — сравнивать надо его.
                const unsigned* const oursFlags[] = {
                    &At<unsigned>(&mine.root, 0x1c),
                    &At<unsigned>(&mine.child[0], 0x1c),
                    &At<unsigned>(&mine.child[1], 0x1c),
                    &At<unsigned>(&mine.child[2], 0x1c),
                    &At<unsigned>(&mine.grand[0], 0x1c),
                    &At<unsigned>(&mine.grand[1], 0x1c),
                    &At<unsigned>(&mine.grand[2], 0x1c),
                    &At<unsigned>(&mine.grand[3], 0x1c),
                };
                const unsigned* const theirsFlags[] = {
                    &At<unsigned>(&theirs.root, 0x1c),
                    &At<unsigned>(&theirs.child[0], 0x1c),
                    &At<unsigned>(&theirs.child[1], 0x1c),
                    &At<unsigned>(&theirs.child[2], 0x1c),
                    &At<unsigned>(&theirs.grand[0], 0x1c),
                    &At<unsigned>(&theirs.grand[1], 0x1c),
                    &At<unsigned>(&theirs.grand[2], 0x1c),
                    &At<unsigned>(&theirs.grand[3], 0x1c),
                };
                ++index;
                for (unsigned n = 0; n < 8; ++n) {
                    char what[80];
                    snprintf(what, sizeof what, "%s, набор %u, узел %u",
                             label, index - 1, n);
                    bad += nfs::diff::CompareWords(what, oursFlags[n],
                                                   theirsFlags[n], 4);
                }
            }
        }
    }

    // И нулевой узел: обе стороны обязаны просто вернуться.
    original(nullptr);
    ours(nullptr);
    return bad;
}

int MarkSubtreeCase() {
    return WalkCase(0x00514c70, nfs::frontend::MarkSubtree, "пометка");
}

int ClearSubtreeCase() {
    return WalkCase(0x00514cc0, nfs::frontend::ClearSubtree, "снятие");
}

}  // namespace

NFS_DIFF_CASE(0x005c5e80, "SquareRootRaw", SquareRootCase);
NFS_DIFF_CASE(0x006e8de0, "LoadGlobal9885d8", LoadGlobalCase);
NFS_DIFF_CASE(0x005af1c0, "HashUpperUnsigned", HashUpperUnsignedCase);
NFS_DIFF_CASE(0x00605a50, "CountOfEightByteRange", CountOfRangeCase);
NFS_DIFF_CASE(0x0045d3a0, "RingPositionOf", RingPositionCase);
NFS_DIFF_CASE(0x00627400, "BumpAllocate", BumpAllocateCase);
NFS_DIFF_CASE(0x00627420, "AccountForBlock", AccountForBlockCase);
NFS_DIFF_CASE(0x005b1360, "FindEntryByKey", FindEntryCase);
NFS_DIFF_CASE(0x00514c70, "MarkSubtree", MarkSubtreeCase);
NFS_DIFF_CASE(0x00514cc0, "ClearSubtree", ClearSubtreeCase);
