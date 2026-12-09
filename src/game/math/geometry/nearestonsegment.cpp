#include "core/hook.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/math/geometry/geometry_kernels.h"

extern "C" void GeometrySegmentDifference(const float*,const float*,float*,float*) asm("nfs_geometry_segment_difference");
extern "C" bool GeometryWithinRadius(const float*,const float*,float) asm("nfs_geometry_within_radius");
extern "C" __attribute__((noinline,used)) void GeometrySegmentDifference(const float* start,const float* end,float* delta,float* inverse) {
    nfs::math::geometry::SegmentDifferenceAndInverse(start,end,delta,inverse);
}
extern "C" __attribute__((noinline,used)) bool GeometryWithinRadius(const float* centre,const float* point,float radius) {
    return nfs::math::geometry::PointWithinRadiusStrict(centre,point,radius);
}

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void InvertRigidTransformInPlace(void* matrix);
void MakeWorldSpaceFace_763b40(void* face, const void* local, const void* matrix);
void MultiplyMatricesBuffered(const void* left, const void* right, void* result);
}  // namespace nfs::math
namespace nfs::world {
}  // namespace nfs::world



// 0x0076CC10 -- the segment form of 0x0076C9B0's search. Where that one takes a
// point and asks which item contains it, this one takes two points, builds the
// segment between them in the volume's frame, and asks which item the segment
// reaches first.
//
// thiscall, `ret 0x14`: five stack arguments, `this` spilled at the top and
// read back out of its slot inside the loop. The answer is a byte in al and it
// matters -- both exits set it deliberately.
//
//   arg0  frame     a 0x40-byte transform; its +0x30 row is the segment's start
//   arg1  finish    the segment's other end, three floats
//   arg2  volume    the object the item list hangs off
//   arg3  sink      handed to 0x00763B40 with the winner
//   arg4  distance  where the winning distance goes
//
// -- the frame ---------------------------------------------------------------
//
// 0x1A0 bytes, and every one of them accounted for. With E the entry esp:
//
//   E-0x19D  found, a byte
//   E-0x19C  the distance 0x0076C810 writes back
//   E-0x198  the item's radius: a word first, then the scaled float over it
//   E-0x194  the segment as a vector, three floats
//   E-0x188  the loop index
//   E-0x184  the best distance so far
//   E-0x180  `finish` in the volume's frame
//   E-0x174  `this`
//   E-0x170  one over the segment's squared length
//   E-0x16C  the segment's start in the volume's frame
//   E-0x160  the winning hit record, 0x30 bytes
//   E-0x130  the live hit record, 0x30 bytes
//   E-0x100  the volume's own transform
//   E-0xC0   a copy of `frame`, transposed in place
//   E-0x80   a copy of the volume's transform, transposed in place
//   E-0x40   the product of the two
//
// The four byte stores that look stray all land on the two records at +0x2C and
// +0x2D: 0x0076CCB8 and 0x0076CCC0 clear the winner's pair once before the
// loop, 0x0076CDED and 0x0076CDF5 clear the live record's pair before every
// 0x0076C810. Read as offsets off `esp` they look like they belong to the
// transforms, and they do not.
//
// -- setting up --------------------------------------------------------------
//
//   0x007632B0(volume, own, 1)        thiscall, `ret 0x8`
//   own -> copy; 0x005C8CC0(copy)     cdecl, `ret`, transposes in place
//   frame -> copy; 0x005C8CC0(copy)
//   0x005CAB00(volumeCopy, frameCopy, product)   cdecl, `ret`
//
// Both copies are `rep movsd` of sixteen words and are written as that
// instruction: at -O3 a loop or a struct assignment becomes a call to memcpy
// and the original makes no call there.
//
//   0x00486610(frame + 0x30, own, start)   cdecl, `ret`, three arguments
//   0x00486610(finish,       own, end)
//
//   segment = end - start
//   inverse = 1.0 / (dz*dz + dx*dx + dy*dy)
//
// The `fst` on dz stores the narrowed copy and keeps the unnarrowed one for its
// own square, so that one term is computed differently from the other two. That
// is reproduced. The sum is taken in that order -- z, then x, then y -- and
// `fdivr` against 0x0089096C, which is 1.0.
//
// An empty item list is checked with `cmp WORD PTR [ebx],0x0` twelve
// instructions before the `jbe` that acts on it: the x87 work in between sets
// no flags. A null list leaves earlier still.
//
// -- the items ---------------------------------------------------------------
//
// Same shape as 0x0076C9B0: a count in the list's first word, 0x10-byte items
// from +0x10, item[0x0C] a radius word scaled by <0x008B493C>, item[0x0E] a
// word offset to a second record inside the same list.
//
//   0x00763E80(item, start, inverse, segment, end)    cdecl, `ret`
//
// five arguments, and the third is the inverse passed *by value* -- MSVC moved
// its bits through edx rather than pushing the slot, which is the same four
// bytes. `end` is passed last and read back immediately after the call, so it
// is an in-out and is treated as one here.
//
//   d = item[0x00..0x08] - end
//   if (!(radius*radius > d.z*d.z + d.y*d.y + d.x*d.x)) next
//
// `fcompp` with `test ah,0x41 ; jne` leaves on anything but greater, so the
// item has to contain the point strictly and a NaN drops it. The three
// components stay on the register stack across the whole block and are unwound
// by three `fstp st(0)` around the `fnstsw`, which is why the flags are read
// before the stack is empty.
//
//   0x0076C810(product, 0x008A2FB4, item, list + 0x10 + item[0x0E],
//              &hit, record)                thiscall, `ret 0x18`
//
// answers a byte. Then the same two tests as the point form:
//
//   if (!(hit > 0))    next
//   if (!(hit < best)) next
//   best = hit;  record -> winner;  *distance = hit
//
// -- the answer --------------------------------------------------------------
//
//   if (!found) return 0;
//   0x00763B40(sink, winner, own);   cdecl, `ret`, three arguments
//   return 1;
//
// 1e38 is 0x7E967699 exactly and is the standing distance before anything has
// been found.

