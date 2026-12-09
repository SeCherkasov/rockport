#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/ai/legacy/getspeedlimit.h"
#include "core/original.h"
#include "game/ai/pursuit/aipursuit.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {

namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Одного широкого операнда довольно, чтобы операция шла во всю ширину; имя
// `long double` над двумя float широкой её не делает.
inline long double Wide(float value) { return value; }

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(base) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// Корень пишется одной инструкцией, а не через sqrtl: библиотечный вызов
// сторожит отрицательный аргумент и трогает errno, а оригинал на 0x00407968
// исполняет ровно `fsqrt` и на отрицательном отдаёт не-число.
inline long double Root(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

// Округление, которого тип не обещает: `const float x = <выражение из одних
// float>` при -O3 оставляет значение на регистровом стеке во всю ширину.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

}  // namespace

// 0x00407940. Корень квадратного уравнения, поделённый на скорость, с которой
// его отрабатывают, и сама эта скорость взята не меньше удвоенного модуля
// первого аргумента.
//
// Округляет оригинал дважды и оба раза в свои же слоты аргументов: |first| в
// [esp+0xc] на 0x00407950 и удвоенное значение в [esp+0x10] на 0x0040798F.
// Соглашение cdecl, поэтому слоты снимает вызывающий и порча их безвредна.
//
// Полярности, по одной паре за раз:
//   0x00407978  test ah,0x41 + jne  -- !(0.1 > rate); несравнимое берёт rate
//   0x0040799D  test ah,0x41 + je   -- ratio > doubled строго и определённо
long double GetSpeedLimit(float first, float second, float third,
                          float rate) {
    long double result;
    // Preserve the original operations, both incoming-word writes, status-word
    // gates and the caller's x87 control word, without extra rounding.
    asm volatile(
        "flds %[third]\n\t"
        "fmuls " NFS_ASM_AT(rdata_00890D58, +0x0, 0x00890d58) "\n\t"
        "flds %[first]\n\t"
        "fabs\n\t"
        "fstps %[third]\n\t"
        "fld %%st(0)\n\t"
        "fmul %%st(1), %%st\n\t"
        "flds %[third]\n\t"
        "fmuls %[second]\n\t"
        "fmuls " NFS_ASM_AT(rdata_00890D5C, +0x0, 0x00890d5c) "\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fsqrt\n\t"
        "faddp %%st, %%st(1)\n\t"
        "flds " NFS_ASM_AT(earlySharedFloat0p1, +0x0, 0x00890cd4) "\n\t"
        "fcomps %[rate]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne 1f\n\t"
        "flds " NFS_ASM_AT(earlySharedFloat0p1, +0x0, 0x00890cd4) "\n\t"
        "jmp 2f\n\t"
        "1: flds %[rate]\n\t"
        "2: flds %[third]\n\t"
        "fadd %%st(0), %%st\n\t"
        "fstps %[rate]\n\t"
        "fld %%st(1)\n\t"
        // Original DE F1: FDIVRP ST(1),ST; avoid GAS's reversed names.
        ".byte 0xde, 0xf1\n\t"
        "fcoms %[rate]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "je 3f\n\t"
        "fstp %%st(0)\n\t"
        "flds %[rate]\n\t"
        "3: fxch %%st(1)\n\t"
        "fdiv %%st(1), %%st\n\t"
        "fxch %%st(1)\n\t"
        "fstp %%st(0)\n\t"
        : "=t" (result), [third] "+m" (third), [rate] "+m" (rate)
        : [first] "m" (first), [second] "m" (second)
        : "eax", "st(1)", "st(2)", "cc", "memory");
    return result;
}

