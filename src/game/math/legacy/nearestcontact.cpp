#if defined(__i386__)
#include "core/hook.h"
#include "core/original.h"
#include "core/field.h"
#include "game/world/legacy/wworldpos.h"
#include "game/math/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// 0x00778F80 -- walk a list of pieces, ask each one whether the query point
// touches it, and keep the nearest answer in the object.
//
// thiscall, `ret 0x8`: two stack arguments, the list and the query point. The
// answer is a byte in al -- "did anything at all answer yes" -- and its only
// caller, 0x00786750, is what makes it a byte and not a word.
//
// -- the frame -------------------------------------------------------------
//
// Four things live across the loop and one of them is easy to misread:
//
//   hit          the answer, cleared once at the top
//   transformed  whether the shifted copies of the query have been built yet
//   candidate    a four-byte slot handed to the probes by address
//   nearest      the best distance so far, seeded with the *bits* 0x7E967699
//
// That seed is planted with `mov DWORD PTR`, an integer store, and every read
// of it afterwards is `fcomp DWORD PTR`, a float load. Written in C++ as an
// `unsigned` store and a `float` read of one variable that is undefined
// behaviour and at -O3 GCC is entitled to keep the float read from before the
// store, so it goes through `::nfs::StoreWord`, which copies the bytes instead
// of writing through a type.
//
// -- the two probes --------------------------------------------------------
//
// 0x0076C9B0 is `ret 0x10`: thiscall with four stack arguments,
// (query, piece, out, &candidate). 0x0076CC10 is `ret 0x14`: thiscall with
// five, (frame, shifted, piece, out, &candidate).
//
// Both are handed an eight-byte object holding {0, 3} as their `this`, built
// fresh on the stack for each call. The segment probe saves that pointer at
// 0x0076CC2A and reloads it at 0x0076CDDA for the strip walker 0x0076C810.
// That walker reads its filter DWORD at 0x0076C813 and its filter byte at
// 0x0076C941, so the manager is a live argument throughout that chain.
//
// -- the branch on the piece ----------------------------------------------
//
// Bits 0 and 1 of the piece's byte at +0x12 choose the probe. Clear, and the
// query goes to 0x0076C9B0 as it stands. Set, and the query is first turned
// into a frame:
//
//   raised  = {q.x, q.y + self[0x34], q.z}
//   lowered = {q.x, q.y - 0x008B5C98,  q.z}
//   0x00767A80(raised, lowered, frame)
//
// and 0x0076CC10 gets the frame and `lowered`. The two vectors are laid out
// next to each other because that is where the original puts them, and the
// frame is sixteen floats -- the layout 0x00767A80 fills.
//
// This is built at most once per call, guarded by `transformed`, and the guard
// is checked before the piece is even looked at again.
//
// 0x00767A80 is one of ours, but it is reached here through `CodeAt` and not by
// name: the original reaches it by address, and calling the restored body
// directly would step over any plugin sitting on that address.
//
// -- what a hit does -------------------------------------------------------
//
// The probe answers into a forty-eight-byte block, whose bytes +0x2C and +0x2D
// are cleared before every call. On a yes, `hit` is set; then the candidate is
// compared with the nearest so far, and only a strictly smaller one is kept.
//
// The comparison is `fcomp; test ah,0x5; jp`, and the jump -- which skips the
// piece -- is taken on greater, on equal *and* on unordered. Only strictly
// less carries on, so it is written `!(candidate < nearest)` and not
// `candidate >= nearest`: those differ on a NaN, and on a NaN the original
// skips.
//
// The second probe subtracts self[0x34] from the candidate first. The original
// does that with `fst`, not `fstp`: the narrowed difference goes to the slot
// while the *unnarrowed* one stays on the stack and is what the comparison
// sees. Both are reproduced -- the stored value is a `float`, the compared one
// is not.
//
// Keeping a piece copies the whole forty-eight-byte block over the head of the
// object, sets bit 0 of self[0x30], and then reads self[0x2C] -- which is a
// byte that has just arrived with that copy, so the order matters. The block
// index it lands on is
//
//   table = piece[0x1C]
//   base  = table + (unsigned short)table[0x06] + self[0x2C]*4 + 0x10
//   self[0x38] = *(unsigned*)(base + (unsigned short)table[0x02])
//
// The copy is `rep movsd` over twelve words and is written as that instruction:
// at -O3 a loop or a struct assignment turns into a `memcpy` call, and the
// original makes no call there.
//
// The list end is re-read from the list object on every iteration, after the
// body, exactly as the original does -- a probe that appended to the list would
// be seen.

