#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include <initializer_list>

#include "case.h"
#include "game/math/matrices/matrix.h"
#include "game/math/scalar/fixedangle.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/math/legacy/ramp.h"
#include "game/math/legacy/lengthof.h"
#include "game/ai/legacy/getspeedlimit.h"
#include "twin.h"

namespace nfs::math {
float LargerThenCapped(float value, float low, float high);
void Scale3(const float* v, float amount, float* result);
void UMath_ScaleAdd(const float* a, float amount, const float* b, float* result);
}  // namespace nfs::math

namespace {

// The truncate entry takes its argument in ST(0). Replace only that entry
// while running our side of the comparison; other probes call typed bodies
// directly. Restore the original bytes before leaving each comparison.
constexpr unsigned kTruncateAddress = 0x007c4b80u;
unsigned char g_truncateSaved[5];
bool g_ready = false;

bool Prepare() {
    if (g_ready) { return true; }
    if (!::nfs::diff::MakeWritable(kTruncateAddress, sizeof g_truncateSaved)) {
        printf("    не открыть на запись 0x%08x\n", kTruncateAddress);
        return false;
    }
    memcpy(g_truncateSaved, reinterpret_cast<const void*>(kTruncateAddress),
           sizeof g_truncateSaved);
    g_ready = true;
    return true;
}

void InstallTruncate() {
    auto* const at = reinterpret_cast<unsigned char*>(kTruncateAddress);
    const unsigned relative = reinterpret_cast<unsigned>(&nfs::math::TruncateX87ToInt64) -
                              (kTruncateAddress + sizeof g_truncateSaved);
    at[0] = 0xe9;
    memcpy(at + 1, &relative, sizeof relative);
}

void RestoreTruncate() {
    memcpy(reinterpret_cast<void*>(kTruncateAddress), g_truncateSaved,
           sizeof g_truncateSaved);
}

// ------------------------------------------------------------ вызов

// Всё, что прогон кладёт и снимает. Смещения полей зашиты в переходник
// ниже и сверены static_assert.
struct Call {
    unsigned target;
    unsigned depth;      // сколько значений положить на стек x87
    unsigned outDepth;   // сколько снять после вызова (снимаются все 8)
    unsigned argWords;   // слов аргументов на стеке процессора
    unsigned args[4];    // args[0] ближе всех к адресу возврата
    unsigned eaxIn;
    unsigned short cw;
    unsigned short status;
    unsigned short cwOut;
    unsigned short tag;
    int espDelta;
    unsigned csrIn;
    unsigned csrOut;
    unsigned regs[7];    // eax, ecx, edx, ebx, esi, edi, ebp после вызова
    long double in[8];   // in[0] ляжет в st(0)
    long double out[8];  // out[0] снят из st(0)
    unsigned argsOut[4]; // настоящие входные слова цели после возврата
    unsigned compareArgWords;
};

static_assert(offsetof(Call, target) == 0);
static_assert(offsetof(Call, depth) == 4);
static_assert(offsetof(Call, argWords) == 12);
static_assert(offsetof(Call, args) == 16);
static_assert(offsetof(Call, eaxIn) == 32);
static_assert(offsetof(Call, cw) == 36);
static_assert(offsetof(Call, status) == 38);
static_assert(offsetof(Call, cwOut) == 40);
static_assert(offsetof(Call, tag) == 42);
static_assert(offsetof(Call, espDelta) == 44);
static_assert(offsetof(Call, csrIn) == 48);
static_assert(offsetof(Call, csrOut) == 52);
static_assert(offsetof(Call, regs) == 56);
static_assert(offsetof(Call, in) == 84);
static_assert(offsetof(Call, out) == 180);
static_assert(offsetof(Call, argsOut) == 276);
static_assert(offsetof(Call, compareArgWords) == 292);
static_assert(sizeof(long double) == 12);

extern "C" {
Call* g_crtx87_call __asm__("nfs_crtx87_call") __attribute__((used));
unsigned g_crtx87_esp __asm__("nfs_crtx87_esp") __attribute__((used));
unsigned g_crtx87_target __asm__("nfs_crtx87_target") __attribute__((used));
unsigned g_crtx87_esi __asm__("nfs_crtx87_esi") __attribute__((used));
unsigned g_crtx87_env[7] __asm__("nfs_crtx87_env") __attribute__((used));
void CrtX87Run() __asm__("nfs_crtx87_run");
}

// Переходник: сохранить свои регистры, залить стек x87 и слово
// управления, залить 8 КБ стека под собой одним словом (иначе слоты,
// которых тело не пишет, -- второй аргумент в записи отчёта у функции
// одного аргумента, -- несут остатки предыдущего прогона и расходятся
// сами по себе), положить аргументы, заполнить регистры узнаваемыми словами,
// позвать цель, снять всё обратно. Написан на ассемблере целиком: между
// заливкой стека x87 и вызовом компилятор не должен вставить ни одной
// своей инструкции.
__asm__(
    ".text\n"
    ".p2align 4\n"
    "nfs_crtx87_run:\n\t"
    "push   %ebx\n\t"
    "push   %esi\n\t"
    "push   %edi\n\t"
    "push   %ebp\n\t"
    "mov    nfs_crtx87_call, %esi\n\t"
    "mov    (%esi), %eax\n\t"
    "mov    %eax, nfs_crtx87_target\n\t"
    "fninit\n\t"
    "fldcw  36(%esi)\n\t"
    "ldmxcsr 48(%esi)\n\t"
    "mov    4(%esi), %ecx\n"
    "1:\n\t"
    "dec    %ecx\n\t"
    "js     2f\n\t"
    "lea    (%ecx,%ecx,2), %eax\n\t"
    "fldt   84(%esi,%eax,4)\n\t"
    "jmp    1b\n"
    "2:\n\t"
    "mov    %esp, nfs_crtx87_esp\n\t"
    "lea    -0x2000(%esp), %edi\n\t"
    "mov    $0x800, %ecx\n\t"
    "mov    $0xa5a5a5a5, %eax\n\t"
    "cld\n\t"
    "rep stosl\n\t"
    "mov    12(%esi), %ecx\n"
    "3:\n\t"
    "dec    %ecx\n\t"
    "js     4f\n\t"
    "pushl  16(%esi,%ecx,4)\n\t"
    "jmp    3b\n"
    "4:\n\t"
    "mov    32(%esi), %eax\n\t"
    "mov    $0xc1c1c1c1, %ecx\n\t"
    "mov    $0xd1d1d1d1, %edx\n\t"
    "mov    $0xb1b1b1b1, %ebx\n\t"
    "mov    $0x51515151, %esi\n\t"
    "mov    $0xe1e1e1e1, %edi\n\t"
    "mov    $0xf1f1f1f1, %ebp\n\t"
    "call   *nfs_crtx87_target\n\t"
    "mov    %esi, nfs_crtx87_esi\n\t"
    "mov    nfs_crtx87_call, %esi\n\t"
    "mov    %eax, 56(%esi)\n\t"
    "mov    %ecx, 60(%esi)\n\t"
    "mov    %edx, 64(%esi)\n\t"
    "mov    %ebx, 68(%esi)\n\t"
    "mov    nfs_crtx87_esi, %eax\n\t"
    "mov    %eax, 72(%esi)\n\t"
    "mov    %edi, 76(%esi)\n\t"
    "mov    %ebp, 80(%esi)\n\t"
    "mov    %esp, %eax\n\t"
    "sub    nfs_crtx87_esp, %eax\n\t"
    "mov    %eax, 44(%esi)\n\t"
    // Аргументы остаются в памяти даже после RET N. Их адрес восстанавливается
    // из сохранённого ESP до PUSH, а не из ESP, который вернула цель.
    "mov    12(%esi), %ecx\n\t"
    "mov    nfs_crtx87_esp, %edi\n\t"
    "lea    (,%ecx,4), %eax\n\t"
    "sub    %eax, %edi\n\t"
    "xor    %edx, %edx\n"
    "6:\n\t"
    "cmp    %ecx, %edx\n\t"
    "jae    7f\n\t"
    "mov    (%edi,%edx,4), %eax\n\t"
    "mov    %eax, 276(%esi,%edx,4)\n\t"
    "inc    %edx\n\t"
    "jmp    6b\n"
    "7:\n\t"
    "mov    nfs_crtx87_esp, %esp\n\t"
    "fnstsw 38(%esi)\n\t"
    "fnstcw 40(%esi)\n\t"
    "stmxcsr 52(%esi)\n\t"
    "fnstenv nfs_crtx87_env\n\t"
    "mov    nfs_crtx87_env+8, %eax\n\t"
    "mov    %ax, 42(%esi)\n\t"
    "xor    %edx, %edx\n"
    "5:\n\t"
    "lea    (%edx,%edx,2), %eax\n\t"
    "fstpt  180(%esi,%eax,4)\n\t"
    "inc    %edx\n\t"
    "cmp    $8, %edx\n\t"
    "jb     5b\n\t"
    "fninit\n\t"
    "pop    %ebp\n\t"
    "pop    %edi\n\t"
    "pop    %esi\n\t"
    "pop    %ebx\n\t"
    "ret\n");

struct Outcome {
    Call call;
};

void RunOnce(const Call& setup, bool ours, Outcome& outcome) {
    outcome.call = setup;
    if (ours) { InstallTruncate(); }
    g_crtx87_call = &outcome.call;
    CrtX87Run();
    if (ours) { RestoreTruncate(); }
}

int g_printed;

// First register to compare in Call::regs. Some matrix entries use a normal
// C++ ABI and do not promise to preserve EAX, ECX, or EDX.
unsigned g_firstRegister;

// Сравнить два прогона. Печатается не больше двадцати расхождений на
// разбор: одно настоящее расхождение повторяется на тысячах входов.
int Compare(const char* label, const Outcome& ours, const Outcome& theirs) {
    int bad = 0;
    for (unsigned k = 0; k < 8; ++k) {
        bad += memcmp(&ours.call.out[k], &theirs.call.out[k], 10) != 0;
    }
    bad += ours.call.status != theirs.call.status;
    bad += ours.call.cwOut != theirs.call.cwOut;
    bad += ours.call.tag != theirs.call.tag;
    bad += ours.call.espDelta != theirs.call.espDelta;
    bad += (ours.call.csrOut & 0xffffu) != (theirs.call.csrOut & 0xffffu);
    const unsigned regBytes = (7 - g_firstRegister) * 4;
    bad += memcmp(ours.call.regs + g_firstRegister,
                  theirs.call.regs + g_firstRegister, regBytes) != 0;
    const unsigned argBytes = ours.call.compareArgWords * 4;
    bad += memcmp(ours.call.argsOut, theirs.call.argsOut, argBytes) != 0;
    if (bad == 0) { return 0; }
    if (g_printed++ >= 20) { return 1; }
    printf("    %s:\n", label);
    for (unsigned k = 0; k < 8; ++k) {
        char what[16];
        snprintf(what, sizeof what, "st(%u)", k);
        ::nfs::diff::CompareWords(what, &ours.call.out[k],
                                  &theirs.call.out[k], 10);
    }
    ::nfs::diff::CompareWords("слово состояния", &ours.call.status,
                              &theirs.call.status, 2);
    ::nfs::diff::CompareWords("слово управления", &ours.call.cwOut,
                              &theirs.call.cwOut, 2);
    ::nfs::diff::CompareWords("теги", &ours.call.tag, &theirs.call.tag, 2);
    ::nfs::diff::CompareWords("сдвиг esp", &ours.call.espDelta,
                              &theirs.call.espDelta, 4);
    ::nfs::diff::CompareWords("MXCSR", &ours.call.csrOut,
                              &theirs.call.csrOut, 4);
    ::nfs::diff::CompareWords("регистры", ours.call.regs + g_firstRegister,
                              theirs.call.regs + g_firstRegister, regBytes);
    ::nfs::diff::CompareWords("входные слова после возврата", ours.call.argsOut,
                              theirs.call.argsOut, argBytes);
    return 1;
}

int RunBoth(const char* label, const Call& setup) {
    static Outcome theirs;
    static Outcome ours;
    RunOnce(setup, false, theirs);
    RunOnce(setup, true, ours);
    return Compare(label, ours, theirs);
}

// Заполнитель глубины стека: восемь различимых значений.
long double Filler(unsigned k) { return 1000.0L + k * 0.125L; }

// ------------------------------------------------------------ _ftol

// Load exact 80-bit words so the half-unit witnesses below 2^63 never
// pass through double or the compiler's floating-point conversions.
int TruncateCase() {
    if (!Prepare()) { return 1; }
    g_printed = 0;
    g_firstRegister = 0;
    static const struct {
        unsigned long long significand;
        unsigned short signExponent;
    } inputs[] = {
        {0x0000000000000000ull, 0x0000},  // positive_zero
        {0x0000000000000000ull, 0x8000},  // negative_zero
        {0x8000000000000000ull, 0x3ffe},  // positive_half
        {0x8000000000000000ull, 0xbffe},  // negative_half
        {0x8000000000000000ull, 0x3fff},  // positive_one
        {0x8000000000000000ull, 0xbfff},  // negative_one
        {0xc000000000000000ull, 0x3fff},  // positive_one_and_half
        {0xc000000000000000ull, 0xbfff},  // negative_one_and_half
        {0xffffffffffffffffull, 0x3ffe},  // positive_below_one
        {0xffffffffffffffffull, 0xbffe},  // negative_below_one_magnitude
        {0x8000000000000001ull, 0x3fff},  // positive_above_one
        {0x8000000000000001ull, 0xbfff},  // negative_above_one_magnitude
        {0x8000000000000000ull, 0x401f},  // positive_2pow32
        {0x8000000000000000ull, 0xc01f},  // negative_2pow32
        {0x8000000040000000ull, 0x401f},  // positive_2pow32_plus_half
        {0x8000000040000000ull, 0xc01f},  // negative_2pow32_plus_half
        {0xfffffffffffffffeull, 0x403d},  // positive_int64_max
        {0xfffffffffffffffeull, 0xc03d},  // negative_int64_max
        {0xffffffffffffffffull, 0x403d},  // positive_2pow63_minus_half_CONTRAST
        {0xffffffffffffffffull, 0xc03d},  // negative_2pow63_minus_half_CONTRAST
        {0x8000000000000000ull, 0x403e},  // positive_2pow63
        {0x8000000000000000ull, 0xc03e},  // negative_2pow63
        {0x8000000000000001ull, 0x403e},  // positive_2pow63_plus_one
        {0x8000000000000001ull, 0xc03e},  // negative_2pow63_plus_one
        {0x8000000000000000ull, 0x3f69},  // positive_2pow_minus150
        {0x8000000000000000ull, 0xbf69},  // negative_2pow_minus150
        {0x8000000000000000ull, 0x0001},  // positive_min_extended_normal
        {0x8000000000000000ull, 0x8001},  // negative_min_extended_normal
        {0x0000000000000001ull, 0x0000},  // positive_min_extended_denormal
        {0x0000000000000001ull, 0x8000},  // negative_min_extended_denormal
        {0xffffffffffffffffull, 0x7ffe},  // positive_max_extended_finite
        {0xffffffffffffffffull, 0xfffe},  // negative_max_extended_finite
        {0x8000000000000000ull, 0x7fff},  // positive_infinity
        {0x8000000000000000ull, 0xffff},  // negative_infinity
        {0xc000000000000123ull, 0x7fff},  // positive_quiet_nan_payload
        {0xc000000000000123ull, 0xffff},  // negative_quiet_nan_payload
        {0x8000000000000123ull, 0x7fff},  // positive_signaling_nan_payload
        {0x8000000000000123ull, 0xffff},  // negative_signaling_nan_payload
    };
    static const unsigned short controls[] = {
        0x007f, 0x047f, 0x087f, 0x0c7f, 0x027f, 0x067f,
        0x0a7f, 0x0e7f, 0x037f, 0x077f, 0x0b7f, 0x0f7f,
    };
    int bad = 0;
    for (unsigned short cw : controls) {
        for (unsigned depth : {1u, 7u, 8u}) {
            for (unsigned i = 0; i < sizeof inputs / sizeof inputs[0]; ++i) {
                Call call = {};
                call.target = kTruncateAddress;
                call.depth = depth;
                call.cw = cw;
                call.csrIn = 0x1f80u;
                memcpy(&call.in[0], &inputs[i].significand, 8);
                memcpy(reinterpret_cast<unsigned char*>(&call.in[0]) + 8,
                       &inputs[i].signExponent, 2);
                for (unsigned k = 1; k < depth; ++k) {
                    call.in[k] = Filler(k);
                }
                char label[96];
                snprintf(label, sizeof label, "_ftol cw %04x depth %u raw80[%u]",
                         cw, depth, i);
                bad += RunBoth(label, call);
            }
        }
    }
    return bad;
}

// Check the common matrix leaves with live incoming x87 values. Ordinary
// calls do not promise EAX/ECX/EDX, but must preserve the nonvolatile GPRs,
// stack balance, control word and existing x87 values. Raw memory seeds
// retain SNaN payloads without a floating-point conversion in the fixture.
enum class MatrixBoundary { Multiply, TransformFour, Copy, TransformThree };

int MatrixBoundaryCase(MatrixBoundary kind) {
    if (!Prepare()) { return 1; }
    g_printed = 0;
    const bool transform = kind == MatrixBoundary::TransformFour;
    const bool copy = kind == MatrixBoundary::Copy;
    const bool three = kind == MatrixBoundary::TransformThree;
    g_firstRegister = copy || three ? 0 : 3;
    static float left[20], right[20], result[20];
    static unsigned originalMemory[60], ownMemory[60];
    static const unsigned words[] = {
        0, 0x80000000u, 0x3f800000u, 0xbf800000u, 0x3dcccccdu,
        0x3eaaaaabu, 0x0d800000u, 1, 0x007fffffu, 0x00800000u,
        0x7f7fffffu, 0xff7fffffu, 0x7f800000u, 0xff800000u,
        0x7fc00123u, 0xffc00456u, 0x7f800001u, 0xff800123u,
    };
    static const unsigned short controls[] = {
        0x007f, 0x047f, 0x087f, 0x0c7f, 0x027f, 0x067f,
        0x0a7f, 0x0e7f, 0x037f, 0x077f, 0x0b7f, 0x0f7f,
    };
    auto seed = [&](unsigned pattern) {
        for (unsigned k = 0; k < 20; ++k) {
            unsigned a = words[(pattern + k * 5) % 18];
            unsigned b = words[(pattern * 3 + k * 7) % 18];
            memcpy(left + k, &a, 4);
            memcpy(right + k, &b, 4);
        }
        memset(result, 0xa5, sizeof result);
        if (pattern == 0) {
            memset(left, 0, sizeof left);
            memset(right, 0, sizeof right);
            const unsigned one = 0x3f800000u;
            const unsigned tiny = 0x0d800000u;
            const unsigned snan = 0x7f800001u;
            if (copy) {
                memcpy(left + 1, &snan, 4);
                memcpy(left + 2, &tiny, 4);
                memcpy(left + 3, &one, 4);
            } else if (transform || three) {
                memcpy(left, &snan, 4);
                memcpy(left + 2, &tiny, 4);
                memcpy(left + 3, &one, 4);
                memcpy(right + 8, &one, 4);
                memcpy(right + 12, &one, 4);
            } else {
                memcpy(left + 1, &one, 4);
                memcpy(left + 3, &one, 4);
                memcpy(right + 12, &one, 4);
                memcpy(right + 4, &tiny, 4);
                memcpy(right + 1, &snan, 4);
            }
        }
    };
    auto snapshot = [&](unsigned* destination) {
        memcpy(destination, left, sizeof left);
        memcpy(destination + 20, right, sizeof right);
        memcpy(destination + 40, result, sizeof result);
    };
    int bad = 0;
    for (unsigned short cw : controls) {
        for (unsigned depth : {0u, 1u, 6u, 7u, 8u}) {
            for (unsigned pattern = 0; pattern < 6; ++pattern) {
                for (unsigned where = 0; where < 5; ++where) {
                    Call call = {};
                    call.target = copy ? 0x00444fe0u : three ? 0x00401670u :
                                  transform ? 0x004fa510u : 0x005cab00u;
                    call.depth = depth;
                    call.argWords = 3;
                    call.args[0] = reinterpret_cast<unsigned>(left);
                    call.args[1] = reinterpret_cast<unsigned>(right);
                    float* out = where == 0 ? result :
                                 where == 1 ? left : where == 2 ? right :
                                 where == 3 ? left + 1 : right + 1;
                    call.args[2] = reinterpret_cast<unsigned>(out);
                    if (copy) {
                        out = where == 0 ? result : where == 1 ? left :
                              where == 2 ? left + 1 : where == 3 ? left + 4 : right;
                        call.argWords = 2;
                        call.args[0] = reinterpret_cast<unsigned>(out);
                        call.args[1] = reinterpret_cast<unsigned>(left);
                    }
                    call.compareArgWords = copy || three ? call.argWords : 0;
                    call.cw = cw;
                    call.csrIn = 0x1f80u;
                    for (unsigned k = 0; k < depth; ++k) {
                        call.in[k] = Filler(k);
                    }
                    Outcome original, own;
                    seed(pattern);
                    RunOnce(call, false, original);
                    snapshot(originalMemory);
                    seed(pattern);
                    call.target = copy ?
                        reinterpret_cast<unsigned>(&nfs::math::CopyMatrix4x4_444fe0) :
                        three ? reinterpret_cast<unsigned>(&nfs::math::TransformVector_401670) :
                        transform ?
                        reinterpret_cast<unsigned>(&nfs::math::TransformFourVector) :
                        reinterpret_cast<unsigned>(&nfs::math::MultiplyMatricesBuffered);
                    RunOnce(call, true, own);
                    snapshot(ownMemory);
                    char label[120];
                    snprintf(label, sizeof label,
                             "%s x87 cw %04x depth %u raw[%u] overlap %u",
                             copy ? "CopyMatrix4x4" : three ? "TransformVector" :
                             transform ? "TransformFourVector" : "MultiplyMatricesBuffered",
                             cw, depth, pattern, where);
                    bad += Compare(label, own, original);
                    bad += ::nfs::diff::CompareWords(label, ownMemory,
                                                    originalMemory, sizeof ownMemory);
                }
            }
        }
    }
    return bad;
}

int TransformBoundaryCase() { return MatrixBoundaryCase(MatrixBoundary::TransformFour); }
int MultiplyBoundaryCase() { return MatrixBoundaryCase(MatrixBoundary::Multiply); }
int CopyBoundaryCase() { return MatrixBoundaryCase(MatrixBoundary::Copy); }
int RotateBoundaryCase() { return MatrixBoundaryCase(MatrixBoundary::TransformThree); }

// Сравнить состояние x87 и настоящие аргументы численных листьев, включая
// отдельные SNaN во всех входах. Все IEEE-слова передаются без FLD в стенде.
int NumericBoundaryCase(unsigned target, unsigned ownTarget, unsigned args,
                        const char* name, bool vector) {
    if (!Prepare()) { return 1; }
    g_printed = 0;
    g_firstRegister = 0;
    static const unsigned words[] = {
        0, 0x80000000u, 0x3f800000u, 0xbf800000u, 0x3dcccccdu,
        0x3eaaaaabu, 0x4b800001u, 1, 0x007fffffu, 0x00800000u,
        0x7f7fffffu, 0xff7fffffu, 0x7f800000u, 0xff800000u,
        0x7fc00123u, 0xffc00456u, 0x7f800001u, 0xff800123u,
    };
    static const unsigned short controls[] = {
        0x007f, 0x047f, 0x087f, 0x0c7f, 0x027f, 0x067f,
        0x0a7f, 0x0e7f, 0x037f, 0x077f, 0x0b7f, 0x0f7f,
    };
    alignas(16) unsigned input[3];
    int bad = 0;
    for (unsigned short cw : controls) {
        for (unsigned depth : {0u, 1u, 5u, 6u, 7u, 8u}) {
            for (unsigned varying = 0; varying < (vector ? 3u : args); ++varying) {
                for (unsigned word : words) {
                    Call call = {};
                    call.target = target;
                    call.depth = depth;
                    call.argWords = args;
                    call.compareArgWords = args;
                    call.cw = cw;
                    call.csrIn = 0x1f80u;
                    unsigned seed[4] = {0x3f800000u, 0, 0x3f000000u, 0x3f800000u};
                    seed[varying] = word;
                    if (vector) {
                        memcpy(input, seed, sizeof input);
                        call.args[0] = reinterpret_cast<unsigned>(input);
                    } else {
                        memcpy(call.args, seed, args * 4);
                    }
                    for (unsigned k = 0; k < depth; ++k) { call.in[k] = Filler(k); }
                    Outcome original, own;
                    RunOnce(call, false, original);
                    unsigned originalInput[3];
                    if (vector) { memcpy(originalInput, input, sizeof input); }
                    if (vector) { memcpy(input, seed, sizeof input); }
                    call.target = ownTarget;
                    RunOnce(call, true, own);
                    char label[120];
                    snprintf(label, sizeof label, "%s cw %04x depth %u arg %u raw %08x",
                             name, cw, depth, varying, word);
                    bad += Compare(label, own, original);
                    if (vector) {
                        bad += ::nfs::diff::CompareWords(label, input, originalInput,
                                                       sizeof input);
                    }
                }
            }
        }
    }
    return bad;
}

int RampBoundaryCase() {
    return NumericBoundaryCase(0x00401ae0u,
        reinterpret_cast<unsigned>(&nfs::math::InverseLerp_401ae0), 3, "Ramp", false);
}
int ClampBoundaryCase() {
    return NumericBoundaryCase(0x00402060u,
        reinterpret_cast<unsigned>(&nfs::math::LargerThenCapped), 3, "Clamp", false);
}
int LengthBoundaryCase() {
    return NumericBoundaryCase(0x00410180u,
        reinterpret_cast<unsigned>(&nfs::math::LengthOf_410180), 1, "Length", true);
}
int LimitBoundaryCase() {
    return NumericBoundaryCase(0x00407940u,
        reinterpret_cast<unsigned>(&nfs::ai::GetSpeedLimit), 4, "SpeedLimit", false);
}

// All nine separately checked original aliases use the same peak-one,
// sequential DWORD store contract. Seven retained x87 values leave exactly
// one free slot: caching amount on ST1 would overflow before the first store.
int ScaleBoundaryCase(bool add) {
    if (!Prepare()) { return 1; }
    g_printed = 0;
    g_firstRegister = 0;
    static const unsigned scaleTargets[] = {
        0x004013e0u, 0x00401440u, 0x00401b80u, 0x00486930u, 0x0048da90u,
    };
    static const unsigned addTargets[] = {
        0x004014b0u, 0x00401c10u, 0x004865d0u, 0x00486960u,
    };
    static const unsigned short controls[] = {
        0x007f, 0x047f, 0x087f, 0x0c7f, 0x027f, 0x067f,
        0x0a7f, 0x0e7f, 0x037f, 0x077f, 0x0b7f, 0x0f7f,
    };
    // amount, a.xyz, b.xyz. IEEE words never pass through a host float
    // conversion. Independent NaN payloads and signed zeros expose operand
    // order, while cancellation and subnormals exercise PC/RC and FSTP.
    static const unsigned inputs[][7] = {
        {0x3f8ccccdu, 0x3dcccccdu, 0x3eaaaaabu, 0xbeaaaaabu,
         0xbdccccccu, 0xbeaaaaaau, 0x3eaaaaaau},
        {0x3dcccccdu, 0x00000001u, 0x007fffffu, 0x00800000u,
         0x80000001u, 0x807fffffu, 0x80800000u},
        {0x7f800123u, 0x3f800000u, 0x80000000u, 0x7f7fffffu,
         0xbf800000u, 0x00000000u, 0x00800000u},
        {0xffc00456u, 0x7f800001u, 0x7f800000u, 0x80000000u,
         0x7fc00789u, 0xff800123u, 0xff800000u},
        {0x00000000u, 0xff800000u, 0x7f800123u, 0x7f7fffffu,
         0x80000000u, 0x7f800000u, 0x00000001u},
        {0x7f7fffffu, 0x7f7fffffu, 0xff7fffffu, 0x00800000u,
         0xbf800000u, 0x3f800000u, 0x80000000u},
    };
    static float left[8], right[8], result[8];
    static unsigned originalMemory[24], ownMemory[24];
    const unsigned* targets = add ? addTargets : scaleTargets;
    const unsigned targetCount = add ? sizeof addTargets / sizeof addTargets[0]
                                     : sizeof scaleTargets / sizeof scaleTargets[0];
    auto seed = [&](unsigned pattern) {
        memset(left, 0xa5, sizeof left);
        memset(right, 0xa5, sizeof right);
        memset(result, 0xa5, sizeof result);
        memcpy(left + 2, inputs[pattern] + 1, 3 * sizeof(unsigned));
        memcpy(right + 2, inputs[pattern] + 4, 3 * sizeof(unsigned));
    };
    auto snapshot = [&](unsigned* destination) {
        memcpy(destination, left, sizeof left);
        memcpy(destination + 8, right, sizeof right);
        memcpy(destination + 16, result, sizeof result);
    };
    int bad = 0;
    for (unsigned alias = 0; alias < targetCount; ++alias) {
        for (unsigned short cw : controls) {
            for (unsigned depth : {0u, 7u}) {
                // All aliases exercise the crowded-stack witness; canonical
                // entries additionally cover the empty stack, without
                // multiplying identical baseline grids for the other aliases.
                if (depth == 0 && alias != 0) { continue; }
                for (unsigned pattern = 0; pattern < 6; ++pattern) {
                    for (unsigned where = 0; where < 6; ++where) {
                        float* out = where == 0 ? result + 2 :
                                     where == 1 ? left + 2 :
                                     where == 2 ? right + 2 :
                                     where == 3 ? left + 3 :
                                     where == 4 ? left + 1 : right + 3;
                        Call call = {};
                        call.target = targets[alias];
                        call.depth = depth;
                        call.argWords = add ? 4u : 3u;
                        call.compareArgWords = call.argWords;
                        call.args[0] = reinterpret_cast<unsigned>(left + 2);
                        call.args[1] = inputs[pattern][0];
                        call.args[2] = reinterpret_cast<unsigned>(add ? right + 2 : out);
                        if (add) { call.args[3] = reinterpret_cast<unsigned>(out); }
                        call.eaxIn = 0xa1a1a1a1u;
                        call.cw = cw;
                        call.csrIn = 0x1f80u;
                        for (unsigned k = 0; k < depth; ++k) {
                            call.in[k] = Filler(k);
                        }
                        Outcome original, own;
                        seed(pattern);
                        RunOnce(call, false, original);
                        snapshot(originalMemory);
                        seed(pattern);
                        call.target = add ?
                            reinterpret_cast<unsigned>(&nfs::math::UMath_ScaleAdd) :
                            reinterpret_cast<unsigned>(&nfs::math::Scale3);
                        RunOnce(call, true, own);
                        snapshot(ownMemory);
                        char label[120];
                        snprintf(label, sizeof label,
                                 "%s %08x cw %04x глубина %u raw[%u] overlap %u",
                                 add ? "ScaleAdd" : "Scale3", targets[alias],
                                 cw, depth, pattern, where);
                        bad += Compare(label, own, original);
                        bad += ::nfs::diff::CompareWords(label, ownMemory,
                                                        originalMemory, sizeof ownMemory);
                    }
                }
            }
        }
    }
    return bad;
}

int ScaleBoundaryCase() { return ScaleBoundaryCase(false); }
int ScaleAddBoundaryCase() { return ScaleBoundaryCase(true); }

// Integer witnesses for adjacent WORD samples, threshold neighbours, all
// quadrants and the wide product in FixATan2. INT_MIN is excluded from the
// direct lookup; (0, INT_MIN) would forward that unsafe lookup too. The
// explicit INT_MIN pairs below either take the gate or have a safe ratio.
const int kFixedMagnitudes[] = {
    0x0, 0x1, 0x7ff, 0x800, 0x801, 0xfff,
    0x1000, 0x1001, 0x3f7ff, 0x3f800, 0x3ffff, 0x40000,
    0x40001, 0x43fff, 0x44000, 0x44001, 0x1fbfff, 0x1fc000,
    0x1fffff, 0x200000, 0x200001, 0x2000ff, 0x200100, 0x7fffff,
    0x800000, 0xfffffe, 0xffffff, 0x1000000, 0x1000001, 0x7fffffff,
};
const int kFixedPairs[][2] = {
    {0, 0}, {0, 1}, {1, 0},
    {1, 1}, {1, 4}, {1, 5},
    {1, 31}, {1, 32}, {1, 33},
    {1, 255}, {1, 256}, {1, 257},
    {1, 16383}, {1, 16384}, {1, 16385},
    {2, 32767}, {2, 32768}, {2, 32769},
    {65536, 262144}, {65536, 262153}, {65536, 65536},
    {65536, 131072}, {131071, 2147483647}, {131072, 2147483647},
    {2147483647, 2147483647},
};
const int kFixedSafeEdges[][2] = {
    {(-2147483647 - 1), 0},
    {(-2147483647 - 1), 1},
    {(-2147483647 - 1), -1},
    {(-2147483647 - 1), (-2147483647 - 1)},
    {1, (-2147483647 - 1)},
    {2, (-2147483647 - 1)},
    {32768, (-2147483647 - 1)},
    {65536, (-2147483647 - 1)},
    {2147483647, (-2147483647 - 1)},
};

int FixedAngleBoundaryCase(bool two) {
    if (!Prepare()) { return 1; }
    g_printed = 0;
    g_firstRegister = 0;
    static const unsigned short controls[] = {
        0x007f, 0x047f, 0x087f, 0x0c7f, 0x027f, 0x067f,
        0x0a7f, 0x0e7f, 0x037f, 0x077f, 0x0b7f, 0x0f7f,
    };
    int bad = 0;
    auto compare = [&](int y, int x, unsigned short cw, unsigned depth) {
        Call call = {};
        call.target = two ? 0x0045e0d0u : 0x0045e030u;
        call.depth = depth;
        call.argWords = two ? 2u : 1u;
        call.compareArgWords = call.argWords;
        call.args[0] = static_cast<unsigned>(y);
        call.args[1] = static_cast<unsigned>(x);
        call.cw = cw;
        call.csrIn = 0x1f80u;
        for (unsigned k = 0; k < depth; ++k) { call.in[k] = Filler(k); }
        Outcome original, own;
        RunOnce(call, false, original);
        call.target = two ? reinterpret_cast<unsigned>(&nfs::math::FixATan2_45e0d0) :
                            reinterpret_cast<unsigned>(&nfs::math::bFixATan);
        RunOnce(call, true, own);
        char label[120];
        snprintf(label, sizeof label, "%s cw %04x depth %u raw %08x %08x",
                 two ? "FixATan2" : "bFixATan", cw, depth,
                 static_cast<unsigned>(y), static_cast<unsigned>(x));
        return Compare(label, own, original);
    };
    for (unsigned short cw : controls) {
        for (unsigned depth : {0u, 1u, 7u, 8u}) {
            if (!two) {
                for (int magnitude : kFixedMagnitudes) {
                    for (unsigned sign = 0; sign < 2; ++sign) {
                        bad += compare(sign ? -magnitude : magnitude, 0, cw, depth);
                    }
                }
            } else {
                for (const auto& pair : kFixedPairs) {
                    for (unsigned sy = 0; sy < 2; ++sy) {
                        for (unsigned sx = 0; sx < 2; ++sx) {
                            bad += compare(sy ? -pair[0] : pair[0],
                                           sx ? -pair[1] : pair[1], cw, depth);
                        }
                    }
                }
                for (const auto& pair : kFixedSafeEdges) {
                    bad += compare(pair[0], pair[1], cw, depth);
                }
            }
        }
    }
    return bad;
}

int FixedATanBoundaryCase() { return FixedAngleBoundaryCase(false); }
int FixedATan2BoundaryCase() { return FixedAngleBoundaryCase(true); }

}  // namespace

