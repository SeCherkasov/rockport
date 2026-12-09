#include <string.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор пяти обходов связанных структур.
//
// Все пять чистые, но одна из них читает глобаль: `0x005E1700` сравнивает
// узел со значением по `0x0091DFEC`. В стенде образ разложен по своим
// адресам, поэтому глобаль настоящая и её можно записать — обе стороны
// читают одно и то же слово. Стенд кладёт туда заголовок кольца перед каждым
// прогоном и восстанавливает прежнее значение после.
//
// Набор входов держит по одной вещи на ветку:
//
//   `0x005E1700` — кольцо из четырёх узлов, у которых флаги подобраны так,
//     чтобы совпадение приходилось на первый, средний, последний и ни на
//     один; маска берётся нулевая и с одиночными битами, включая старший
//     бит полуслова (0x8000), который сравнивается без знака.
//   `0x0045F210` — цепочка из трёх блоков с разными счётчиками и разным
//     шагом в каждом; шаг важен: оригинал берёт его у ПЕРВОГО блока, и без
//     разного шага эта ошибка неотличима от верного кода.
//   `0x00727B70` и `0x00727BC0` — дерево из шести узлов, у которых байт
//     +0x10 чередуется, оба направления, курсор ноль и курсор на узле.
//   `0x0066A6A0` — индекс отрицательный, нулевой и положительный; счётчик
//     нулевой; ключ совпадает на первом, последнем и ни на одном.

namespace nfs::race {
void NFS_THISCALL AdvanceToFlagged_5e1700(void*);
}  // namespace nfs::race

namespace nfs::world {
void* NFS_THISCALL SlotPool_GetSlot(void*, int);
void* NFS_THISCALL TSMemoryPool_GetNextFreeNode(void*, unsigned char, void*);
void* NFS_THISCALL TSMemoryPool_GetNextAllocatedNode(void*, unsigned char, void*);
}  // namespace nfs::world

namespace nfs::car {
void* NFS_THISCALL FindEntryByKey_66a6a0(void*, const void*, int);
}  // namespace nfs::car

