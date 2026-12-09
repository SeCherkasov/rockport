#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/net/sessions/online_manager_storage.h"
#include "core/original_data/shared/collision_numeric_operands.h"
#include "game/runtime/flow/manager.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::race {
long double NFS_THISCALL HourPhase_735a30(void* self);
}  // namespace nfs::race



// 0x00769360 -- step the sky phase, bounce it off both ends of its range, and
// rebuild the light direction from it.
//
// thiscall, `ret`: no stack arguments, `this` taken with `mov esi,ecx`. It
// answers nothing -- neither of the two callers touches eax after the `call`.
//
// -- the band ----------------------------------------------------------------
//
//   limit = (0x00925E90 == 3) ? 0.35f : 0.05f
//
// written as the two bit patterns 0x3EB33333 and 0x3D4CCCCD, which are exactly
// those two floats. The phase is kept inside [limit, 1 - limit].
//
// -- who owns the phase ------------------------------------------------------
//
// 0x00735620 is thiscall on 0x009B0FA0 with no stack arguments and answers a
// byte. When it answers non-zero the phase is not stepped at all: 0x00735A30 --
// same object, same shape, answering in st(0) -- hands one over and the body
// takes it as given. That is a scripted sky overriding the clock.
//
// Otherwise:
//
//   phase = this[0x00] * 0.05 * (int)this[0x04] * (1/60) * <0x009259BC> + this[0x08]
//
// with the multiplications in the order the original writes them: the runtime
// float at 0x009259BC first, then 1/60 (0x008970F0), then `fimul` against the
// *integer* at this+0x04, then this[0x00], then 0.05 (0x008B5B18), then the old
// phase. `fst` stores it narrowed into this[0x08] and into a slot while the
// unnarrowed value stays on the register stack for the comparison that follows,
// so both are kept here.
//
//   below the floor:  this[0x08] = limit,      this[0x04] = -this[0x04]
//   above the ceiling: this[0x08] = 1 - limit, this[0x04] = -this[0x04]
//
// this[0x04] is the direction of travel, and flipping its sign is the bounce.
// The floor test is `test ah,0x5 ; jp`, so it fires on strictly-less only; the
// ceiling test is `test ah,0x41 ; jne`, so it fires on strictly-greater only.
// A NaN phase takes neither and is left in the field.
//
// The floor branch writes this[0x08] as a word -- `mov DWORD PTR [esi+0x8],eax`
// with the limit's bit pattern in eax -- and the very next thing the body does
// is `fld DWORD PTR [esi+0x8]`. That is one address written as a word and read
// as a float, which is what ::nfs::StoreWord is for; written as a float store
// it would be a different type at the same place and -O3 is entitled to let the
// load skip it.
//
// -- clamping for the direction ----------------------------------------------
//
// The phase is then clamped again, and not with the same polarities:
//
//   x = (phase > limit)      ? phase   : limit        (`test ah,0x41 ; je`)
//   x = ((1 - limit) < x)    ? 1-limit : x            (`test ah,0x5  ; jp`)
//
// so an unordered answer falls to `limit` in the first and keeps `x` in the
// second. This is a second clamp on top of the bounce because the bounce only
// fires on a strict miss and leaves the phase exactly on the edge.
//
// -- the direction -----------------------------------------------------------
//
//   elevation = (float)((x - 0.5) * 3.14159274)
//
// with both constants read as `QWORD PTR`, so the subtraction and the multiply
// are done in double and only the answer is narrowed.
//
// 0x0045DBD0 is sine: it scales its one stack float by 0x008941F0, truncates
// with _ftol and tail-jumps into the table at 0x0045DB30, which is where the
// `ret` lives. Cosine is the same call with 0x00891654 added first, and that
// constant is 1.5707964 -- pi/2. The body spells cosine out that way six times
// rather than having a second entry point, and so does this.
//
// With `e` the elevation, `c` this[0x0C] and `d` this[0x10]:
//
//   this[0x170] = 100000 * (sin(e)*cos(c) + sin(c)*sin(d)*cos(e))
//   this[0x174] = 100000 * (sin(d)*cos(c)*cos(e) + sin(e)*sin(c))
//   this[0x178] = 100000 * cos(e) * cos(d)
//   this[0x17C] = 1.0
//   this[0x18C] = 0
//
// 100000 is 0x00905D44, and it is applied last in each of the first two and in
// the middle of the third -- `cos(e) * 100000 * cos(d)` -- which is the order
// written out below. The two word stores at the end are word stores in the
// original too.
//
// Finally 0x0045F490 is called cdecl with (this+0x180, this+0x170); it reads
// its second argument through ecx, which it loads itself, so nothing has to be
// arranged for it.
//
// The twelve calls to sine are made in the original's order and with the
// original's arguments, which is not the order a reader would choose: MSVC
// interleaved them with the multiplies to keep the register stack shallow, and
// two of the six angles are computed twice. Reordering them would change which
// products are rounded where.