// 0x0040A560. Половина первого аргумента плюс второй, зажатая снизу 4.4703 при
// отрицательном первом и сверху большим из 11.1757 и 1.2*second при остальных.
//
// Две ветви считают одно и то же выражение, но отдают его в разных ширинах:
// отрицательная -- прямо с регистрового стека, вторая -- через слот аргумента
// на 0x0040A597. Одной переменной этого не записать.
//
// Полярности:
//   0x0040A57A  test ah,0x5  + jp   -- !(first < 0); несравнимое идёт вправо
//   0x0040A589  test ah,0x41 + jne  -- !(4.4703 > ramp)
//   0x0040A5AF  test ah,0x41 + jne  -- !(11.1757 > capped)
//   0x0040A5C2  test ah,0x5  + jnp  -- cap < value строго и определённо
__attribute__((naked)) long double SignedRampWithCaps_40a560(float first, float second) {
    asm volatile(
        "flds 4(%esp)\n\tfcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tflds 4(%esp)\n\t"
        "fmuls " NFS_ASM_AT(earlySharedFloatHalf, +0x0, 0x00890634) "\n\tfnstsw %ax\n\tfadds 8(%esp)\n\t"
        "testb $5,%ah\n\tjp 1f\n\tflds " NFS_ASM_AT(rdata_00890E08, +0x0, 0x00890e08) "\n\t"
        "fcomp %st(1)\n\tfnstsw %ax\n\ttestb $65,%ah\n\tjne 3f\n\t"
        "fstp %st(0)\n\tflds " NFS_ASM_AT(rdata_00890E08, +0x0, 0x00890e08) "\n\tret\n\t"
        "1: fstps 4(%esp)\n\tflds 8(%esp)\n\tfmuls " NFS_ASM_AT(earlySharedFloat1p2, +0x0, 0x00890e04) "\n\t"
        "flds " NFS_ASM_AT(rdata_00890E00, +0x0, 0x00890e00) "\n\tfcomp %st(1)\n\tfnstsw %ax\n\t"
        "testb $65,%ah\n\tjne 2f\n\tfstp %st(0)\n\tflds " NFS_ASM_AT(rdata_00890E00, +0x0, 0x00890e00) "\n\t"
        "2: fcoms 4(%esp)\n\tfnstsw %ax\n\ttestb $5,%ah\n\tjnp 3f\n\t"
        "fstp %st(0)\n\tflds 4(%esp)\n\t3: ret");
}

// 0x0040AEC0. Пока поле +0xDC больше 0.03, ответ идёт от +0x110 к единице
// долей 0.2*(+0xDC), не переходя единицы; ниже этого порога ответ решает
// поле +0xFC: не меньше 0.05 -- отдаётся -1.0, меньше -- само +0x110.
//
// Полярности:
//   0x0040AECE  test ah,0x41 + jne  -- !(+0xDC > 0.03); несравнимое вниз
//   0x0040AEE9  test ah,0x5  + jp   -- !(1.0 < scaled)
//   0x0040AF19  test ah,0x1  + jne  -- обычное +0xFC >= 0.05, без отрицания
__attribute__((naked)) long double NFS_THISCALL AIPursuit_TimeUntilBusted(void* self) {
    asm volatile(
        "flds 220(%ecx)\n\tfcomps " NFS_ASM_AT(earlySharedFloat0p03, +0x0, 0x00890eac) "\n\t"
        "fnstsw %ax\n\ttestb $65,%ah\n\tjne 2f\n\tflds 220(%ecx)\n\t"
        "fmuls " NFS_ASM_AT(aiOneFifth, +0x0, 0x00890864) "\n\tflds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "fcomp %st(1)\n\tfnstsw %ax\n\ttestb $5,%ah\n\tjp 1f\n\t"
        "fstp %st(0)\n\tflds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "1: flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\tfsubs 272(%ecx)\n\t"
        "fmulp %st,%st(1)\n\tfadds 272(%ecx)\n\tret\n\t"
        "2: flds 252(%ecx)\n\tfcomps " NFS_ASM_AT(earlySharedFloat0p05, +0x0, 0x00890ea8) "\n\t"
        "fnstsw %ax\n\ttestb $1,%ah\n\tjne 3f\n\t"
        "flds " NFS_ASM_AT(earlySharedFloatNegativeOne, +0x0, 0x00890da8) "\n\tret\n\t3: flds 272(%ecx)\n\tret");
}


}  // namespace nfs::ai

NFS_BIND_CODE(0x00407940, nfs::ai::GetSpeedLimit);
NFS_DIAGNOSTIC_CODE(0x00407940, nfs::ai::GetSpeedLimit);
NFS_BIND_CODE(0x0040a560, nfs::ai::SignedRampWithCaps_40a560);
NFS_DIAGNOSTIC_CODE(0x0040a560, nfs::ai::SignedRampWithCaps_40a560);
NFS_BIND_CODE(0x0040aec0, nfs::ai::AIPursuit_TimeUntilBusted);
NFS_DIAGNOSTIC_CODE(0x0040aec0, nfs::ai::AIPursuit_TimeUntilBusted);