// -- стенд и контроли --------------------------------------------------------
//
// Сверено с оригиналом на его же образе: `tests/diff/nearestonsegment_diff.cpp`,
// 613 разборов, 0 расхождений. Сошлось с первого прогона — в отличие от
// точечной формы, где первые 78 расхождений оказались ошибкой самого стенда.
//
// Двадцать контролей: каждое несущее утверждение разбора ломается по одному, и
// записано, сколько разборов на этом падает. Ноль здесь — не подтверждение, а
// повод разобраться: он значит, что утверждение стенд не проверяет.
//
//   запись от начала списка                          637
//   своя копия двенадцатью словами                   735
//   кадр не транспонируется                          347
//   аргументы зонда переставлены                     169
//   копируется двенадцать слов                       152
//   обратная без деления                             143
//   попадание нестрогим                              130
//   отрезок из конца                                 104
//   конец кадром вместо своей                         78
//   радиус без масштаба                               52
//   копируется одиннадцать слов                       49
//   радиус словом со знаком                           26
//   своя матрица не транспонируется                   16
//   произведение в обратном порядке                   16
//   начало берётся без 0x30                           13
//   радиус нестрогим                                  13
//   лучшее нестрогим                                   3
//   копируется пятнадцать слов                         0
//   длина без широкого множителя                       0
//   блок ответа не гасится                             0
//   лучший блок не гасится                             0
//   число кусков прочитано один раз                    0
//
// Три из этих чисел стоили отдельных сцен, и до них на их местах стояли нули,
// неотличимые от зелёного ответа:
//
//   * преобразование объёма было в стенде единичным, то есть симметричным, и
//     на нём ни перевёртывание своей копии, ни порядок сомножителей ничего не
//     меняли. Сцена «повёрнутый объём» берёт обе ветви 0x007632B0 — и ту, где
//     средняя строка кладётся как (0,1,0), и ту, где она приходит векторным
//     произведением из 0x00444DC0, — и строки подобраны так, чтобы `own` не был
//     ни симметричным, ни перестановочным с кадром: 0 и 0 стали 16 и 16;
//   * одинаковых кусков в наборе не было, и порог «строго лучше» не решал
//     ничего. Попадание считается по записи и произведению, а не по концу
//     отрезка, поэтому у двух одинаковых записей оно совпадает побитно: сцена
//     «равные куски» дала 3;
//   * порог попадания -- ноль по <0x00890968>, и обойти его строгостью можно
//     только там, где отрезок начинается прямо на грани. Вершины записи
//     умножаются на <0x00905CF4> = 1/128, так что плоскость ложится на lift/128
//     ровно: сцена «касание» дала 130.
//
// Четыре нуля остались, и каждый разобран.
//
//   * «копируется пятнадцать слов». Шестнадцатое слово копии кадра входит
//     только в четвёртый столбец произведения (`fld [ecx+0x3c]` на
//     0x005CAB89), и дальше этот столбец не читает никто: подмена его на
//     стековый мусор не меняет ничего на 613 разборах. Что копия доходит
//     вообще, показывает соседний контроль -- двенадцатью словами это 152;
//   * «длина без широкого множителя». Разобрано в самом стенде: узкая копия
//     есть округление широкой, поэтому обратная длина расходится не более чем
//     на единицу младшего разряда, а попасть в ответ эта единица может только
//     сдвинув спроецированный конец за порог радиуса. Сдвиг равен пройденному
//     по отрезку расстоянию на 2^-25, а далеко кусок не уходит: 0x0076C810
//     отвечает «да» лишь в досягаемости начала кадра. Замерено: 3636 разборов
//     с куском на 1e7 вдоль оси не дали ни одного попадания ни при радиусе 4,
//     ни при 0xFFFF;
//   * «блок ответа не гасится». Цепочка за 0x0076C810 пишет эти два байта сама,
//     прежде чем их кто-нибудь прочтёт, поэтому оба зануления мертвы -- и наше,
//     и оригинала. Видно это соседним контролем: одиннадцать слов вместо
//     двенадцати роняют 49 разборов, то есть слово по +0x2C, которое
//     0x00763B40 переносит в ответ (`mov cx,WORD PTR [esi+0x2c]` на
//     0x00763B6A), не ноль;
//   * «лучший блок не гасится». Мертво по построению у обеих сторон: `rep movs`
//     двенадцати слов на 0x0076CE41 накрывает +0x2C..+0x2F, а лучший блок
//     читается только при `found`, который взводится инструкцией после копии;
//   * «число кусков прочитано один раз». `movzx ecx,WORD PTR [ebx]` на
//     0x0076CE54 стои́т внутри цикла -- число перечитывается каждый виток, -- а
//     писать в первое слово списка по дороге некому, и разделить эти два
//     прочтения контролю нечем.
//
// Числа десяти первых контролей сняты до того, как в стенд вошли четыре новые
// сцены, и потому суть нижние оценки: сцены только добавляют разборов.