namespace {

unsigned char* Bytes(void* p) { return static_cast<unsigned char*>(p); }

void Put(void* base, unsigned at, unsigned value) {
    memcpy(Bytes(base) + at, &value, sizeof value);
}

void PutShort(void* base, unsigned at, unsigned short value) {
    memcpy(Bytes(base) + at, &value, sizeof value);
}

// --- 0x005E1700 -----------------------------------------------------------

struct Ring {
    unsigned char header[0x40];
    unsigned char nodes[4][0x40];
};

void BuildRing(Ring& ring, unsigned pattern) {
    memset(&ring, 0, sizeof ring);
    for (unsigned index = 0; index < 4; ++index) {
        void* const next = index + 1 < 4 ? static_cast<void*>(ring.nodes[index + 1])
                                         : static_cast<void*>(ring.header);
        Put(ring.nodes[index], 0x24, reinterpret_cast<unsigned>(next));
        PutShort(ring.nodes[index], 0x18,
                 static_cast<unsigned short>((pattern >> (index * 4)) & 0xf));
    }
    Put(ring.header, 0x24, reinterpret_cast<unsigned>(ring.nodes[0]));
    PutShort(ring.header, 0x18, 0x8000);
}

int CompareAdvance(const char* what) {
    using Fn = void NFS_THISCALL(void*);
    Fn* const theirs = reinterpret_cast<Fn*>(0x005e1700u);
    void** const sentinel = reinterpret_cast<void**>(0x0091dfecu);
    void* const saved = *sentinel;
    int mismatches = 0;

    const unsigned masks[] = {0, 1, 2, 4, 8, 0xf, 0x8000, 0xffffffffu};
    for (unsigned pattern = 0; pattern < 0x10000; pattern += 0x1111) {
        for (unsigned m = 0; m < sizeof masks / sizeof masks[0]; ++m) {
            for (unsigned start = 0; start < 4; ++start) {
                Ring ourRing;
                Ring theirRing;
                BuildRing(ourRing, pattern);
                BuildRing(theirRing, pattern);

                unsigned char ourCursor[8];
                unsigned char theirCursor[8];
                Put(ourCursor, 0,
                    reinterpret_cast<unsigned>(ourRing.nodes[start]));
                Put(theirCursor, 0,
                    reinterpret_cast<unsigned>(theirRing.nodes[start]));
                Put(ourCursor, 4, masks[m]);
                Put(theirCursor, 4, masks[m]);

                *sentinel = ourRing.header;
                nfs::race::AdvanceToFlagged_5e1700(ourCursor);
                *sentinel = theirRing.header;
                theirs(theirCursor);

                // Курсор держит указатель, и указатели у двух сторон разные
                // по построению: сравнивается номер узла, а «кольцо
                // замкнулось» -- отдельным значением.
                int ourAt = -1;
                int theirAt = -1;
                unsigned ourNode = 0;
                unsigned theirNode = 0;
                memcpy(&ourNode, ourCursor, sizeof ourNode);
                memcpy(&theirNode, theirCursor, sizeof theirNode);
                for (unsigned index = 0; index < 4; ++index) {
                    if (ourNode == reinterpret_cast<unsigned>(ourRing.nodes[index])) {
                        ourAt = static_cast<int>(index);
                    }
                    if (theirNode == reinterpret_cast<unsigned>(theirRing.nodes[index])) {
                        theirAt = static_cast<int>(index);
                    }
                }
                if (ourNode == 0) { ourAt = -2; }
                if (theirNode == 0) { theirAt = -2; }
                mismatches += nfs::diff::CompareWords(what, &ourAt, &theirAt,
                                                      sizeof ourAt);
            }
        }
    }
    *sentinel = saved;
    return mismatches;
}

// --- 0x0045F210 -----------------------------------------------------------

struct Chain {
    unsigned char blocks[3][0x200];
};

void BuildChain(Chain& chain, const int counts[3], const int strides[3]) {
    memset(&chain, 0, sizeof chain);
    for (unsigned index = 0; index < 3; ++index) {
        Put(chain.blocks[index], 0x24, static_cast<unsigned>(counts[index]));
        Put(chain.blocks[index], 0x28, static_cast<unsigned>(strides[index]));
        const unsigned next =
            index + 1 < 3 ? reinterpret_cast<unsigned>(chain.blocks[index + 1]) : 0u;
        Put(chain.blocks[index], 0x8, next);
    }
}

int CompareByIndex(const char* what) {
    using Fn = void* NFS_THISCALL(void*, int);
    Fn* const theirs = reinterpret_cast<Fn*>(0x0045f210u);
    int mismatches = 0;

    const int counts[][3] = {{2, 3, 1}, {0, 4, 2}, {1, 0, 0}, {5, 5, 5}};
    const int strides[][3] = {{4, 4, 4}, {4, 8, 12}, {16, 4, 4}, {12, 12, 12}};
    for (unsigned c = 0; c < sizeof counts / sizeof counts[0]; ++c) {
        for (unsigned s = 0; s < sizeof strides / sizeof strides[0]; ++s) {
            Chain ourChain;
            Chain theirChain;
            BuildChain(ourChain, counts[c], strides[s]);
            BuildChain(theirChain, counts[c], strides[s]);
            for (int index = -2; index <= 12; ++index) {
                void* const ourAnswer =
                    nfs::world::SlotPool_GetSlot(ourChain.blocks[0], index);
                void* const theirAnswer = theirs(theirChain.blocks[0], index);
                const int ourOffset =
                    ourAnswer == 0 ? -1
                                   : static_cast<int>(Bytes(ourAnswer) -
                                                      ourChain.blocks[0]);
                const int theirOffset =
                    theirAnswer == 0 ? -1
                                     : static_cast<int>(Bytes(theirAnswer) -
                                                        theirChain.blocks[0]);
                mismatches += nfs::diff::CompareWords(what, &ourOffset,
                                                      &theirOffset,
                                                      sizeof ourOffset);
            }
        }
    }
    // Объект-ноль: сторож стои́т первой инструкцией.
    void* const ourNull = nfs::world::SlotPool_GetSlot(0, 3);
    void* const theirNull = theirs(0, 3);
    mismatches += nfs::diff::CompareWords(what, &ourNull, &theirNull,
                                          sizeof ourNull);
    return mismatches;
}

// --- 0x00727B70 и 0x00727BC0 ----------------------------------------------

struct Tree {
    unsigned char owner[0x40];
    unsigned char nodes[6][0x20];
};

void BuildTree(Tree& tree, unsigned flags) {
    memset(&tree, 0, sizeof tree);
    unsigned char* const header = tree.owner + 0x28;
    Put(header, 0x0, reinterpret_cast<unsigned>(tree.nodes[0]));
    Put(header, 0x4, reinterpret_cast<unsigned>(tree.nodes[5]));
    for (unsigned index = 0; index < 6; ++index) {
        const unsigned forward = index + 1 < 6
                                     ? reinterpret_cast<unsigned>(tree.nodes[index + 1])
                                     : reinterpret_cast<unsigned>(header);
        const unsigned back = index > 0
                                  ? reinterpret_cast<unsigned>(tree.nodes[index - 1])
                                  : reinterpret_cast<unsigned>(header);
        Put(tree.nodes[index], 0x0, forward);
        Put(tree.nodes[index], 0x4, back);
        tree.nodes[index][0x10] =
            static_cast<unsigned char>((flags >> index) & 1);
    }
}

using StepFn = void* NFS_THISCALL(void*, unsigned char, void*);

int CompareStep(const char* what, StepFn* ours, unsigned address) {
    StepFn* const theirs = reinterpret_cast<StepFn*>(address);
    int mismatches = 0;
    for (unsigned flags = 0; flags < 64; ++flags) {
        Tree ourTree;
        Tree theirTree;
        BuildTree(ourTree, flags);
        BuildTree(theirTree, flags);
        for (unsigned forward = 0; forward < 2; ++forward) {
            for (int from = -1; from < 6; ++from) {
                void* const ourFrom =
                    from < 0 ? 0 : static_cast<void*>(ourTree.nodes[from]);
                void* const theirFrom =
                    from < 0 ? 0 : static_cast<void*>(theirTree.nodes[from]);
                void* const ourAnswer = ours(
                    ourTree.owner, static_cast<unsigned char>(forward), ourFrom);
                void* const theirAnswer = theirs(
                    theirTree.owner, static_cast<unsigned char>(forward),
                    theirFrom);
                int ourAt = ourAnswer == 0 ? -1 : -2;
                int theirAt = theirAnswer == 0 ? -1 : -2;
                for (unsigned index = 0; index < 6; ++index) {
                    if (ourAnswer == ourTree.nodes[index]) {
                        ourAt = static_cast<int>(index);
                    }
                    if (theirAnswer == theirTree.nodes[index]) {
                        theirAt = static_cast<int>(index);
                    }
                }
                mismatches += nfs::diff::CompareWords(what, &ourAt, &theirAt,
                                                      sizeof ourAt);
            }
        }
    }
    return mismatches;
}

// --- 0x0066A6A0 -----------------------------------------------------------

struct Table {
    unsigned char head[0x10];
    unsigned char entries[8][0x30];
};

int CompareFindKey(const char* what) {
    using Fn = void* NFS_THISCALL(void*, const void*, int);
    Fn* const theirs = reinterpret_cast<Fn*>(0x0066a6a0u);
    int mismatches = 0;

    const short indices[] = {-1, 0, 1, 2};
    const unsigned char counts[] = {0, 1, 3, 5};
    const int keys[] = {0, 1, 5, 9, -1};
    for (unsigned i = 0; i < sizeof indices / sizeof indices[0]; ++i) {
        for (unsigned c = 0; c < sizeof counts / sizeof counts[0]; ++c) {
            for (unsigned k = 0; k < sizeof keys / sizeof keys[0]; ++k) {
                Table ourTable;
                Table theirTable;
                memset(&ourTable, 0, sizeof ourTable);
                memset(&theirTable, 0, sizeof theirTable);
                for (unsigned e = 0; e < 8; ++e) {
                    Put(ourTable.entries[e], 0x28, e + 1);
                    Put(theirTable.entries[e], 0x28, e + 1);
                }
                unsigned char descriptor[0x20];
                memset(descriptor, 0, sizeof descriptor);
                PutShort(descriptor, 0x1e,
                         static_cast<unsigned short>(indices[i]));
                descriptor[0x16] = counts[c];

                void* const ourAnswer = nfs::car::FindEntryByKey_66a6a0(
                    &ourTable, descriptor, keys[k]);
                void* const theirAnswer =
                    theirs(&theirTable, descriptor, keys[k]);
                const int ourOffset =
                    ourAnswer == 0 ? -1
                                   : static_cast<int>(Bytes(ourAnswer) -
                                                      Bytes(&ourTable));
                const int theirOffset =
                    theirAnswer == 0 ? -1
                                     : static_cast<int>(Bytes(theirAnswer) -
                                                        Bytes(&theirTable));
                mismatches += nfs::diff::CompareWords(what, &ourOffset,
                                                      &theirOffset,
                                                      sizeof ourOffset);
            }
        }
    }
    return mismatches;
}

int ListWalksCase() {
    int mismatches = 0;
    mismatches += CompareAdvance("AdvanceToFlagged_5e1700");
    mismatches += CompareByIndex("SlotPool_GetSlot");
    mismatches += CompareStep("TSMemoryPool_GetNextFreeNode",
                              nfs::world::TSMemoryPool_GetNextFreeNode,
                              0x00727b70u);
    mismatches += CompareStep("TSMemoryPool_GetNextAllocatedNode",
                              nfs::world::TSMemoryPool_GetNextAllocatedNode,
                              0x00727bc0u);
    mismatches += CompareFindKey("FindEntryByKey_66a6a0");
    return mismatches;
}

}  // namespace

NFS_DIFF_CASE(0x005e1700, "ListWalks", ListWalksCase);