// Проверено стендом (tests/diff/skyphase_diff.cpp), 607 разборов,
// расхождений нет с первого прогона: правок в тело эта проверка не принесла.
// Обратные правки:
//
//   нижний зажим отрицанием `!(phase <= limit)`           36
//   отскок вниз отрицанием `!(stepped >= limit)`          12
//   нижний порог по округлённой фазе                       2
//   верхний порог по широкой фазе                          1
//   верхний зажим отрицанием                               0
//   углы посчитаны по одному разу                          0
//   предел записан вещественным вместо слова               0
//   порядок умножений шага иной                            0
//   половина округлена до умножения на пи                  0
//
// Две единицы и двойка достались дорого: ширина у двух сторожей разная —
// пол сравнивается с тем, что осталось на стеке после `fst`, потолок с тем,
// что `fst` записал, — и разница между ними видна только там, где точная
// сумма и её округление лежат по разные стороны порога. Такой вход подобран
// руками (блок «у порога шага» в разборе); на обычных числах оба сторожа
// отвечают одинаково, и первый набор давал по нулю.
//
// Пять нулей разбираются, и ни один не значит «набор беден».
//
// Верхний зажим не-числа не видит **по построению**: до него фаза уже прошла
// нижний зажим, а тот отдаёт несравнимое пределу. Замечание в разборе выше
// про «unordered keeps x» описывает поведение, которого не достичь.
//
// Углы, посчитанные дважды, дают то же самое: синус — чистая функция, и два
// её вызова с одним аргументом возвращают одни биты. Оригинал считает их
// заново из-за глубины стека сопроцессора, а не ради другого ответа; здесь
// это повторено ради сходства кода, и стенд про это ничего не говорит.
//
// Предел, записанный вещественным вместо слова, на сегодняшней сборке даёт
// тот же код. Слово стои́т здесь не поэтому: два доступа разного типа по
// одному адресу — это право компилятора не заметить запись, и оно не
// зависит от того, воспользовался он им сегодня или нет (`make types`).
//
// Порядок умножений и округление половины не слышны по одной и той же
// причине, и причина эта в самом синусе. 0x0045DBD0 умножает аргумент на
// 0x008941F0, усекает через `_ftol` и берёт у ответа **младшее слово**
// (`movzx eax,WORD PTR [esp+0x4]` на 0x0045DB30), то есть квантует угол
// шагом 2*pi/65536. Разница в последнем бите угла — а больше эти две правки
// и не дают — переживает квантование лишь на самой его ступени, и ни один
// вход набора на ступень не попадает.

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

// 0x0045DBD0 -- cdecl, one stack float, answer in st(0). No `ret` of its own:
// it tail-jumps into 0x0045DB30, and that is where the `ret` is.
inline long double Sine(float angle) {
    return ::nfs::CodeAt<long double(float)>(0x0045dbd0u)(angle);
}

// The same call with pi/2 added, which is how the original spells cosine. The
// sum is narrowed to a float before the call because the original narrows it --
// `fadd ds:0x891654 ; fstp DWORD PTR [...]` and then pushes the stored word.
inline float QuarterTurn(float angle) {
    return static_cast<float>(static_cast<long double>(angle) +
                              NFS_OBJ(sharedHalfPi));
}

}  // namespace