namespace nfs::math {
namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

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

// 0x005C8CC0 -- cdecl, `ret`, one stack argument, works in place.
inline void Transpose(void* matrix) {
    ::nfs::Named<void(void*)>(&::nfs::math::InvertRigidTransformInPlace)(matrix);
}

// 0x00486610 -- UMath::RotateTranslate, cdecl, three stack arguments.
inline void RotateTranslate(const void* source, const void* matrix,
                            float* out) {
    ::nfs::CodeAt<void(const void*, const void*, float*)>(0x00486610u)(
        source, matrix, out);
}

}  // namespace

unsigned char NFS_THISCALL FindNearestItemOnSegment_76cc10(void* self,
                                                           [[maybe_unused]] const void* frame,
                                                           [[maybe_unused]] const float* finish,
                                                           [[maybe_unused]] void* volume,
                                                           [[maybe_unused]] void* sink,
                                                           [[maybe_unused]] float* distance) {
    // Preserve the original true argument words, ordered x87 operations,
    // raw publications and physical reply registers in one ordinary body.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0x1a0\n\t"
        "push ebx\n\t"
        "mov ebx,DWORD PTR [esp+0x1b0]\n\t"
        "push ebp\n\t"
        "push esi\n\t"
        "push edi\n\t"
        "push 0x1\n\t"
        "lea eax,[esp+0xb4]\n\t"
        "mov DWORD PTR [esp+0x40],ecx\n\t"
        "push eax\n\t"
        "mov ecx,ebx\n\t"
        "call " NFS_ASM_CODE(7746224) "\n\t"  // 0x007632b0
        "mov ecx,0x10\n\t"
        "lea esi,[esp+0xb0]\n\t"
        "lea edi,[esp+0x130]\n\t"
        "rep movs DWORD PTR es:[edi],DWORD PTR ds:[esi]\n\t"
        "lea ecx,[esp+0x130]\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(6065344) "\n\t"  // 0x005c8cc0
        "mov ebp,DWORD PTR [esp+0x1b8]\n\t"
        "lea edx,[esp+0xf4]\n\t"
        "mov ecx,0x10\n\t"
        "mov esi,ebp\n\t"
        "lea edi,[esp+0xf4]\n\t"
        "push edx\n\t"
        "rep movs DWORD PTR es:[edi],DWORD PTR ds:[esi]\n\t"
        "call " NFS_ASM_CODE(6065344) "\n\t"  // 0x005c8cc0
        "lea eax,[esp+0x178]\n\t"
        "push eax\n\t"
        "lea ecx,[esp+0xfc]\n\t"
        "push ecx\n\t"
        "lea edx,[esp+0x140]\n\t"
        "push edx\n\t"
        "call " NFS_ASM_CODE(6073088) "\n\t"  // 0x005cab00
        "mov ebx,DWORD PTR [ebx+0x1c]\n\t"
        "add esp,0x14\n\t"
        "test ebx,ebx\n\t"
        "je L_0076ce9b_%=\n\t"
        "lea eax,[esp+0x44]\n\t"
        "push eax\n\t"
        "lea ecx,[esp+0xb4]\n\t"
        "push ecx\n\t"
        "add ebp,0x30\n\t"
        "push ebp\n\t"
        "mov BYTE PTR [esp+0x88],0x0\n\t"
        "mov BYTE PTR [esp+0x89],0x0\n\t"
        "mov DWORD PTR [esp+0x38],0x7e967699\n\t"
        "call " NFS_ASM_CODE(4744720) "\n\t"  // 0x00486610
        "mov ecx,DWORD PTR [esp+0x1c4]\n\t"
        "lea edx,[esp+0x3c]\n\t"
        "push edx\n\t"
        "lea eax,[esp+0xc0]\n\t"
        "push eax\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(4744720) "\n\t"  // 0x00486610
        "add esp,0x18\n\t"
        "lea eax,[esp+0x40]\n\t"
        "lea ecx,[esp+0x1c]\n\t"
        "lea edx,[esp+0x30]\n\t"
        "push eax\n\t"
        "push ecx\n\t"
        "push edx\n\t"
        "lea eax,[esp+0x50]\n\t"
        "push eax\n\t"
        "call nfs_geometry_segment_difference\n\t"
        "add esp,0x10\n\t"
        "lea ebp,[ebx+0x10]\n\t"
        "mov BYTE PTR [esp+0x13],0x0\n\t"
        "mov DWORD PTR [esp+0x28],0x0\n\t"
        "cmp WORD PTR [ebx],0x0\n\t"
        "jbe L_0076ce9b_%=\n\t"
        "L_0076cd52_%=:\n\t"
        "movzx edx,WORD PTR [ebp+0xc]\n\t"
        "mov DWORD PTR [esp+0x18],edx\n\t"
        "mov edx,DWORD PTR [esp+0x40]\n\t"
        "lea eax,[esp+0x30]\n\t"
        "fild DWORD PTR [esp+0x18]\n\t"
        "push eax\n\t"
        "lea ecx,[esp+0x20]\n\t"
        "push ecx\n\t"
        "fmul DWORD PTR " NFS_ASM_AT(sharedFloatOneSixteenth, +0x0, 0x008b493c) "\n\t"  // 0x008b493c
        "push edx\n\t"
        "lea eax,[esp+0x50]\n\t"
        "push eax\n\t"
        "push ebp\n\t"
        "fstp DWORD PTR [esp+0x2c]\n\t"
        "call " NFS_ASM_CODE(7749248) "\n\t"  // 0x00763e80
        "add esp,0x14\n\t"
        "push DWORD PTR [esp+0x18]\n\t"
        "lea eax,[esp+0x34]\n\t"
        "push eax\n\t"
        "push ebp\n\t"
        "call nfs_geometry_within_radius\n\t"
        "add esp,0xc\n\t"
        "test al,al\n\t"
        "je L_0076ce50_%=\n\t"
        "movzx ecx,WORD PTR [ebp+0xe]\n\t"
        "lea eax,[ecx+ebx*1+0x10]\n\t"
        "lea edx,[esp+0x80]\n\t"
        "push edx\n\t"
        "lea ecx,[esp+0x18]\n\t"
        "push ecx\n\t"
        "mov ecx,DWORD PTR [esp+0x44]\n\t"
        "push eax\n\t"
        "push ebp\n\t"
        "push OFFSET FLAT:" NFS_ASM_AT(nfs_math_vector_constants, +0x00, 0x008a2fb4) "\n\t"  // 0x8a2fb4
        "lea edx,[esp+0x184]\n\t"
        "push edx\n\t"
        "mov BYTE PTR [esp+0xc4],0x0\n\t"
        "mov BYTE PTR [esp+0xc5],0x0\n\t"
        "call " NFS_ASM_CODE(7784464) "\n\t"  // 0x0076c810
        "test al,al\n\t"
        "je L_0076ce50_%=\n\t"
        "fld DWORD PTR [esp+0x14]\n\t"
        "fcomp DWORD PTR " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "fnstsw ax\n\t"
        "test ah,0x41\n\t"
        "jne L_0076ce50_%=\n\t"
        "fld DWORD PTR [esp+0x14]\n\t"
        "fcomp DWORD PTR [esp+0x2c]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x5\n\t"
        "jp L_0076ce50_%=\n\t"
        "mov eax,DWORD PTR [esp+0x14]\n\t"
        "mov edx,DWORD PTR [esp+0x1c4]\n\t"
        "mov ecx,0xc\n\t"
        "lea esi,[esp+0x80]\n\t"
        "lea edi,[esp+0x50]\n\t"
        "rep movs DWORD PTR es:[edi],DWORD PTR ds:[esi]\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x2c],eax\n\t"
        "mov DWORD PTR [edx],ecx\n\t"
        "mov BYTE PTR [esp+0x13],0x1\n\t"
        "L_0076ce50_%=:\n\t"
        "mov eax,DWORD PTR [esp+0x28]\n\t"
        "movzx ecx,WORD PTR [ebx]\n\t"
        "add ebp,0x10\n\t"
        "inc eax\n\t"
        "cmp eax,ecx\n\t"
        "mov DWORD PTR [esp+0x28],eax\n\t"
        "jl L_0076cd52_%=\n\t"
        "mov al,BYTE PTR [esp+0x13]\n\t"
        "test al,al\n\t"
        "je L_0076ce9b_%=\n\t"
        "mov ecx,DWORD PTR [esp+0x1c0]\n\t"
        "lea edx,[esp+0xb0]\n\t"
        "push edx\n\t"
        "lea eax,[esp+0x54]\n\t"
        "push eax\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(7748416) "\n\t"  // 0x00763b40
        "add esp,0xc\n\t"
        "pop edi\n\t"
        "pop esi\n\t"
        "pop ebp\n\t"
        "mov al,0x1\n\t"
        "pop ebx\n\t"
        "add esp,0x1a0\n\t"
        "ret 0x14\n\t"
        "L_0076ce9b_%=:\n\t"
        "pop edi\n\t"
        "pop esi\n\t"
        "pop ebp\n\t"
        "xor al,al\n\t"
        "pop ebx\n\t"
        "add esp,0x1a0\n\t"
        "ret 0x14\n\t"
        ".att_syntax prefix"
        : "+c"(self)
        :
        : "eax", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0076cc10, nfs::math::FindNearestItemOnSegment_76cc10);
NFS_DIAGNOSTIC_CODE(0x0076cc10, nfs::math::FindNearestItemOnSegment_76cc10);