NFS_DIFF_CASE(0x007c4b80, "TruncateToInt64", TruncateCase);
NFS_DIFF_CASE(0x004fa510, "TransformFourVector x87 state", TransformBoundaryCase);
NFS_DIFF_CASE(0x005cab00, "MultiplyMatricesBuffered x87 state", MultiplyBoundaryCase);
NFS_DIFF_CASE(0x00444fe0, "CopyMatrix4x4 x87 and argument state", CopyBoundaryCase);
NFS_DIFF_CASE(0x00401670, "TransformVector x87 and argument state", RotateBoundaryCase);
NFS_DIFF_CASE(0x00401ae0, "Ramp x87 and argument state", RampBoundaryCase);
NFS_DIFF_CASE(0x00402060, "Clamp x87 and argument state", ClampBoundaryCase);
NFS_DIFF_CASE(0x00410180, "Length x87 and argument state", LengthBoundaryCase);
NFS_DIFF_CASE(0x00407940, "SpeedLimit x87 and argument state", LimitBoundaryCase);
NFS_DIFF_CASE(0x004013e0, "Scale3 raw x87 and argument state", ScaleBoundaryCase);
NFS_DIFF_CASE(0x004014b0, "ScaleAdd raw x87 and argument state", ScaleAddBoundaryCase);
NFS_DIFF_CASE(0x0045e030, "bFixATan integer and raw state", FixedATanBoundaryCase);
NFS_DIFF_CASE(0x0045e0d0, "FixATan2 integer and raw state", FixedATan2BoundaryCase);
