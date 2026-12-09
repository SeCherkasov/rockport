#include <stdio.h>
#include <stddef.h>
#include <string.h>

#include "case.h"
#include "core/original.h"

// Разборы для таблицы (хеш → значение) из чанка 0x39000.
//
// Она попала сюда не потому, что сложна, а потому, что её поиск не тот, каким
// выглядит: на узком отрезке он перестаёт делить пополам и смотрит на оба
// конца прямо, а потом возвращается к делению. Прочитать это можно верно, а
// можно и неверно — как трижды прочитали ChangeBasis, — и разница видна только
// на ключах, до которых обычное деление не доходит. Данные подобраны так,
// чтобы такие ключи в наборе были.
//
// Стенду это по силам целиком: функции читают четыре слова в .data образа и
// саму таблицу, а таблицу разбор кладёт свою. Ни игрового состояния, ни
// импортов здесь нет.

namespace nfs::frontend {
unsigned NFS_REGPARM3 FindByHash(unsigned unused_eax, unsigned key);
unsigned FindOrFallback(unsigned key);
unsigned HashTable_DropChunk(unsigned* chunk);
unsigned HashTable_TakeChunk(unsigned* chunk);
}  // namespace nfs::frontend

namespace {

constexpr unsigned kCount = 0x0091cf78u;
constexpr unsigned kBase = 0x0091cf7cu;
constexpr unsigned kEntries = 0x0091cf80u;
constexpr unsigned kEnd = 0x0091cf84u;

unsigned& Global(unsigned address) {
    return *reinterpret_cast<unsigned*>(address);
}

struct Entry {
    unsigned hash;
    unsigned value;
};

// Отсортировано по хешу, как того требует поиск. Значения ненулевые: ноль
// у этой функции означает «не нашлось», и совпасть они не должны.
Entry g_table[] = {
    {0x00000005u, 0x1001u}, {0x00000011u, 0x1002u}, {0x0000002au, 0x1003u},
    {0x00000100u, 0x1004u}, {0x00001000u, 0x1005u}, {0x0000ffffu, 0x1006u},
    {0x12345678u, 0x1007u}, {0x7ffffffeu, 0x1008u}, {0x7fffffffu, 0x1009u},
    {0x80000000u, 0x100au}, {0x9bb9ccc3u, 0x100bu}, {0xdeadbeefu, 0x100cu},
    {0xfffffffdu, 0x100du}, {0xfffffffeu, 0x100eu}, {0xffffffffu, 0x100fu},
};

constexpr unsigned kTableSize = sizeof(g_table) / sizeof(g_table[0]);

// Ключи: каждый из таблицы (в том числе оба конца и всё, до чего обычное
// деление доходит только через узкий отрезок), и ключи, которых там нет, —
// ниже всех, выше всех и в каждом промежутке.
unsigned g_keys[2 * kTableSize + 2];
unsigned g_keyCount;

void BuildKeys() {
    g_keyCount = 0;
    g_keys[g_keyCount++] = 0;
    for (unsigned i = 0; i < kTableSize; ++i) {
        g_keys[g_keyCount++] = g_table[i].hash;
        g_keys[g_keyCount++] = g_table[i].hash + 1;
    }
    g_keys[g_keyCount++] = 0xfffffffcu;
}

using FindFn = unsigned NFS_REGPARM3(unsigned, unsigned);
using FallbackFn = unsigned(unsigned);
using ChunkFn = unsigned(unsigned*);

// Прогнать поиск по таблице длиной count и сверить ответы на всех ключах.
int SearchOverLength(unsigned count) {
    FindFn* const original = nfs::OriginalAt<FindFn>(0x0056bb80);
    int bad = 0;
    Global(kEntries) = reinterpret_cast<unsigned>(g_table);
    Global(kCount) = count;
    for (unsigned i = 0; i < g_keyCount; ++i) {
        const unsigned ours = nfs::frontend::FindByHash(0, g_keys[i]);
        const unsigned theirs = original(0, g_keys[i]);
        if (ours != theirs) {
            printf("    длина %u, ключ 0x%08x: наш 0x%08x, оригинал 0x%08x\n",
                   count, g_keys[i], ours, theirs);
            ++bad;
        }
    }
    return bad;
}

int FindCase() {
    BuildKeys();
    int bad = 0;

    // Пустой таблицы у поиска два вида: указателя нет вовсе и указатель есть.
    // Первый — единственная ветка, которая выходит до всякого сравнения.
    Global(kEntries) = 0;
    Global(kCount) = 0;
    for (unsigned i = 0; i < g_keyCount; ++i) {
        const unsigned ours = nfs::frontend::FindByHash(0, g_keys[i]);
        const unsigned theirs =
            nfs::OriginalAt<FindFn>(0x0056bb80)(0, g_keys[i]);
        if (ours != theirs) {
            printf("    таблицы нет, ключ 0x%08x: наш 0x%08x, оригинал 0x%08x\n",
                   g_keys[i], ours, theirs);
            ++bad;
        }
    }

    // Длины от одного до всей таблицы: на единице, двойке и тройке отрезок
    // узок с самого начала, дальше деление успевает поработать.
    for (unsigned count = 1; count <= kTableSize; ++count) {
        bad += SearchOverLength(count);
    }
    return bad;
}

int FallbackCase() {
    BuildKeys();
    FallbackFn* const original = nfs::OriginalAt<FallbackFn>(0x0056bc10);
    int bad = 0;

    // Запасной ключ 0x9BB9CCC3 лежит в таблице одиннадцатым. Проверяется и
    // случай, когда он есть, и случай, когда таблица кончается до него.
    const unsigned lengths[] = {0, 5, 11, 12, kTableSize};
    for (unsigned l = 0; l < sizeof(lengths) / sizeof(lengths[0]); ++l) {
        Global(kEntries) = lengths[l] ? reinterpret_cast<unsigned>(g_table) : 0;
        Global(kCount) = lengths[l];
        for (unsigned i = 0; i < g_keyCount; ++i) {
            const unsigned ours = nfs::frontend::FindOrFallback(g_keys[i]);
            const unsigned theirs = original(g_keys[i]);
            if (ours != theirs) {
                printf("    длина %u, ключ 0x%08x: наш 0x%08x, оригинал 0x%08x\n",
                       lengths[l], g_keys[i], ours, theirs);
                ++bad;
            }
        }
    }
    return bad;
}

// Чанк: два слова заголовка, потом четыре смещения от конца заголовка, потом
// сама таблица. Смещения — те же, что кладёт игра: значения хранятся как
// смещения и на месте превращаются в адреса.
struct Chunk {
    unsigned id;
    unsigned size;
    unsigned endOffset;
    unsigned count;
    unsigned entriesOffset;
    unsigned baseOffset;
    Entry entries[kTableSize];
    unsigned char pool[64];
};

void FillChunk(Chunk& chunk, unsigned id, unsigned count) {
    memset(&chunk, 0, sizeof(chunk));
    chunk.id = id;
    chunk.size = sizeof(Chunk);
    chunk.endOffset = static_cast<unsigned>(offsetof(Chunk, pool)) - 8;
    chunk.count = count;
    chunk.entriesOffset = static_cast<unsigned>(offsetof(Chunk, entries)) - 8;
    chunk.baseOffset = static_cast<unsigned>(offsetof(Chunk, pool)) - 8;
    for (unsigned i = 0; i < kTableSize; ++i) {
        chunk.entries[i].hash = g_table[i].hash;
        chunk.entries[i].value = i * 4u;
    }
}

int ChunkCase() {
    ChunkFn* const takeOriginal = nfs::OriginalAt<ChunkFn>(0x0057e960);
    ChunkFn* const dropOriginal = nfs::OriginalAt<ChunkFn>(0x0056bd10);
    int bad = 0;

    // Чужой чанк обе стороны обязаны не тронуть, и ответ у них один.
    const unsigned ids[] = {0x00039000u, 0x00039001u, 0u};
    for (unsigned k = 0; k < sizeof(ids) / sizeof(ids[0]); ++k) {
        for (unsigned count = 0; count <= kTableSize; count += 7) {
            Chunk mine;
            Chunk theirs;
            FillChunk(mine, ids[k], count);
            FillChunk(theirs, ids[k], count);

            Global(kCount) = 0xaaaaaaaau;
            Global(kBase) = 0xbbbbbbbbu;
            Global(kEntries) = 0xccccccccu;
            Global(kEnd) = 0xddddddddu;
            const unsigned ourAnswer =
                nfs::frontend::HashTable_TakeChunk(reinterpret_cast<unsigned*>(&mine));
            const unsigned ourGlobals[4] = {Global(kCount), Global(kBase),
                                            Global(kEntries), Global(kEnd)};

            Global(kCount) = 0xaaaaaaaau;
            Global(kBase) = 0xbbbbbbbbu;
            Global(kEntries) = 0xccccccccu;
            Global(kEnd) = 0xddddddddu;
            const unsigned theirAnswer =
                takeOriginal(reinterpret_cast<unsigned*>(&theirs));
            const unsigned theirGlobals[4] = {Global(kCount), Global(kBase),
                                              Global(kEntries), Global(kEnd)};

            if (ourAnswer != theirAnswer) {
                printf("    приём 0x%08x, %u пар: наш %u, оригинал %u\n",
                       ids[k], count, ourAnswer, theirAnswer);
                ++bad;
            }
            // Три из четырёх слов — адреса внутри своей копии чанка, и
            // сходиться обязаны не они, а расстояния от начала копии. Четвёртое
            // слово, счётчик, — число; чужой чанк не трогает ни одного, и тогда
            // сравнивать надо как есть.
            const bool taken = ids[k] == 0x00039000u;
            const unsigned ourOrigin = reinterpret_cast<unsigned>(&mine);
            const unsigned theirOrigin = reinterpret_cast<unsigned>(&theirs);
            for (unsigned w = 0; w < 4; ++w) {
                const bool address = taken && w != 0;
                const unsigned ourWord =
                    address ? ourGlobals[w] - ourOrigin : ourGlobals[w];
                const unsigned theirWord =
                    address ? theirGlobals[w] - theirOrigin : theirGlobals[w];
                if (ourWord != theirWord) {
                    printf("    приём 0x%08x, %u пар, слово %u: наш 0x%08x, "
                           "оригинал 0x%08x\n",
                           ids[k], count, w, ourGlobals[w], theirGlobals[w]);
                    ++bad;
                }
            }
            // Записи, до которых дошла раздача адресов, сравниваются так же;
            // остальные обязаны остаться теми смещениями, какими пришли.
            for (unsigned i = 0; i < kTableSize; ++i) {
                const bool moved = taken && i < count;
                const unsigned ourValue =
                    moved ? mine.entries[i].value - ourOrigin
                          : mine.entries[i].value;
                const unsigned theirValue =
                    moved ? theirs.entries[i].value - theirOrigin
                          : theirs.entries[i].value;
                if (ourValue != theirValue) {
                    printf("    приём 0x%08x, %u пар, запись %u: наш 0x%08x, "
                           "оригинал 0x%08x\n",
                           ids[k], count, i, mine.entries[i].value,
                           theirs.entries[i].value);
                    ++bad;
                }
            }

            // И то же для выгрузки: она либо обнуляет все четыре слова, либо
            // не трогает ни одного.
            Global(kCount) = 0xaaaaaaaau;
            Global(kBase) = 0xbbbbbbbbu;
            Global(kEntries) = 0xccccccccu;
            Global(kEnd) = 0xddddddddu;
            const unsigned ourDrop =
                nfs::frontend::HashTable_DropChunk(reinterpret_cast<unsigned*>(&mine));
            const unsigned ourAfter[4] = {Global(kCount), Global(kBase),
                                          Global(kEntries), Global(kEnd)};

            Global(kCount) = 0xaaaaaaaau;
            Global(kBase) = 0xbbbbbbbbu;
            Global(kEntries) = 0xccccccccu;
            Global(kEnd) = 0xddddddddu;
            const unsigned theirDrop =
                dropOriginal(reinterpret_cast<unsigned*>(&theirs));
            const unsigned theirAfter[4] = {Global(kCount), Global(kBase),
                                            Global(kEntries), Global(kEnd)};

            if (ourDrop != theirDrop) {
                printf("    выгрузка 0x%08x: наш %u, оригинал %u\n",
                       ids[k], ourDrop, theirDrop);
                ++bad;
            }
            bad += nfs::diff::CompareWords("выгрузка", ourAfter, theirAfter,
                                           sizeof(ourAfter));
        }
    }

    Global(kCount) = 0;
    Global(kBase) = 0;
    Global(kEntries) = 0;
    Global(kEnd) = 0;
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0056bb80, "frontend::FindByHash", FindCase);
NFS_DIFF_CASE(0x0056bc10, "frontend::FindOrFallback", FallbackCase);
NFS_DIFF_CASE(0x0057e960, "frontend::HashTable_TakeChunk/HashTable_DropChunk", ChunkCase);
