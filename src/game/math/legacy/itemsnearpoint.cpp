#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void InvertRigidTransformInPlace(void* matrix);
}  // namespace nfs::math
namespace nfs::stl {
void NFS_THISCALL Reserve40_77f970(void* vector, unsigned count);
}  // namespace nfs::stl
namespace nfs::sweep04 {
}  // namespace nfs::sweep04



// 0x007844F0 -- walk every entry of a pool, and inside each entry every item of
// its list, and hand the collection each item that is both near enough to the
// probe and overlapping it in height.
//
// thiscall, `ret 0x10`: four stack arguments. It answers nothing -- 0x0078592D
// reloads ecx off its own frame on the next instruction and 0x007893B1 tests a
// byte of ebx.
//
//   this  a word of gate bits; both rejections below test against it
//   arg0  the collection being filled
//   arg1  the pool, a pointer array between its +0x04 and +0x08
//   arg2  the probe point
//   arg3  the reach, a float
//
// -- the frame ---------------------------------------------------------------
//
// Three of the calls made here do not clean their arguments; MSVC let the
// pushes stand and took all forty-four bytes back with one `add esp,0x2C`
// after 0x0077CB70. Every offset below is therefore relative to a moving esp,
// and getting one of them wrong reads a neighbour. With E the entry esp:
//
//   E-0xF5  whether the transform below has been built for this entry
//   E-0xF4  the pool cursor
//   E-0xF0  the item's measured distance, narrowed
//   E-0xEC  `this`
//   E-0xE8  the item index
//   E-0xE4  the entry
//   E-0xE0  what 0x0077CB70 writes back
//   E-0xDC  the reach, squared
//   E-0xD8  the entry's item list
//   E-0xD4  the probe in the entry's frame, three floats
//   E-0xC8  a 0x20-byte copy of the item
//   E-0xA8  a 0x28-byte record: that copy again, then two more words
//   E-0x80  the entry's transform with its fourth column forced and transposed
//   E-0x40  the entry's transform as 0x007632B0 gives it
//
// -- the two rejections ------------------------------------------------------
//
//   if (*(unsigned*)this & entry.word[0x12]) skip the whole entry
//   if (*(unsigned char*)this & item[0x0D])  skip the item
//
// The first is a word test and the second a byte test, against the same first
// word of `this`. An entry with no list, or a list whose count word at +0x04 is
// zero, is skipped as well.
//
// The items start at `list + 0x10 + list.word[0x02]` and run 0x20 bytes apart,
// `list.word[0x04]` of them, and that count is re-read every step.
//
// -- near enough -------------------------------------------------------------
//
//   0x0077F970(collection, 0x15)     thiscall, `ret 0x4`
//   0x007632B0(entry, transform, 1)  thiscall, `ret 0x8`
//   0x00486610(probe, transform, local)   cdecl, `ret`, three arguments
//   0x007627B0(item, local)          thiscall, `ret 0x4`, answer in st(0)
//
// `fst` keeps the unnarrowed answer on the register stack for the comparison
// and stores the narrowed copy, and it is the narrowed copy that is handed on
// later, so both are kept apart here.
//
//   if (!(measured < reach*reach)) next
//
// `test ah,0x5 ; jp` leaves on anything but strictly-less, so a NaN drops the
// item.
//
// -- overlapping in height ---------------------------------------------------
//
//   low  = (item[0x04] <  item[0x14]) ? item[0x04] : item[0x14]
//   if (!(local.y + reach > low)) next
//   high = (item[0x04] >  item[0x14]) ? item[0x04] : item[0x14]
//   if (local.y - reach > high) next
//
// The two are written as separate `fld ; fcomp ; test ; branch` pairs with
// opposite masks -- 0x5 for the first, 0x41 for the second -- so they are a
// minimum and a maximum and not one value used twice. Both fall to item[0x14]
// on an unordered answer. The second test's `test ah,0x41 ; jp` leaves on
// greater *or* unordered, which is why it is written here as the rejection it
// is rather than as the negation of an acceptance.
//
// -- the transform, built once per entry -------------------------------------
//
// The first item of an entry that gets this far builds the entry's frame:
//
//   copy the transform, force its fourth column to (0, 0, 0, 1),
//   0x005C8CC0(copy)                 cdecl, `ret`, transposes in place
//
// The four stores are `mov DWORD PTR` of 0x00000000 three times and
// 0x3F800000 once, which is 1.0f. Both copies here are `rep movsd` written as
// that instruction: at -O3 a loop or a struct assignment becomes a call to
// memcpy and the original makes no call there.
//
// -- the record ----------------------------------------------------------------
//
//   item -> 0x20 bytes of copy
//   0x00486610(copy,        frame, copy)        in place
//   0x00486610(copy + 0x10, frame, copy + 0x10) in place
//
// Both are called with the same pointer as source and destination, which
// 0x00486610 allows: it reads all three components of its source into
// registers before it writes anything. That is reproduced literally rather
// than routed through a temporary.
//
//   copy -> the first 0x20 bytes of the record
//   record[0x20] = *(int*)(list + list.word[0x02] + list.word[0x06]
//                          + 0x10 + copy[0x0C] * 4)
//   record[0x24] = the measured distance
//
// The two word offsets are added together, which reads as an oversight and is
// not one: `movzx edx,WORD PTR [eax+0x6] ; add edx,eax` and `movzx eax,WORD
// PTR [eax+0x2]` are both live at the `mov edx,DWORD PTR [eax+ecx*1]`, and the
// address is their sum. copy[0x0C] is a byte of the item after both
// transforms, not before.
//
//   0x0077CB70(&found, collection[0x04], collection[0x08], record, 0)
//                                     cdecl, `ret`, five arguments
//   0x00780960(&distance, found, record)   thiscall on the collection, `ret 0xc`
//
// Стендом не сверяется, и это свойство тела, а не отложенная работа. Обход по
// вызываемым — 202 тела, и в нём лежит вся служебная часть рантайма: пул
// берёт критические секции (`InitializeCriticalSection` из 0x007EC1A7,
// `EnterCriticalSection` из 0x007EC1BD), сторожит указатели `IsBadReadPtr`
// (0x00465110), считает время `QueryPerformanceCounter` (0x00464510) и
// бросает через `RaiseException` (0x007C56B0). Стенд импортов не разрешает по
// построению (см. tests/diff/image.h): он раскладывает секции образа по их
// адресам и таблицу импорта не строит, так что любой такой вызов ушёл бы по
// незаполненному слоту. Проверка одна — прогон.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline unsigned short Word(const void* base, unsigned offset) {
    return *reinterpret_cast<const unsigned short*>(
        static_cast<const unsigned char*>(base) + offset);
}