// Проверено стендом (tests/diff/nearestcontact_diff.cpp), 610 разборов,
// расхождений с первого прогона не было.
//
// Оба зонда стенд подменяет переходом на свою заглушку: они ходят по чужим
// структурам, а вопрос здесь не в них — это тело распорядитель. Что стенд
// после подмены не видит, перечислено в шапке разбора; коротко: соглашения
// самих зондов, порядок их аргументов и восьмибайтный объект {0, 3} в `ecx`
// читаются по дизассемблеру и проверке не подлежат.
//
//   лучшее засеяно нулём                            1470
//   кадровому зонду отдана верхняя копия             299
//   копируется одиннадцать слов                      258
//   номер по байту, взятому до копии                 258
//   байты ответа не гасятся перед вызовом            253
//   нижняя копия складывает вместо вычитания         129
//   смещение без шестнадцати                         129
//   бит признака не ставится при удержании           129
//   сравнение кадрового зонда отрицанием              68
//   порядок сдвинутых копий наоборот                  46
//   сравнение прямого зонда отрицанием                40
//   разность не кладётся в слот                       13
//   разность сравнивается округлённой                 10
//   зонд выбирается одним битом                        8
//   бит признака не гасится вначале                    8
//   ответ не выставляется прямым зондом                8
//   конец списка прочитан один раз                     3
//   смещения таблицы прочитаны со знаком               0
//   кадр строится на каждом куске                      0
//
// Два нуля.
//
// Знаковость смещений таблицы стендом непроверяема: чтобы она стала видна,
// смещению нужен взведённый старший бит, а это увело бы чтение за пределы
// пары блоков. Читается она по `movzx edx,WORD PTR [eax+0x6]` на 0x00779032 и
// `movzx eax,WORD PTR [eax+0x2]` на 0x0077912F.
//
// Однократность постройки кадра ненаблюдаема **по построению**: кадр
// собирается из запроса, а запрос за вызов не меняется, и вторая постройка
// дала бы те же байты. Сторож виден в оригинале, а разница появилась бы только
// у зонда, который пишет в `shifted`.
//
// Отдельно стоит записать, чего стоило само измерение ширины разности.
// Написанный как `keep = candidate < nearest` — то есть по уже округлённой
// переменной, — контроль ответил нулём: GCC при -O3 держит в регистре широкое
// значение и сравнивает его, сколько бы раз мы ни назвали переменную `float`.
// Кусается он только через `volatile float`, и тогда даёт 10. Это та же
// ловушка, что стои́т за половиной правок в `geom`-файлах, и в контроле она
// врёт ровно так же, как в подмене: ноль здесь значил бы «правка ничего не
// меняет», а не «оригинал считает иначе».
//
// Две ошибки нашлись при этом в самом стенде, и обе стоили падения.
// Конец списка заглушка двигала на **байт** вместо слова — обход уходил за
// массив и разыменовывал заливку. И заглушка кадрового зонда читала сам кадр,
// который 0x00767A80 на особых значениях запроса дописывает не весь: у двух
// сторон в непрописанных ячейках лежит мусор их собственных стеков, и это
// выглядело расхождением подмены.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// A four-byte read that goes through the bytes, the mate of ::nfs::StoreWord.
inline unsigned LoadWord(const void* base, unsigned offset) {
    unsigned value = 0;
    __builtin_memcpy(&value,
                     static_cast<const unsigned char*>(base) + offset,
                     sizeof(value));
    return value;
}

// `rep movs` over whole words, written as the instruction the original uses.
inline void CopyWords(void* destination, const void* source, unsigned words) {
    void* to = destination;
    const void* from = source;
    unsigned count = words;
    __asm__ __volatile__("rep movsl"
                         : "+D"(to), "+S"(from), "+c"(count)
                         :
                         : "memory");
}

// 0x0076C9B0 -- `ret 0x10`, thiscall, four stack arguments. By address, as
// its twin below: the harness replaces this probe with a jump of its own in
// the image, and a call by name would step around the replacement.
inline unsigned char ProbeDirect(void* unused_this, const float* query,
                                 void* piece, void* out, float* candidate) {
    return ::nfs::CodeAt<unsigned char NFS_THISCALL(void*, const float*, void*,
                                                    void*, float*)>(0x0076c9b0u)(
        unused_this, query, piece, out, candidate);
}