void NFS_THISCALL AdvanceSkyPhase_769360(void* self) {
    const float limit = (NFS_OBJ(publishedGameFlow, .state) == 3u) ? 0.35f : 0.05f;

    // 0x00735620 -- thiscall on 0x009B0FA0, no stack arguments, answers a byte.
    const unsigned char scripted =
        ::nfs::CodeAt<unsigned char NFS_THISCALL(void*)>(0x00735620u)(
            reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)));

    if (scripted != 0) {
        // 0x00735A30 -- same object and shape, answering in st(0).
        At<float>(self, 0x08) = static_cast<float>(
            ::nfs::CodeAt<long double NFS_THISCALL(void*)>(0x00735a30u)(
                reinterpret_cast<void*>(NFS_AT(onlineManagerStorage))));
    } else {
        const int travel = At<int>(self, 0x04);
        const long double stepped =
            static_cast<long double>(NFS_OBJ(bss_009259BC)) *
                NFS_OBJ(sharedFloatOneSixtieth) * travel * At<float>(self, 0x00) *
                NFS_OBJ(sharedFloatOneTwentieth) +
            At<float>(self, 0x08);

        // Two `fst` without a pop: the field takes the narrowed copy while the
        // register stack keeps the wide one for the comparison below.
        At<float>(self, 0x08) = static_cast<float>(stepped);

        if (stepped < limit) {
            ::nfs::StoreWord(self, 0x08, limit);
            At<int>(self, 0x04) = -travel;
        } else {
            const long double roof =
                static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) - limit;
            // Here the *narrowed* copy is reloaded and compared against the
            // wide ceiling: `fld DWORD PTR [esp+0x18] ; fcomp st(1)`.
            if (static_cast<float>(stepped) > roof) {
                At<float>(self, 0x08) = static_cast<float>(roof);
                At<int>(self, 0x04) = -travel;
            }
        }
    }

    // The ceiling is worked out a second time and narrowed into a slot before
    // it is used, which the first one was not.
    const float ceiling = static_cast<float>(
        static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) - limit);

    const float phase = At<float>(self, 0x08);
    float bounded = (phase > limit) ? phase : limit;
    if (ceiling < bounded) {
        bounded = ceiling;
    }

    // Both constants are read as QWORD, so this is done in double and narrowed
    // once at the end.
    const float elevation = static_cast<float>(
        (static_cast<long double>(bounded) - NFS_OBJ(sharedDoubleHalf)) *
        NFS_OBJ(rdata_008B5BF8));

    const float first = At<float>(self, 0x0c);
    const float second = At<float>(self, 0x10);

    const float turnedFirst = QuarterTurn(first);
    const float turnedBlend = QuarterTurn(elevation);

    // Every one of these is narrowed into a stack slot by the original and read
    // back out of it, so each is a float and not a wide register value.
    const float cosFirst = static_cast<float>(Sine(turnedFirst));
    const float cosBlend = static_cast<float>(Sine(turnedBlend));
    const float sinSecond = static_cast<float>(Sine(second));
    const float crossed =
        static_cast<float>(Sine(first) * sinSecond * cosBlend);

    At<float>(self, 0x170) = static_cast<float>(
        (Sine(elevation) * cosFirst + crossed) * NFS_OBJ(data_00905D44));

    // The same three angles again: MSVC did not keep them, and neither does
    // this, because each round trip through a float slot rounds.
    const float cosBlendAgain = static_cast<float>(Sine(turnedBlend));
    const float cosFirstAgain = static_cast<float>(Sine(turnedFirst));
    const float sinFirstAgain = static_cast<float>(Sine(first));
    const float lifted = static_cast<float>(Sine(elevation) * sinFirstAgain);

    At<float>(self, 0x174) = static_cast<float>(
        (Sine(second) * cosFirstAgain * cosBlendAgain + lifted) *
        NFS_OBJ(data_00905D44));

    const float cosSecond = static_cast<float>(Sine(QuarterTurn(second)));
    At<float>(self, 0x178) = static_cast<float>(
        Sine(turnedBlend) * NFS_OBJ(data_00905D44) * cosSecond);

    ::nfs::StoreWord(self, 0x17c, 0x3f800000u);
    ::nfs::StoreWord(self, 0x18c, 0u);

    // 0x0045F490 -- cdecl, two stack arguments; it loads ecx itself.
    ::nfs::CodeAt<void(void*, void*)>(0x0045f490u)(
        static_cast<unsigned char*>(self) + 0x180,
        static_cast<unsigned char*>(self) + 0x170);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00769360, nfs::math::AdvanceSkyPhase_769360);
NFS_DIAGNOSTIC_CODE(0x00769360, nfs::math::AdvanceSkyPhase_769360);