// `rep movsd`, written as the instruction the original uses.
inline void CopyWords(void* destination, const void* source, unsigned words) {
    void* to = destination;
    const void* from = source;
    unsigned count = words;
    __asm__ __volatile__("rep movsl"
                         : "+D"(to), "+S"(from), "+c"(count)
                         :
                         : "memory");
}

// 0x00486610 -- UMath::RotateTranslate, cdecl, three stack arguments.
inline void RotateTranslate(const void* source, const void* matrix,
                            void* out) {
    ::nfs::CodeAt<void(const void*, const void*, void*)>(0x00486610u)(
        source, matrix, out);
}

}  // namespace

void NFS_THISCALL CollectItemsNearPoint_7844f0(void* self, void* collection,
                                               void* pool, const float* probe,
                                               float reach) {
    // 0x0077F970 -- thiscall, `ret 0x4`.
    ::nfs::Named<void NFS_THISCALL(void*, unsigned)>(&::nfs::stl::Reserve40_77f970)(collection,
                                                                   0x15u);

    const float reachSquared =
        static_cast<float>(static_cast<long double>(reach) * reach);

    unsigned char** cursor = At<unsigned char**>(pool, 0x04);
    if (cursor == At<unsigned char**>(pool, 0x08)) {
        return;
    }

    do {
        unsigned char* const entry = *cursor;

        // The list is read only once the entry's own gate has passed; the
        // original does not touch +0x1C before the `jne`.
        if ((At<unsigned>(self, 0x00) & Word(entry, 0x12)) == 0) {
          unsigned char* const list = At<unsigned char*>(entry, 0x1c);
          if (list != nullptr && Word(list, 0x04) != 0) {
            unsigned char transform[0x40];
            // 0x007632B0 -- thiscall, `ret 0x8`.
            ::nfs::CodeAt<void NFS_THISCALL(void*, void*, unsigned)>(0x007632b0u)(entry, transform, 1u);

            float local[3];
            RotateTranslate(probe, transform, local);

            unsigned char frame[0x40];
            bool prepared = false;

            unsigned char* item = list + 0x10 + Word(list, 0x02);
            for (int index = 0; index < static_cast<int>(Word(list, 0x04));
                 ++index, item += 0x20) {
                if ((*static_cast<unsigned char*>(self) & item[0x0d]) != 0) {
                    continue;
                }

                // 0x007627B0 -- thiscall, `ret 0x4`, answer in st(0).
                const long double measured =
                    ::nfs::CodeAt<long double NFS_THISCALL(void*, const float*)>(0x007627b0u)(item, local);
                float distance = static_cast<float>(measured);
                if (!(measured < reachSquared)) {
                    continue;
                }

                const float first = At<float>(item, 0x04);
                const float second = At<float>(item, 0x14);
                const float low = (first < second) ? first : second;
                if (!(static_cast<long double>(local[1]) + reach > low)) {
                    continue;
                }
                const float high = (first > second) ? first : second;
                if (static_cast<long double>(local[1]) - reach > high) {
                    continue;
                }

                if (!prepared) {
                    CopyWords(frame, transform, 0x10);
                    At<unsigned>(frame, 0x0c) = 0u;
                    At<unsigned>(frame, 0x1c) = 0u;
                    At<unsigned>(frame, 0x2c) = 0u;
                    At<unsigned>(frame, 0x3c) = 0x3f800000u;  // 1.0f
                    // 0x005C8CC0 -- cdecl, `ret`, works in place.
                    ::nfs::Named<void(void*)>(&::nfs::math::InvertRigidTransformInPlace)(frame);
                    prepared = true;
                }

                unsigned char copy[0x20];
                CopyWords(copy, item, 0x8);
                RotateTranslate(copy, frame, copy);
                RotateTranslate(copy + 0x10, frame, copy + 0x10);

                unsigned char record[0x28];
                CopyWords(record, copy, 0x8);

                unsigned char* const table =
                    list + Word(list, 0x02) + Word(list, 0x06) + 0x10;
                At<int>(record, 0x20) =
                    *reinterpret_cast<const int*>(table + copy[0x0c] * 4);
                At<float>(record, 0x24) = distance;

                void* found;
                // 0x0077CB70 -- cdecl, `ret`, five stack arguments.
                ::nfs::CodeAt<void(void**, void*, void*, void*, unsigned)>(0x0077cb70u)(&found, At<void*>(collection, 0x04),
                                 At<void*>(collection, 0x08), record, 0u);

                // 0x00780960 -- thiscall on the collection, `ret 0xc`. Its
                // first argument is the distance's own slot, not a copy of it:
                // `lea eax,[esp+0x20]` names the slot `fst` filled above.
                ::nfs::CodeAt<void NFS_THISCALL(void*, float*, void*, void*)>(0x00780960u)(collection, &distance, found, record);
            }
          }
        }

        ++cursor;
    } while (cursor != At<unsigned char**>(pool, 0x08));
}

}  // namespace nfs::math

NFS_BIND_CODE(0x007844f0, nfs::math::CollectItemsNearPoint_7844f0);
NFS_DIAGNOSTIC_CODE(0x007844f0, nfs::math::CollectItemsNearPoint_7844f0);