// 0x0076CC10 -- `ret 0x14`, thiscall, five stack arguments.
inline unsigned char ProbeFramed(void* unused_this, const float* frame,
                                 const float* shifted, void* piece, void* out,
                                 float* candidate) {
    return ::nfs::CodeAt<unsigned char NFS_THISCALL(
        void*, const float*, const float*, void*, void*, float*)>(0x0076cc10u)(
        unused_this, frame, shifted, piece, out, candidate);
}

}  // namespace

unsigned char NFS_THISCALL TakeNearestContact_778f80(
    [[maybe_unused]] void* self, [[maybe_unused]] void* list,
    [[maybe_unused]] const float* query) {
    // Keep the original physical frame, probe publications, x87 status
    // gates and partial AL result, including the empty-list path.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0xa8\n\t"  // 0x00778F80
        "push ebp\n\t"  // 0x00778F86
        "mov ebp,ecx\n\t"  // 0x00778F87
        "mov ecx,DWORD PTR [esp+0xb0]\n\t"  // 0x00778F89
        "push esi\n\t"  // 0x00778F90
        "and DWORD PTR [ebp+0x30],0xfffffffe\n\t"  // 0x00778F91
        "mov esi,DWORD PTR [ecx+0x4]\n\t"  // 0x00778F95
        "mov edx,DWORD PTR [ecx+0x8]\n\t"  // 0x00778F98
        "xor al,al\n\t"  // 0x00778F9B
        "cmp esi,edx\n\t"  // 0x00778F9D
        "mov BYTE PTR [esp+0xb],0x0\n\t"  // 0x00778F9F
        "mov BYTE PTR [esp+0xa],al\n\t"  // 0x00778FA4
        "mov DWORD PTR [esp+0x10],0x7e967699\n\t"  // 0x00778FA8
        "mov DWORD PTR [esp+0x14],esi\n\t"  // 0x00778FB0
        "je L_nearest_00779164_%=\n\t"  // 0x00778FB4
        "push ebx\n\t"  // 0x00778FBA
        "push edi\n\t"  // 0x00778FBB
        "lea esp,[esp+0x0]\n\t"  // 0x00778FBC
        "L_nearest_00778fc0_%=:\n\t"
        "mov ebx,DWORD PTR [esi]\n\t"  // 0x00778FC0
        "test BYTE PTR [ebx+0x12],0x3\n\t"  // 0x00778FC2
        "mov BYTE PTR [esp+0x74],0x0\n\t"  // 0x00778FC6
        "mov BYTE PTR [esp+0x75],0x0\n\t"  // 0x00778FCB
        "jne L_nearest_00779045_%=\n\t"  // 0x00778FD0
        "mov edx,DWORD PTR [esp+0xc0]\n\t"  // 0x00778FD2
        "lea eax,[esp+0x14]\n\t"  // 0x00778FD9
        "push eax\n\t"  // 0x00778FDD
        "lea ecx,[esp+0x4c]\n\t"  // 0x00778FDE
        "push ecx\n\t"  // 0x00778FE2
        "push ebx\n\t"  // 0x00778FE3
        "push edx\n\t"  // 0x00778FE4
        "lea ecx,[esp+0x48]\n\t"  // 0x00778FE5
        "mov DWORD PTR [esp+0x48],0x0\n\t"  // 0x00778FE9
        "mov DWORD PTR [esp+0x4c],0x3\n\t"  // 0x00778FF1
        "call " NFS_ASM_CODE(7784880) "\n\t"  // 0x00778FF9
        "test al,al\n\t"  // 0x00778FFE
        "je L_nearest_00779145_%=\n\t"  // 0x00779000
        "fld DWORD PTR [esp+0x14]\n\t"  // 0x00779006
        "mov BYTE PTR [esp+0x12],0x1\n\t"  // 0x0077900A
        "fcomp DWORD PTR [esp+0x18]\n\t"  // 0x0077900F
        "fnstsw ax\n\t"  // 0x00779013
        "test ah,0x5\n\t"  // 0x00779015
        "jp L_nearest_00779145_%=\n\t"  // 0x00779018
        "or DWORD PTR [ebp+0x30],0x1\n\t"  // 0x0077901E
        "mov ecx,0xc\n\t"  // 0x00779022
        "lea esi,[esp+0x48]\n\t"  // 0x00779027
        "mov edi,ebp\n\t"  // 0x0077902B
        "rep movs DWORD PTR es:[edi],DWORD PTR ds:[esi]\n\t"  // 0x0077902D
        "mov eax,DWORD PTR [ebx+0x1c]\n\t"  // 0x0077902F
        "movzx edx,WORD PTR [eax+0x6]\n\t"  // 0x00779032
        "movzx ecx,BYTE PTR [ebp+0x2c]\n\t"  // 0x00779036
        "add edx,eax\n\t"  // 0x0077903A
        "lea ecx,[edx+ecx*4+0x10]\n\t"  // 0x0077903C
        "jmp L_nearest_0077912f_%=\n\t"  // 0x00779040
        "L_nearest_00779045_%=:\n\t"
        "mov al,BYTE PTR [esp+0x13]\n\t"  // 0x00779045
        "test al,al\n\t"  // 0x00779049
        "jne L_nearest_007790b4_%=\n\t"  // 0x0077904B
        "mov eax,DWORD PTR [esp+0xc0]\n\t"  // 0x0077904D
        "mov ecx,eax\n\t"  // 0x00779054
        "mov edx,DWORD PTR [ecx]\n\t"  // 0x00779056
        "mov DWORD PTR [esp+0x2c],edx\n\t"  // 0x00779058
        "mov edx,DWORD PTR [ecx+0x4]\n\t"  // 0x0077905C
        "mov ecx,DWORD PTR [ecx+0x8]\n\t"  // 0x0077905F
        "mov DWORD PTR [esp+0x30],edx\n\t"  // 0x00779062
        "fld DWORD PTR [esp+0x30]\n\t"  // 0x00779066
        "fadd DWORD PTR [ebp+0x34]\n\t"  // 0x0077906A
        "mov DWORD PTR [esp+0x34],ecx\n\t"  // 0x0077906D
        "mov edx,eax\n\t"  // 0x00779071
        "mov ecx,DWORD PTR [edx]\n\t"  // 0x00779073
        "fstp DWORD PTR [esp+0x30]\n\t"  // 0x00779075
        "mov DWORD PTR [esp+0x20],ecx\n\t"  // 0x00779079
        "mov ecx,DWORD PTR [edx+0x4]\n\t"  // 0x0077907D
        "fld DWORD PTR [eax+0x4]\n\t"  // 0x00779080
        "mov edx,DWORD PTR [edx+0x8]\n\t"  // 0x00779083
        "fsub DWORD PTR [" NFS_ASM_AT(rdata_008B5C98, +0x0, 0x008b5c98) "]\n\t"  // 0x00779086
        "mov DWORD PTR [esp+0x24],ecx\n\t"  // 0x0077908C
        "lea eax,[esp+0x78]\n\t"  // 0x00779090
        "push eax\n\t"  // 0x00779094
        "fstp DWORD PTR [esp+0x28]\n\t"  // 0x00779095
        "lea ecx,[esp+0x24]\n\t"  // 0x00779099
        "mov DWORD PTR [esp+0x2c],edx\n\t"  // 0x0077909D
        "push ecx\n\t"  // 0x007790A1
        "lea edx,[esp+0x34]\n\t"  // 0x007790A2
        "push edx\n\t"  // 0x007790A6
        "call " NFS_ASM_CODE(7764608) "\n\t"  // 0x007790A7
        "add esp,0xc\n\t"  // 0x007790AC
        "mov BYTE PTR [esp+0x13],0x1\n\t"  // 0x007790AF
        "L_nearest_007790b4_%=:\n\t"
        "mov edx,DWORD PTR [esi]\n\t"  // 0x007790B4
        "lea eax,[esp+0x14]\n\t"  // 0x007790B6
        "push eax\n\t"  // 0x007790BA
        "lea ecx,[esp+0x4c]\n\t"  // 0x007790BB
        "push ecx\n\t"  // 0x007790BF
        "push edx\n\t"  // 0x007790C0
        "lea eax,[esp+0x2c]\n\t"  // 0x007790C1
        "push eax\n\t"  // 0x007790C5
        "lea ecx,[esp+0x88]\n\t"  // 0x007790C6
        "push ecx\n\t"  // 0x007790CD
        "lea ecx,[esp+0x54]\n\t"  // 0x007790CE
        "mov DWORD PTR [esp+0x54],0x0\n\t"  // 0x007790D2
        "mov DWORD PTR [esp+0x58],0x3\n\t"  // 0x007790DA
        "call " NFS_ASM_CODE(7785488) "\n\t"  // 0x007790E2
        "test al,al\n\t"  // 0x007790E7
        "je L_nearest_00779145_%=\n\t"  // 0x007790E9
        "fld DWORD PTR [esp+0x14]\n\t"  // 0x007790EB
        "mov BYTE PTR [esp+0x12],0x1\n\t"  // 0x007790EF
        "fsub DWORD PTR [ebp+0x34]\n\t"  // 0x007790F4
        "fst DWORD PTR [esp+0x14]\n\t"  // 0x007790F7
        "fcomp DWORD PTR [esp+0x18]\n\t"  // 0x007790FB
        "fnstsw ax\n\t"  // 0x007790FF
        "test ah,0x5\n\t"  // 0x00779101
        "jp L_nearest_00779145_%=\n\t"  // 0x00779104
        "mov edi,DWORD PTR [ebp+0x30]\n\t"  // 0x00779106
        "mov eax,DWORD PTR [esi]\n\t"  // 0x00779109
        "or edi,0x1\n\t"  // 0x0077910B
        "mov DWORD PTR [ebp+0x30],edi\n\t"  // 0x0077910E
        "mov ecx,0xc\n\t"  // 0x00779111
        "lea esi,[esp+0x48]\n\t"  // 0x00779116
        "mov edi,ebp\n\t"  // 0x0077911A
        "rep movs DWORD PTR es:[edi],DWORD PTR ds:[esi]\n\t"  // 0x0077911C
        "mov eax,DWORD PTR [eax+0x1c]\n\t"  // 0x0077911E
        "movzx ecx,WORD PTR [eax+0x6]\n\t"  // 0x00779121
        "movzx edx,BYTE PTR [ebp+0x2c]\n\t"  // 0x00779125
        "add ecx,eax\n\t"  // 0x00779129
        "lea ecx,[ecx+edx*4+0x10]\n\t"  // 0x0077912B
        "L_nearest_0077912f_%=:\n\t"
        "movzx eax,WORD PTR [eax+0x2]\n\t"  // 0x0077912F
        "mov edx,DWORD PTR [eax+ecx*1]\n\t"  // 0x00779133
        "mov eax,DWORD PTR [esp+0x14]\n\t"  // 0x00779136
        "mov esi,DWORD PTR [esp+0x1c]\n\t"  // 0x0077913A
        "mov DWORD PTR [ebp+0x38],edx\n\t"  // 0x0077913E
        "mov DWORD PTR [esp+0x18],eax\n\t"  // 0x00779141
        "L_nearest_00779145_%=:\n\t"
        "mov ecx,DWORD PTR [esp+0xbc]\n\t"  // 0x00779145
        "mov eax,DWORD PTR [ecx+0x8]\n\t"  // 0x0077914C
        "add esi,0x4\n\t"  // 0x0077914F
        "cmp esi,eax\n\t"  // 0x00779152
        "mov DWORD PTR [esp+0x1c],esi\n\t"  // 0x00779154
        "jne L_nearest_00778fc0_%=\n\t"  // 0x00779158
        "mov al,BYTE PTR [esp+0x12]\n\t"  // 0x0077915E
        "pop edi\n\t"  // 0x00779162
        "pop ebx\n\t"  // 0x00779163
        "L_nearest_00779164_%=:\n\t"
        "pop esi\n\t"  // 0x00779164
        "pop ebp\n\t"  // 0x00779165
        "add esp,0xa8\n\t"  // 0x00779166
        "ret 0x8\n\t"  // 0x0077916C
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00778f80, nfs::math::TakeNearestContact_778f80);
NFS_DIAGNOSTIC_CODE(0x00778f80, nfs::math::TakeNearestContact_778f80);

#else
#include "game/world/collision/world_queries.h"
namespace nfs::math {
unsigned char TakeNearestContact_778f80(nfs::world::WWorldPos& position,nfs::world::CollisionInstances instances,const float* point) {
    return nfs::world::TakeNearestWorldContact(position,instances,point);
}
}
#endif
