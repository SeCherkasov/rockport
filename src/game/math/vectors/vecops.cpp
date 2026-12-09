#include "game/math/vectors/vector_arithmetic.h"
#include "game/math/vectors/vector_operations.h"
#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/camera_support_tables.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/math/vectors/spanvector.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/numeric_primitives.h"
#include "core/original_data/shared/objects.h"

#else
#include "game/math/native_transcendentals.h"
#define NFS_THISCALL
#define NFS_STDCALL
#define NFS_FASTCALL
#endif

// The vector arithmetic MSVC inlined into every translation unit that used it:
// dot products, lengths, a componentwise multiply and a scale matrix. Nothing
// here calls anything, everything is x87, and the copies are identical to the
// byte — which is why one implementation stands in for eight of the three-wide
// dot product and six of the three-wide length.
//
// The order of the additions is not incidental and is preserved. The original
// accumulates from the last component down: z*z + y*y first, then x*x. On a
// machine that keeps the running sum in an eighty-bit register the difference
// between that and the other order is below the last bit of a float, but the
// rule here is to write what the original writes, and the order is free.
//
// Everything is a raw float pointer rather than a Vector3 or a Vector4 type.
// The layouts are three and four consecutive floats and that is all that is
// known about them: the same functions are called on things that are plainly
// positions, on things that are plainly colours, and on the first three floats
// of much larger objects.

namespace nfs::math {
#if defined(__i386__)
using Intermediate = float;
#else
using Intermediate = Calculation;
#endif
namespace {

// fsqrt on what is already on the stack. Written as one instruction rather than
// as sqrtf so that it stays one instruction: the library call would set errno
// for a negative argument, which the original does not do and which the game's
// normalise paths would notice.
// The argument is a Calculation and not a float on purpose. Everything the
// original feeds this is already on the x87 stack and has never been rounded;
// a float parameter is a place where it would be, and a vector with a
// component around 1e30 then squares to nothing and the length comes back as
// infinity where the original gives the component back.
inline Calculation Sqrt(Calculation value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Calculation {
#else
    using Real = Intermediate;
#endif

#if defined(__i386__)
    Calculation result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
#else
    return static_cast<Real>(nfs::SquareRoot(static_cast<Real>(value)));
#endif

#if defined(__x86_64__)
    });
#endif
}

float One() {
#if defined(__i386__)
    return ::nfs::shared::FloatOne();
#else
    return 1.0f;
#endif
}
float Zero() {
#if defined(__i386__)
    return ::nfs::shared::FloatZero();
#else
    return 0.0f;
#endif
}
}  // namespace

// a·b over three components.


// a·b over four. Used on quaternions and on plane equations both.


// |v| over three components. Preserve the original Z/Y/X loads and
// peak-five x87 sequence, including its unrounded FSQRT reply.


// |v| over four.


// Componentwise product of two three-vectors. The original hands back its first
// argument, which no caller has any use for; it is what happens to be in eax.


// A 4x4 scale matrix: the three factors down the diagonal, one in the corner,
// and zero everywhere else. The first factor goes through the FPU and the other
// two are copied as words — the same thing for every value a scale can be, and
// the difference is only visible for a signalling NaN.
float* MakeScaleMatrix(float* result, float x, unsigned y, unsigned z) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    result[0x00 / 4] = x;
    *reinterpret_cast<unsigned*>(result + 0x14 / 4) = y;
    *reinterpret_cast<unsigned*>(result + 0x28 / 4) = z;
    *reinterpret_cast<unsigned*>(result + 0x3c / 4) = 0x3f800000u;  // 1.0f
    static const unsigned kZeroed[] = {0x38, 0x34, 0x30, 0x2c, 0x24, 0x20,
                                       0x1c, 0x18, 0x10, 0x0c, 0x08, 0x04};
    for (unsigned at : kZeroed) {
        *reinterpret_cast<unsigned*>(reinterpret_cast<unsigned char*>(result) +
                                     at) = 0;
    }
    return result;

#if defined(__x86_64__)
    });
#endif
}

// A ramp: a count, the two ends, one more word the caller passes through, and
// between them the number that turns a position along the ramp into a step
// number — (count - 1) / (last - first), not the other way about. It is a
// divisor per unit rather than a step per interval, so two ends that coincide
// give an infinity and a count of one gives a nought, and the original guards
// against neither.
//
// The count arrives as an integer and goes onto the stack as one; the ends
// arrive as floats and are subtracted there. Nothing is rounded until the
// answer is stored, which is why the division is written at stack width.
void* NFS_THISCALL InitStepRange(void* self, unsigned tag, int count,
                                 float first, float last) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void* {
#else
    using Real = Intermediate;
#endif

    auto* const words = static_cast<unsigned*>(self);
    words[0] = static_cast<unsigned>(count);
    const Calculation span = static_cast<Calculation>(last) - first;
    words[1] = __builtin_bit_cast(unsigned, first);
    words[2] = __builtin_bit_cast(unsigned, last);
    *reinterpret_cast<float*>(words + 3) =
        static_cast<Calculation>(count - 1) / span;
    words[4] = tag;
    return self;

#if defined(__x86_64__)
    });
#endif
}

// A float constant returned from a fixed address: two instructions, twenty-two
// copies, one per translation unit that asked for the same number. What is at
// 0x00890968 is a zero in .rdata, and nothing writes it — so this is a
// function that returns zero, written as a load because that is what MSVC
// does with a float literal.
float ConstantZero() {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

    return Zero();

#if defined(__x86_64__)
    });
#endif
}


// Linear interpolation of three components, in three argument orders. The
// callers were compiled from the same source and MSVC laid the parameters out
// differently in each; the arithmetic is identical, and it is written the way
// the original writes it — the difference scaled and the start added back,
// rather than the two ends weighted.
namespace {

inline void LerpInto(float* result, const float* from, const float* to,
                     float amount) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    result[0] = (static_cast<Real>(to[0]) - from[0]) * amount + from[0];
    result[1] = (static_cast<Real>(to[1]) - from[1]) * amount + from[1];
    result[2] = (static_cast<Real>(to[2]) - from[2]) * amount + from[2];

#if defined(__x86_64__)
    });
#endif
}

// Doubling, spelled as the addition the original uses. It is exact either way;
// what it is not is a multiply by a constant out of memory.
inline float Twice(float value) { return value + value; }

}  // namespace

void Lerp3AmountFirst(float amount, const float* from, const float* to,
                      float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    LerpInto(result, from, to, amount);

#if defined(__x86_64__)
    });
#endif
}

void Lerp3AmountThird(const float* from, const float* to, float amount,
                      float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    LerpInto(result, from, to, amount);

#if defined(__x86_64__)
    });
#endif
}

void Lerp3ResultFirst(float* result, float amount, const float* from,
                      const float* to) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    LerpInto(result, from, to, amount);

#if defined(__x86_64__)
    });
#endif
}

// The third row of the rotation a unit quaternion stands for: where the axis
// (0, 0, 1) goes. The quaternion is laid out x, y, z, w at +0x00..+0x0C.
//
// Every product is doubled as it is formed rather than at the end, and the
// constant subtracted from in the last component is the 1.0f at 0x0089096C.
// The reading is not in doubt — the three components come out as
// 2(zx + wy), 2(zy - wx), 1 - 2x^2 - 2y^2, which is the standard form — but the
// order the six products are formed in is the original's and is kept.
float* QuaternionAxisZ(const float* quaternion, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float x = quaternion[0];
    const float y = quaternion[1];
    const float z = quaternion[2];
    const float w = quaternion[3];

    const float xx = Twice(x * x);
    const float yy = Twice(y * y);
    const float wx = Twice(w * x);
    const float zy = Twice(z * y);
    const float zx = Twice(z * x);
    const float wy = Twice(w * y);

    result[0] = zx + wy;
    result[1] = zy - wx;
    result[2] = static_cast<Real>(One()) - (static_cast<Real>(yy) + xx);
    return result;

#if defined(__x86_64__)
    });
#endif
}


// Интерполяция между двумя полями структуры, до которой добираются через
// указатель в самом объекте: семь соседних слов на +0x94..+0xAC — семь таких
// указателей, и на каждый заведён свой геттер.
//
// Веса стоят так же, как в оригинале: (1 - t) на нулевое поле и t на поле
// +0x08. Единица берётся из .rdata по 0x0089096C.
template <unsigned Offset>
float NFS_THISCALL LerpThroughPointer(const void* self, float amount) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

    const float* const values = *reinterpret_cast<const float* const*>(
        static_cast<const unsigned char*>(self) + Offset);
    const float one = One();
    return (static_cast<Real>(one) - amount) * values[0] + static_cast<Real>(amount) * values[2];

#if defined(__x86_64__)
    });
#endif
}

// Знак площади: с какой стороны от прямой (origin, first) лежит second.
// Считается в плоскости из нулевой компоненты и той, что задана параметром —
// у одних вызовов это +0x04, у других +0x08, третьей компоненты нет ни в
// одной. Порядок множителей и вычитания сохранён.
template <unsigned Axis>
float CrossAbout(const float* origin, const float* first,
                 const float* second) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

    const auto at = [](const float* p, unsigned off) {
        return static_cast<Real>(*reinterpret_cast<const float*>(
            reinterpret_cast<const unsigned char*>(p) + off));
    };
    return (at(first, Axis) - at(origin, Axis)) * (static_cast<Real>(second[0]) - origin[0]) -
           (at(second, Axis) - at(origin, Axis)) * (static_cast<Real>(first[0]) - origin[0]);

#if defined(__x86_64__)
    });
#endif
}

// Тот же счёт, но аргументы у вызывающего стоят иначе: сначала second.
template <unsigned Axis>
float CrossAboutSecondFirst(const float* second, const float* origin,
                            const float* first) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

    return CrossAbout<Axis>(origin, first, second);

#if defined(__x86_64__)
    });
#endif
}


// Совпадение трёх компонент с точностью до эпсилона из .rdata (там 1e-6f).
// Оригинал проверяет каждую компоненту двумя сравнениями — a + eps не меньше b
// и a - eps не больше b, — и выходит на первой же непройденной. Ни одной из
// проверок NaN не проходит: обе ветки выхода выбираются и при несравнимости.
bool WithinEpsilon3(const float* a, const float* b) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> bool {
#else
    using Real = Intermediate;
#endif

#if defined(__i386__)
    const float epsilon = *reinterpret_cast<const float*>(NFS_AT(vectorComponentEpsilon));
#else
    const float epsilon = 0.000001f;
#endif
    for (unsigned i = 0; i < 3; ++i) {
        if (!(static_cast<Real>(a[i]) + epsilon >= b[i])) {
            return false;
        }
        if (!(static_cast<Real>(a[i]) - epsilon <= b[i])) {
            return false;
        }
    }
    return true;

#if defined(__x86_64__)
    });
#endif
}

// Вторая строка поворота из кватерниона — пара к QuaternionAxisZ выше, с той
// же раскладкой x, y, z, w на +0x00..+0x0C и той же единицей из 0x0089096C:
// 2(xy - wz), 1 - 2x^2 - 2z^2, 2(zy + wx).
float* QuaternionAxisY(const float* quaternion, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float x = quaternion[0];
    const float y = quaternion[1];
    const float z = quaternion[2];
    const float w = quaternion[3];

    const float xx = Twice(x * x);
    const float zz = Twice(z * z);
    const float wx = Twice(w * x);
    const float zy = Twice(z * y);

    result[0] = Twice(y * x) - Twice(w * z);
    result[1] = static_cast<Real>(One()) - (static_cast<Real>(zz) + xx);
    result[2] = zy + wx;
    return result;

#if defined(__x86_64__)
    });
#endif
}


// Кватернион в матрицу 3x3, по строкам. Две нижние строки — те же, что
// считают QuaternionAxisY и QuaternionAxisZ поодиночке, и это сошлось: они
// разбирались отдельно и раньше.
//
//   1 - 2y^2 - 2z^2     2xy + 2wz       2zx - 2wy
//     2xy - 2wz       1 - 2x^2 - 2z^2   2zy + 2wx
//     2zx + 2wy         2zy - 2wx     1 - 2x^2 - 2y^2
//
// Все шесть удвоенных произведений оригинал считает один раз и держит на
// стеке; здесь они названы, порядок вычисления тот же. Единица — из
// 0x0089096C.
float* QuaternionToMatrix3(const float* quaternion, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float x = quaternion[0];
    const float y = quaternion[1];
    const float z = quaternion[2];
    const float w = quaternion[3];

    const float x2 = Twice(x);
    const float y2 = Twice(y);
    const float z2 = Twice(z);

    const float wx = x2 * w;
    const float wy = y2 * w;
    const float wz = z2 * w;
    const float xx = x2 * x;
    const float xy = y2 * x;
    const float zx = z2 * x;
    const float yy = y2 * y;
    const float zy = z2 * y;
    const float zz = z2 * z;

    const float one = One();
    result[0] = one - (static_cast<Real>(zz) + yy);
    result[3] = xy - wz;
    result[6] = zx + wy;
    result[1] = xy + wz;
    result[4] = one - (static_cast<Real>(zz) + xx);
    result[7] = zy - wx;
    result[2] = zx - wy;
    result[5] = zy + wx;
    result[8] = one - (static_cast<Real>(yy) + xx);
    return result;

#if defined(__x86_64__)
    });
#endif
}


// Интерполяция между двумя объектами по списку полей. Полей двадцать пять, и
// список не сплошной: пропущены +0x0C, +0x1C, +0x2C и весь кусок с +0x30 по
// +0x3C, то есть четвёртые компоненты строк и что-то ещё между ними. Оригинал
// развернул всё в линию, поэтому список здесь и стоит явно — угадывать шаг по
// первым трём смещениям было бы неверно.
//
// Формула та же, что в Lerp3*: разность, умноженная на долю, и начало обратно.
void NFS_THISCALL LerpSelectedFields(void* result, float amount,
                                     const void* from, const void* to) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    static const unsigned kFields[] = {
        0x00, 0x04, 0x08, 0x10, 0x14, 0x18, 0x20, 0x24, 0x28,
        0x40, 0x44, 0x50, 0x54, 0x58, 0x60, 0x64, 0x68, 0x70,
        0x74, 0x78, 0x7c, 0x80, 0x90, 0x94, 0x98,
    };
    for (const unsigned at : kFields) {
        const auto field = [at](const void* base) {
            return *reinterpret_cast<const float*>(
                static_cast<const unsigned char*>(base) + at);
        };
        *reinterpret_cast<float*>(static_cast<unsigned char*>(result) + at) =
            (static_cast<Real>(field(to)) - field(from)) * amount + field(from);
    }

#if defined(__x86_64__)
    });
#endif
}


// Умножение матриц 4x4, по строкам: out[i][j] = sum_k a[i][k] * b[k][j].
//
// Оригинал развернул все шестнадцать сумм в линию и в каждой сложил четыре
// произведения в своём порядке — планировщик MSVC переставлял их, чтобы
// развести зависимости по стеку x87. Порядок здесь не воспроизводится: все
// четыре складываются с 80-битной точностью и округляются один раз при записи,
// так что перестановка может сказаться только на последнем бите промежутка.
//
// Аргументы не копируются, и оригинал их тоже не копирует: out, совпадающий с
// a или b, испортит счёт уже на второй строке. Ни один вызывающий так не
// делает.
void MultiplyMatrix4(const float* a, const float* b, float* out) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    for (unsigned i = 0; i < 4; ++i) {
        for (unsigned j = 0; j < 4; ++j) {
            float sum = 0.0f;
            for (unsigned k = 0; k < 4; ++k) {
                sum += static_cast<Real>(a[i * 4 + k]) * b[k * 4 + j];
            }
            out[i * 4 + j] = sum;
        }
    }

#if defined(__x86_64__)
    });
#endif
}

// Умножение матриц 3x3, лежащих в раскладке 4x4: считаются девять сумм, а
// четвёртый столбец обнуляется. Четвёртая строка не трогается вовсе.
//
// Обе матрицы оригинал сначала переписывает на стек целиком и только потом
// считает — поэтому out может совпадать с a или с b, и это не случайность, а
// свойство, на которое вызывающие вправе опираться. Копии здесь для того же.
void MultiplyMatrix3In4(const float* a, const float* b, float* out) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    float left[12];
    float right[12];
    for (unsigned i = 0; i < 12; ++i) {
        left[i] = a[i];
        right[i] = b[i];
    }

    for (unsigned i = 0; i < 3; ++i) {
        for (unsigned j = 0; j < 3; ++j) {
            float sum = 0.0f;
            for (unsigned k = 0; k < 3; ++k) {
                sum += static_cast<Real>(left[i * 4 + k]) * right[k * 4 + j];
            }
            out[i * 4 + j] = sum;
        }
        out[i * 4 + 3] = 0.0f;
    }

#if defined(__x86_64__)
    });
#endif
}


namespace {

// Синус и косинус так, как их берёт оригинал — инструкциями x87, а не через
// libm. Разница не косметическая: fsin и fcos считают по своему приближению и
// на аргументах больше 2^63 просто не выполняются, оставляя C2 взведённым и
// значение нетронутым. Оригинал этого не проверяет, и мы не проверяем.
inline float Sin(float value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

#if defined(__i386__)
    float result;
    __asm__("fsin" : "=t"(result) : "0"(value));
    return result;
#else
    return static_cast<float>(nfs::Sine(value));
#endif

#if defined(__x86_64__)
    });
#endif
}

inline float Cos(float value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

#if defined(__i386__)
    float result;
    __asm__("fcos" : "=t"(result) : "0"(value));
    return result;
#else
    return static_cast<float>(nfs::Cosine(value));
#endif

#if defined(__x86_64__)
    });
#endif
}

}  // namespace

// Матрица 4x4 поворота вокруг произвольной оси на угол в градусах — формула
// Родрига. Ось нормируется здесь же; нулевая длина даёт множитель 0, а не
// деление на ноль, и матрица тогда выходит из одних косинусов на диагонали.
//
// Угол приходит в градусах: 0x008A30A8 — это 1/360, 0x008A2F94 — 2*pi. Нулевой
// угол проверяется ДО умножения на 2*pi и сравнением на равенство, поэтому
// путь с единичной матрицей берётся ровно при нуле (и не берётся при NaN).
//
// Четвёртая строка и четвёртый столбец не считаются: обнуляются, кроме +0x3C.
void BuildRotate(float* result, float degrees, float x, float y,
                       float z) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

#if defined(__i386__)
    const float turns = degrees * *reinterpret_cast<const float*>(NFS_AT_INT(rdata_008A30A8));
#else
    const float turns = degrees * 0.0027777778f;
#endif
    if (turns == Zero()) {
        for (unsigned i = 0; i < 16; ++i) {
            result[i] = 0.0f;
        }
        result[0] = 1.0f;
        result[5] = 1.0f;
        result[10] = 1.0f;
        result[15] = 1.0f;
        return;
    }

#if defined(__i386__)
    const float angle = turns * *reinterpret_cast<const float*>(NFS_AT_INT(rdata_008A2F94));
#else
    const float angle = turns * 6.2831855f;
#endif
    const float sine = Sin(angle);
#if defined(__x86_64__)
    // FCOS stays unspilled in the original through the three diagonals.
    // Its result is independent of x87 PC, unlike the later products.
    const Calculation cosine = nfs::Cosine(angle);
#else
    const float cosine = Cos(angle);
#endif

    const float length = Sqrt(static_cast<Real>(x) * x + static_cast<Real>(y) * y + static_cast<Real>(z) * z);
    const float inverse =
        length == Zero()
            ? Zero()
            : One() / length;

    const float ax = x * inverse;
    const float ay = y * inverse;
    const float az = z * inverse;

    result[3] = 0.0f;
    result[7] = 0.0f;
    result[11] = 0.0f;
    result[12] = 0.0f;
    result[13] = 0.0f;
    result[14] = 0.0f;
    result[15] = 1.0f;

    const float rest = One() - cosine;
    const float rx = rest * ax;
    const float ry = rest * ay;
    const float rz = rest * az;
    const float sx = sine * ax;
    const float sy = sine * ay;
    const float sz = sine * az;

    result[0] = static_cast<Real>(rx) * ax + cosine;
    result[1] = static_cast<Real>(ay) * rx + sz;
    result[2] = static_cast<Real>(rx) * az - sy;
    result[4] = static_cast<Real>(ry) * ax - sz;
    result[5] = static_cast<Real>(ry) * ay + cosine;
    result[6] = static_cast<Real>(ry) * az + sx;
    result[8] = static_cast<Real>(rz) * ax + sy;
    result[9] = static_cast<Real>(rz) * ay - sx;
    result[10] = static_cast<Real>(rz) * az + cosine;

#if defined(__x86_64__)
    });
#endif
}


// Покомпонентная сумма трёх чисел. Три одинаковых копии в разных единицах
// трансляции, ни одну линкер не свернул.
void Add3(const float* a, const float* b, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    result[0] = a[0] + b[0];
    result[1] = a[1] + b[1];
    result[2] = a[2] + b[2];

#if defined(__x86_64__)
    });
#endif
}

// Квадрат расстояния в плоскости из нулевой компоненты и той, что задана
// параметром: третья в счёт не идёт. Порядок слагаемых — как в оригинале,
// сначала произведение по нулевой оси.
template <unsigned Axis>
float DistanceSquared2(const float* a, const float* b) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

    const float along = a[0] - b[0];
    const float across = a[Axis / 4] - b[Axis / 4];
    return static_cast<Real>(along) * along + static_cast<Real>(across) * across;

#if defined(__x86_64__)
    });
#endif
}

// Длина в той же плоскости.
template <unsigned Axis>
Calculation Length2(const float* v) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Calculation {
#else
    using Real = Intermediate;
#endif

    return Sqrt(static_cast<Real>(v[0]) * v[0] + static_cast<Real>(v[Axis / 4]) * v[Axis / 4]);

#if defined(__x86_64__)
    });
#endif
}

// Векторное произведение в плоскости: знак говорит, с какой стороны от a
// лежит b. Первый множитель берётся из второго аргумента — так в оригинале,
// и от порядка здесь зависит знак.
template <unsigned Axis>
float Cross2(const float* a, const float* b) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

    return static_cast<Real>(b[Axis / 4]) * a[0] - static_cast<Real>(a[Axis / 4]) * b[0];

#if defined(__x86_64__)
    });
#endif
}


// Первая строка поворота из кватерниона — третья из пары к AxisY и AxisZ:
// 1 - 2y^2 - 2z^2, 2(xy + wz), 2(zx - wy).
float* QuaternionAxisX(const float* quaternion, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float x = quaternion[0];
    const float y = quaternion[1];
    const float z = quaternion[2];
    const float w = quaternion[3];

    const float xy = Twice(x * y);
    const float zx = Twice(x * z);
    const float wy = Twice(w * y);
    const float wz = Twice(w * z);

    result[0] = One() -
                (static_cast<Real>(Twice(z * z)) + Twice(y * y));
    result[1] = xy + wz;
    result[2] = zx - wy;
    return result;

#if defined(__x86_64__)
    });
#endif
}

// Интерполяция по четырём компонентам; четвёртая идёт наравне с остальными.
void Lerp4(const float* from, const float* to, float amount, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    for (unsigned i = 0; i < 4; ++i) {
        result[i] = (static_cast<Real>(to[i]) - from[i]) * amount + from[i];
    }

#if defined(__x86_64__)
    });
#endif
}

// Четыре компоненты с весом и слагаемым: t*a + b.
void MultiplyAdd4(const float* a, float amount, const float* b,
                  float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    for (unsigned i = 0; i < 4; ++i) {
        result[i] = static_cast<Real>(amount) * a[i] + b[i];
    }

#if defined(__x86_64__)
    });
#endif
}

// Сумма четырёх компонент, умноженная на общий множитель.
void AddScaled4(const float* a, const float* b, float amount, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    for (unsigned i = 0; i < 4; ++i) {
        result[i] = (static_cast<Real>(a[i]) + b[i]) * amount;
    }

#if defined(__x86_64__)
    });
#endif
}

// Смешанное произведение: a . (b x c). Все девять чисел приходят по стеку
// значениями, не указателями — так их и передаёт вызывающий.
float TripleProduct(float ax, float ay, float az, float bx, float by, float bz,
                    float cx, float cy, float cz) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

    return (static_cast<Real>(bx) * cy - static_cast<Real>(by) * cx) * az +
           (static_cast<Real>(bz) * cx - static_cast<Real>(bx) * cz) * ay +
           (static_cast<Real>(by) * cz - static_cast<Real>(bz) * cy) * ax;

#if defined(__x86_64__)
    });
#endif
}


// Покомпонентная арифметика: те же четыре действия в нескольких формах, в
// каких их развернул компилятор. Порядок аргументов у каждой свой — он взят из
// того, откуда оригинал читает стек, и переставлять его нельзя.
void AddInto3(float* result, const float* a, const float* b) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    for (unsigned i = 0; i < 3; ++i) {
        result[i] = a[i] + b[i];
    }

#if defined(__x86_64__)
    });
#endif
}

void Add4(const float* a, const float* b, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    for (unsigned i = 0; i < 4; ++i) {
        result[i] = a[i] + b[i];
    }

#if defined(__x86_64__)
    });
#endif
}

void Subtract3(const float* a, const float* b, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    for (unsigned i = 0; i < 3; ++i) {
        result[i] = a[i] - b[i];
    }

#if defined(__x86_64__)
    });
#endif
}

void Subtract4(const float* a, const float* b, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    for (unsigned i = 0; i < 4; ++i) {
        result[i] = a[i] - b[i];
    }

#if defined(__x86_64__)
    });
#endif
}

void MultiplyInto3(float* result, const float* a, const float* b) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    for (unsigned i = 0; i < 3; ++i) {
        result[i] = a[i] * b[i];
    }

#if defined(__x86_64__)
    });
#endif
}

void Scale3(const float* v, float amount, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

#if defined(__i386__)
    // Reload the stack scalar for each component: the original peak is one,
    // including when the caller retains values below the temporary ST0.
    asm volatile(
        "flds %[amount]\n\t"
        "fmuls (%%eax)\n\t"
        "fstps (%%ecx)\n\t"
        "flds %[amount]\n\t"
        "fmuls 4(%%eax)\n\t"
        "fstps 4(%%ecx)\n\t"
        "flds %[amount]\n\t"
        "fmuls 8(%%eax)\n\t"
        "fstps 8(%%ecx)"
        : "+a"(v), "+c"(result)
        : [amount] "m"(amount)
        : "memory", "st");
#else
    const volatile float* source = v;
    volatile float* out = result;
    for (unsigned i = 0; i < 3; ++i) out[i] = amount * source[i];
#endif

#if defined(__x86_64__)
    });
#endif
}

void UMath_ScaleAdd(const float* a, float amount, const float* b,
                  float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

#if defined(__i386__)
    // Keep each wide product through its memory add, then round once.  Do
    // not cache amount in another x87 slot or preload later aliased inputs.
    asm volatile(
        "flds %[amount]\n\t"
        "fmuls (%%eax)\n\t"
        "fadds (%%ecx)\n\t"
        "fstps (%%edx)\n\t"
        "flds %[amount]\n\t"
        "fmuls 4(%%eax)\n\t"
        "fadds 4(%%ecx)\n\t"
        "fstps 4(%%edx)\n\t"
        "flds %[amount]\n\t"
        "fmuls 8(%%eax)\n\t"
        "fadds 8(%%ecx)\n\t"
        "fstps 8(%%edx)"
        : "+a"(a), "+c"(b), "+d"(result)
        : [amount] "m"(amount)
        : "memory", "st");
#else
    const volatile float* first = a;
    const volatile float* second = b;
    volatile float* out = result;
    for (unsigned i = 0; i < 3; ++i)
        out[i] = static_cast<float>(static_cast<Real>(amount) * first[i] + second[i]);
#endif

#if defined(__x86_64__)
    });
#endif
}

void AddScaled3(const float* a, const float* b, float amount, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    for (unsigned i = 0; i < 3; ++i) {
        result[i] = (static_cast<Real>(a[i]) + b[i]) * amount;
    }

#if defined(__x86_64__)
    });
#endif
}

// Знак меняется у трёх компонент; четвёртая переносится словом, не через x87.
void Negate3Keep4(const float* v, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    for (unsigned i = 0; i < 3; ++i) {
        result[i] = -v[i];
    }
    reinterpret_cast<unsigned*>(result)[3] =
        reinterpret_cast<const unsigned*>(v)[3];

#if defined(__x86_64__)
    });
#endif
}

// То же на месте и без четвёртой.
void Negate3(float* v) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    for (unsigned i = 0; i < 3; ++i) {
        v[i] = -v[i];
    }

#if defined(__x86_64__)
    });
#endif
}







// Смешение одной компоненты: (1 - t) на первый источник и t на второй.
// Единица берётся из 0x0089096C, и разность считается до умножения.
void NFS_STDCALL BlendOne(float* result, const float* to, const float* from,
                          float amount) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    result[0] =
        (static_cast<Real>(One()) - amount) * from[0] +
        static_cast<Real>(amount) * to[0];

#if defined(__x86_64__)
    });
#endif
}


// Скалярное произведение по двум компонентам.
float Dot2(const float* a, const float* b) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

    return static_cast<Real>(a[1]) * b[1] + static_cast<Real>(a[0]) * b[0];

#if defined(__x86_64__)
    });
#endif
}

// Беззнаковое 16-битное значение в float с множителем из .rdata. Аргумент
// приходит словом и расширяется нулями — знака у него нет.
#if defined(__i386__)
template <auto Scale>
float ScaleWord(unsigned short value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

    return static_cast<float>(value) *
           *reinterpret_cast<const float*>(Scale.Address());

#if defined(__x86_64__)
    });
#endif
}

#endif

float ScaleWordRadians(unsigned short value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

#if defined(__i386__)
    return ScaleWord<NFS_COPY_LOCATION(sharedRadiansPerAngleUnit)>(value);
#else
    return static_cast<float>(value) * 0.0000958738f;
#endif

#if defined(__x86_64__)
    });
#endif
}
float ScaleWordDegrees(unsigned short value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

#if defined(__i386__)
    return ScaleWord<NFS_COPY_LOCATION(packedAngleDegreesPerUnit)>(value);
#else
    return static_cast<float>(value) * 0.005493164f;
#endif

#if defined(__x86_64__)
    });
#endif
}

namespace {

// A rotation matrix turned back into a quaternion: Shepperd's method, with the
// four cases picked by which of the trace and the three diagonal elements is
// largest. Four copies of it are in the image and they differ in three ways.
//
// The first is the row stride. Three of them read a matrix of three floats per
// row; the one at 0x005d06a0 reads four, which is the same 3x3 rotation living
// in the upper left of a 4x4. Row is that stride in floats.
//
// The second is a sign. Two of the copies build the quaternion of the matrix
// they were handed and two build the quaternion of its transpose — the same
// rotation read the other way round. Only the three differences change: every
// sum of two off-diagonal elements is the same in both. Transposed says which.
//
// The third is how the arguments arrive, and that is left to the wrappers
// below, because it is the one thing that cannot be a template parameter.
//
// The guard on the reciprocal is worth spelling out. Outside the trace case the
// original tests the root against zero and, when it is zero, skips the divide
// and multiplies the three remaining components by the root itself — which is
// zero, so they come out zero rather than infinite. The test is fucompp with
// test ah,0x44 and jnp, so a NaN root takes the divide, not the skip.
template <unsigned Row, bool Transposed>
inline void MatrixToQuaternionInto(const float* matrix, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    const Real zero = Zero();
    const Real one = One();
#if defined(__i386__)
    const Real half = *reinterpret_cast<const float*>(NFS_AT_INT(sharedGeneralHalf));
#else
    const Real half = 0.5f;
#endif

    const Real m00 = matrix[0];
    const Real m01 = matrix[1];
    const Real m02 = matrix[2];
    const Real m10 = matrix[Row];
    const Real m11 = matrix[Row + 1];
    const Real m12 = matrix[Row + 2];
    const Real m20 = matrix[2 * Row];
    const Real m21 = matrix[2 * Row + 1];
    const Real m22 = matrix[2 * Row + 2];

    // The original keeps the sum of the other two diagonal elements in a stack
    // slot, and reads it back only in the last case. The trace is formed from
    // the register copy, not from the spilled one.
    const float rest = m11 + m22;

    if ((m11 + m22) + m00 > zero) {
        const Real root = Sqrt(((m11 + m22) + m00) + one);
        result[3] = half * root;
        const Real factor = half / root;
        result[0] = (Transposed ? m21 - m12 : m12 - m21) * factor;
        result[1] = (Transposed ? m02 - m20 : m20 - m02) * factor;
        result[2] = (Transposed ? m10 - m01 : m01 - m10) * factor;
        return;
    }

    // Which diagonal element is the largest. The comparison against m00 is a
    // strict greater-than, so a NaN in m11 leaves m00 selected.
    const bool second = m11 > m00;
    const float largest = second ? m11 : m00;

    if (largest < m22) {
        const Real root = Sqrt((m22 - (m11 + m00)) + one);
        result[2] = half * root;
        const Real factor = root == zero ? root : half / root;
        result[3] = (Transposed ? m10 - m01 : m01 - m10) * factor;
        result[0] = (m20 + m02) * factor;
        result[1] = (m21 + m12) * factor;
    } else if (second) {
        const Real root = Sqrt((m11 - (m00 + m22)) + one);
        result[1] = half * root;
        const Real factor = root == zero ? root : half / root;
        result[3] = (Transposed ? m02 - m20 : m20 - m02) * factor;
        result[2] = (m21 + m12) * factor;
        result[0] = (m10 + m01) * factor;
    } else {
        const Real root = Sqrt((m00 - rest) + one);
        result[0] = half * root;
        const Real factor = root == zero ? root : half / root;
        result[3] = (Transposed ? m21 - m12 : m12 - m21) * factor;
        result[1] = (m10 + m01) * factor;
        result[2] = (m20 + m02) * factor;
    }

#if defined(__x86_64__)
    });
#endif
}

}  // namespace

template <unsigned Row, bool Transposed>
void MatrixToQuaternion(const float* matrix, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    MatrixToQuaternionInto<Row, Transposed>(matrix, result);

#if defined(__x86_64__)
    });
#endif
}

// The copy at 0x005c8a30 takes the same two pointers in ecx and edx and never
// touches the stack for them: the push ecx at its head is a scratch slot for
// the spilled sum and nothing else. That is __fastcall, not __thiscall, and
// declaring it as the latter would leave the destination unread.
void NFS_FASTCALL MatrixToQuaternionFast(const float* matrix, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    MatrixToQuaternionInto<3u, false>(matrix, result);

#if defined(__x86_64__)
    });
#endif
}

#if defined(__x86_64__)
template float LerpThroughPointer<0x94u>(const void*, float);
template float LerpThroughPointer<0x98u>(const void*, float);
template float LerpThroughPointer<0x9cu>(const void*, float);
template float LerpThroughPointer<0xa0u>(const void*, float);
template float LerpThroughPointer<0xa4u>(const void*, float);
template float LerpThroughPointer<0xa8u>(const void*, float);
template float LerpThroughPointer<0xacu>(const void*, float);
template float CrossAbout<4u>(const float*, const float*, const float*);
template float CrossAbout<8u>(const float*, const float*, const float*);
template float CrossAboutSecondFirst<8u>(const float*, const float*, const float*);
template float DistanceSquared2<8u>(const float*, const float*);
template Calculation Length2<4u>(const float*);
template Calculation Length2<8u>(const float*);
template float Cross2<4u>(const float*, const float*);
template float Cross2<8u>(const float*, const float*);
template void MatrixToQuaternion<3u, false>(const float*, float*);
template void MatrixToQuaternion<3u, true>(const float*, float*);
template void MatrixToQuaternion<4u, false>(const float*, float*);
#endif
}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x004012d0, nfs::math::Dot3);
NFS_DIAGNOSTIC_CODE(0x004012d0, nfs::math::Dot3);
NFS_BIND_CODE(0x004018f0, nfs::math::Dot3);
NFS_DIAGNOSTIC_CODE(0x004018f0, nfs::math::Dot3);
NFS_BIND_CODE(0x00402220, nfs::math::Dot3);
NFS_DIAGNOSTIC_CODE(0x00402220, nfs::math::Dot3);
NFS_BIND_CODE(0x004695a0, nfs::math::Dot3);
NFS_DIAGNOSTIC_CODE(0x004695a0, nfs::math::Dot3);
NFS_BIND_CODE(0x00486550, nfs::math::Dot3);
NFS_DIAGNOSTIC_CODE(0x00486550, nfs::math::Dot3);
NFS_BIND_CODE(0x00486820, nfs::math::Dot3);
NFS_DIAGNOSTIC_CODE(0x00486820, nfs::math::Dot3);
NFS_BIND_CODE(0x0048d9d0, nfs::math::Dot3);
NFS_DIAGNOSTIC_CODE(0x0048d9d0, nfs::math::Dot3);
NFS_BIND_CODE(0x004d1da0, nfs::math::Dot3);
NFS_DIAGNOSTIC_CODE(0x004d1da0, nfs::math::Dot3);
NFS_BIND_CODE(0x005c6460, nfs::math::Dot3);
NFS_DIAGNOSTIC_CODE(0x005c6460, nfs::math::Dot3);
NFS_BIND_CODE(0x006bca20, nfs::math::Dot3);
NFS_DIAGNOSTIC_CODE(0x006bca20, nfs::math::Dot3);
NFS_BIND_CODE(0x006bcac0, nfs::math::Dot3);
NFS_DIAGNOSTIC_CODE(0x006bcac0, nfs::math::Dot3);

NFS_BIND_CODE(0x0045c890, nfs::math::Dot4);
NFS_DIAGNOSTIC_CODE(0x0045c890, nfs::math::Dot4);
NFS_BIND_CODE(0x00486520, nfs::math::Dot4);
NFS_DIAGNOSTIC_CODE(0x00486520, nfs::math::Dot4);
NFS_BIND_CODE(0x004867f0, nfs::math::Dot4);
NFS_DIAGNOSTIC_CODE(0x004867f0, nfs::math::Dot4);
NFS_BIND_CODE(0x005ad300, nfs::math::Dot4);
NFS_DIAGNOSTIC_CODE(0x005ad300, nfs::math::Dot4);

NFS_BIND_CODE(0x00402240, nfs::math::Length3);
NFS_DIAGNOSTIC_CODE(0x00402240, nfs::math::Length3);
NFS_BIND_CODE(0x00466880, nfs::math::Length3);
NFS_DIAGNOSTIC_CODE(0x00466880, nfs::math::Length3);
NFS_BIND_CODE(0x004694d0, nfs::math::Length3);
NFS_DIAGNOSTIC_CODE(0x004694d0, nfs::math::Length3);
NFS_BIND_CODE(0x0048d9a0, nfs::math::Length3);
NFS_DIAGNOSTIC_CODE(0x0048d9a0, nfs::math::Length3);
NFS_BIND_CODE(0x005c5e90, nfs::math::Length3);
NFS_DIAGNOSTIC_CODE(0x005c5e90, nfs::math::Length3);
NFS_BIND_CODE(0x006bc9f0, nfs::math::Length3);
NFS_DIAGNOSTIC_CODE(0x006bc9f0, nfs::math::Length3);

NFS_BIND_CODE(0x0045c8c0, nfs::math::Length4);
NFS_DIAGNOSTIC_CODE(0x0045c8c0, nfs::math::Length4);
NFS_BIND_CODE(0x0045f110, nfs::math::Length4);
NFS_DIAGNOSTIC_CODE(0x0045f110, nfs::math::Length4);
NFS_BIND_CODE(0x005b3a40, nfs::math::Length4);
NFS_DIAGNOSTIC_CODE(0x005b3a40, nfs::math::Length4);

NFS_BIND_CODE(0x004865a0, nfs::math::Multiply3);
NFS_DIAGNOSTIC_CODE(0x004865a0, nfs::math::Multiply3);
NFS_BIND_CODE(0x00486900, nfs::math::Multiply3);
NFS_DIAGNOSTIC_CODE(0x00486900, nfs::math::Multiply3);
NFS_BIND_CODE(0x00762120, nfs::math::Multiply3);
NFS_DIAGNOSTIC_CODE(0x00762120, nfs::math::Multiply3);
NFS_BIND_CODE(0x007622a0, nfs::math::Multiply3);
NFS_DIAGNOSTIC_CODE(0x007622a0, nfs::math::Multiply3);

NFS_BIND_CODE(0x00486770, nfs::math::MakeScaleMatrix);
NFS_DIAGNOSTIC_CODE(0x00486770, nfs::math::MakeScaleMatrix);
NFS_BIND_CODE(0x00486840, nfs::math::MakeScaleMatrix);
NFS_DIAGNOSTIC_CODE(0x00486840, nfs::math::MakeScaleMatrix);
NFS_BIND_CODE(0x005c8790, nfs::math::MakeScaleMatrix);
NFS_DIAGNOSTIC_CODE(0x005c8790, nfs::math::MakeScaleMatrix);

NFS_BIND_CODE(0x0041eb60, nfs::math::InitStepRange);
NFS_DIAGNOSTIC_CODE(0x0041eb60, nfs::math::InitStepRange);
NFS_BIND_CODE(0x0047b5d0, nfs::math::InitStepRange);
NFS_DIAGNOSTIC_CODE(0x0047b5d0, nfs::math::InitStepRange);
NFS_BIND_CODE(0x0047b670, nfs::math::InitStepRange);
NFS_DIAGNOSTIC_CODE(0x0047b670, nfs::math::InitStepRange);
NFS_BIND_CODE(0x0047b6b0, nfs::math::InitStepRange);
NFS_DIAGNOSTIC_CODE(0x0047b6b0, nfs::math::InitStepRange);
NFS_BIND_CODE(0x0047b6f0, nfs::math::InitStepRange);
NFS_DIAGNOSTIC_CODE(0x0047b6f0, nfs::math::InitStepRange);
NFS_BIND_CODE(0x0047b730, nfs::math::InitStepRange);
NFS_DIAGNOSTIC_CODE(0x0047b730, nfs::math::InitStepRange);

NFS_BIND_CODE(0x00431e70, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x00431e70, nfs::math::ConstantZero);
NFS_BIND_CODE(0x00431e80, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x00431e80, nfs::math::ConstantZero);
NFS_BIND_CODE(0x00431e90, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x00431e90, nfs::math::ConstantZero);
NFS_BIND_CODE(0x004351b0, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x004351b0, nfs::math::ConstantZero);
NFS_BIND_CODE(0x0046eb50, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x0046eb50, nfs::math::ConstantZero);
NFS_BIND_CODE(0x0046eb60, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x0046eb60, nfs::math::ConstantZero);
NFS_BIND_CODE(0x0046ec70, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x0046ec70, nfs::math::ConstantZero);
NFS_BIND_CODE(0x006272e0, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x006272e0, nfs::math::ConstantZero);
NFS_BIND_CODE(0x00649ee0, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x00649ee0, nfs::math::ConstantZero);
NFS_BIND_CODE(0x0064cf90, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x0064cf90, nfs::math::ConstantZero);
NFS_BIND_CODE(0x00667420, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x00667420, nfs::math::ConstantZero);
NFS_BIND_CODE(0x00667430, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x00667430, nfs::math::ConstantZero);
NFS_BIND_CODE(0x0066a450, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x0066a450, nfs::math::ConstantZero);
NFS_BIND_CODE(0x006a1100, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x006a1100, nfs::math::ConstantZero);
NFS_BIND_CODE(0x006a1eb0, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x006a1eb0, nfs::math::ConstantZero);
NFS_BIND_CODE(0x006a1ee0, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x006a1ee0, nfs::math::ConstantZero);
NFS_BIND_CODE(0x006a2bb0, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x006a2bb0, nfs::math::ConstantZero);
NFS_BIND_CODE(0x006a2be0, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x006a2be0, nfs::math::ConstantZero);
NFS_BIND_CODE(0x006a2c60, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x006a2c60, nfs::math::ConstantZero);
NFS_BIND_CODE(0x006a2c70, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x006a2c70, nfs::math::ConstantZero);
NFS_BIND_CODE(0x006a2c80, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x006a2c80, nfs::math::ConstantZero);
NFS_BIND_CODE(0x006ad4b0, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x006ad4b0, nfs::math::ConstantZero);
NFS_BIND_CODE(0x006cb330, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x006cb330, nfs::math::ConstantZero);
NFS_BIND_CODE(0x006cb340, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x006cb340, nfs::math::ConstantZero);
NFS_BIND_CODE(0x006ef3b0, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x006ef3b0, nfs::math::ConstantZero);
NFS_BIND_CODE(0x00766090, nfs::math::ConstantZero);
NFS_DIAGNOSTIC_CODE(0x00766090, nfs::math::ConstantZero);

// интерполяция трёх компонент — 4.
NFS_BIND_CODE(0x0048d790, nfs::math::Lerp3AmountFirst);
NFS_DIAGNOSTIC_CODE(0x0048d790, nfs::math::Lerp3AmountFirst);
NFS_BIND_CODE(0x00401aa0, nfs::math::Lerp3AmountThird);
NFS_DIAGNOSTIC_CODE(0x00401aa0, nfs::math::Lerp3AmountThird);
NFS_BIND_CODE(0x00767e30, nfs::math::Lerp3AmountThird);
NFS_DIAGNOSTIC_CODE(0x00767e30, nfs::math::Lerp3AmountThird);
NFS_BIND_CODE(0x00401770, nfs::math::Lerp3AmountThird);
NFS_DIAGNOSTIC_CODE(0x00401770, nfs::math::Lerp3AmountThird);
NFS_BIND_CODE(0x00768e40, nfs::math::Lerp3ResultFirst);
NFS_DIAGNOSTIC_CODE(0x00768e40, nfs::math::Lerp3ResultFirst);
NFS_BIND_CODE(0x00768e80, nfs::math::Lerp3ResultFirst);
NFS_DIAGNOSTIC_CODE(0x00768e80, nfs::math::Lerp3ResultFirst);

// третья строка поворота из кватерниона — 3.
NFS_BIND_CODE(0x005ca870, nfs::math::QuaternionAxisZ);
NFS_DIAGNOSTIC_CODE(0x005ca870, nfs::math::QuaternionAxisZ);
NFS_BIND_CODE(0x005ca8c0, nfs::math::QuaternionAxisZ);
NFS_DIAGNOSTIC_CODE(0x005ca8c0, nfs::math::QuaternionAxisZ);
NFS_BIND_CODE(0x005ce1f0, nfs::math::QuaternionAxisZ);
NFS_DIAGNOSTIC_CODE(0x005ce1f0, nfs::math::QuaternionAxisZ);

NFS_BIND_CODE(0x0046e000, nfs::math::LerpThroughPointer<0xacu>);
NFS_DIAGNOSTIC_CODE(0x0046e000, nfs::math::LerpThroughPointer<0xacu>);
NFS_BIND_CODE(0x0046dfe0, nfs::math::LerpThroughPointer<0xa8u>);
NFS_DIAGNOSTIC_CODE(0x0046dfe0, nfs::math::LerpThroughPointer<0xa8u>);
NFS_BIND_CODE(0x0046dfc0, nfs::math::LerpThroughPointer<0xa4u>);
NFS_DIAGNOSTIC_CODE(0x0046dfc0, nfs::math::LerpThroughPointer<0xa4u>);
NFS_BIND_CODE(0x0046dfa0, nfs::math::LerpThroughPointer<0xa0u>);
NFS_DIAGNOSTIC_CODE(0x0046dfa0, nfs::math::LerpThroughPointer<0xa0u>);
NFS_BIND_CODE(0x0046df80, nfs::math::LerpThroughPointer<0x9cu>);
NFS_DIAGNOSTIC_CODE(0x0046df80, nfs::math::LerpThroughPointer<0x9cu>);
NFS_BIND_CODE(0x0046df60, nfs::math::LerpThroughPointer<0x98u>);
NFS_DIAGNOSTIC_CODE(0x0046df60, nfs::math::LerpThroughPointer<0x98u>);
NFS_BIND_CODE(0x0046df40, nfs::math::LerpThroughPointer<0x94u>);
NFS_DIAGNOSTIC_CODE(0x0046df40, nfs::math::LerpThroughPointer<0x94u>);

NFS_BIND_CODE(0x00722510, nfs::math::CrossAbout<0x4u>);
NFS_DIAGNOSTIC_CODE(0x00722510, nfs::math::CrossAbout<0x4u>);
NFS_BIND_CODE(0x005ce050, nfs::math::CrossAbout<0x8u>);
NFS_DIAGNOSTIC_CODE(0x005ce050, nfs::math::CrossAbout<0x8u>);
NFS_BIND_CODE(0x005c5880, nfs::math::CrossAbout<0x8u>);
NFS_DIAGNOSTIC_CODE(0x005c5880, nfs::math::CrossAbout<0x8u>);
NFS_BIND_CODE(0x00762cd0, nfs::math::CrossAboutSecondFirst<0x8u>);
NFS_DIAGNOSTIC_CODE(0x00762cd0, nfs::math::CrossAboutSecondFirst<0x8u>);
NFS_BIND_CODE(0x00762ca0, nfs::math::CrossAboutSecondFirst<0x8u>);
NFS_DIAGNOSTIC_CODE(0x00762ca0, nfs::math::CrossAboutSecondFirst<0x8u>);

NFS_BIND_CODE(0x005b11e0, nfs::math::WithinEpsilon3);
NFS_DIAGNOSTIC_CODE(0x005b11e0, nfs::math::WithinEpsilon3);
NFS_BIND_CODE(0x005b1140, nfs::math::WithinEpsilon3);
NFS_DIAGNOSTIC_CODE(0x005b1140, nfs::math::WithinEpsilon3);

NFS_BIND_CODE(0x005ca810, nfs::math::QuaternionAxisY);
NFS_DIAGNOSTIC_CODE(0x005ca810, nfs::math::QuaternionAxisY);
NFS_BIND_CODE(0x005ca7b0, nfs::math::QuaternionAxisY);
NFS_DIAGNOSTIC_CODE(0x005ca7b0, nfs::math::QuaternionAxisY);

NFS_BIND_CODE(0x005c88a0, nfs::math::QuaternionToMatrix3);
NFS_DIAGNOSTIC_CODE(0x005c88a0, nfs::math::QuaternionToMatrix3);
NFS_BIND_CODE(0x00492ab0, nfs::math::QuaternionToMatrix3);
NFS_DIAGNOSTIC_CODE(0x00492ab0, nfs::math::QuaternionToMatrix3);

NFS_BIND_CODE(0x00769190, nfs::math::LerpSelectedFields);
NFS_DIAGNOSTIC_CODE(0x00769190, nfs::math::LerpSelectedFields);

NFS_BIND_CODE(0x00494380, nfs::math::MultiplyMatrix4);
NFS_DIAGNOSTIC_CODE(0x00494380, nfs::math::MultiplyMatrix4);
NFS_BIND_CODE(0x005cacb0, nfs::math::MultiplyMatrix3In4);
NFS_DIAGNOSTIC_CODE(0x005cacb0, nfs::math::MultiplyMatrix3In4);

NFS_BIND_CODE(0x005cfa60, nfs::math::BuildRotate);
NFS_DIAGNOSTIC_CODE(0x005cfa60, nfs::math::BuildRotate);

NFS_BIND_CODE(0x00401350, nfs::math::Add3);
NFS_DIAGNOSTIC_CODE(0x00401350, nfs::math::Add3);
NFS_BIND_CODE(0x00486570, nfs::math::Add3);
NFS_DIAGNOSTIC_CODE(0x00486570, nfs::math::Add3);
NFS_BIND_CODE(0x004017b0, nfs::math::Add3);
NFS_DIAGNOSTIC_CODE(0x004017b0, nfs::math::Add3);
NFS_BIND_CODE(0x004867c0, nfs::math::Add3);
NFS_DIAGNOSTIC_CODE(0x004867c0, nfs::math::Add3);
NFS_BIND_CODE(0x0048db10, nfs::math::Add3);
NFS_DIAGNOSTIC_CODE(0x0048db10, nfs::math::Add3);

NFS_BIND_CODE(0x00401570, nfs::math::DistanceSquared2<0x8u>);
NFS_DIAGNOSTIC_CODE(0x00401570, nfs::math::DistanceSquared2<0x8u>);
NFS_BIND_CODE(0x00401990, nfs::math::DistanceSquared2<0x8u>);
NFS_DIAGNOSTIC_CODE(0x00401990, nfs::math::DistanceSquared2<0x8u>);
NFS_BIND_CODE(0x00762170, nfs::math::DistanceSquared2<0x8u>);
NFS_DIAGNOSTIC_CODE(0x00762170, nfs::math::DistanceSquared2<0x8u>);
NFS_BIND_CODE(0x007621c0, nfs::math::DistanceSquared2<0x8u>);
NFS_DIAGNOSTIC_CODE(0x007621c0, nfs::math::DistanceSquared2<0x8u>);
NFS_BIND_CODE(0x007641c0, nfs::math::DistanceSquared2<0x8u>);
NFS_DIAGNOSTIC_CODE(0x007641c0, nfs::math::DistanceSquared2<0x8u>);

NFS_BIND_CODE(0x0049a4b0, nfs::math::Length2<0x4u>);
NFS_DIAGNOSTIC_CODE(0x0049a4b0, nfs::math::Length2<0x4u>);
NFS_BIND_CODE(0x005d1e40, nfs::math::Length2<0x8u>);
NFS_DIAGNOSTIC_CODE(0x005d1e40, nfs::math::Length2<0x8u>);
NFS_BIND_CODE(0x005d2e40, nfs::math::Length2<0x8u>);
NFS_DIAGNOSTIC_CODE(0x005d2e40, nfs::math::Length2<0x8u>);

NFS_BIND_CODE(0x005cba20, nfs::math::Cross2<0x8u>);
NFS_DIAGNOSTIC_CODE(0x005cba20, nfs::math::Cross2<0x8u>);
NFS_BIND_CODE(0x007621a0, nfs::math::Cross2<0x4u>);
NFS_DIAGNOSTIC_CODE(0x007621a0, nfs::math::Cross2<0x4u>);
NFS_BIND_CODE(0x00765020, nfs::math::Cross2<0x4u>);
NFS_DIAGNOSTIC_CODE(0x00765020, nfs::math::Cross2<0x4u>);

NFS_BIND_CODE(0x005ca6f0, nfs::math::QuaternionAxisX);
NFS_DIAGNOSTIC_CODE(0x005ca6f0, nfs::math::QuaternionAxisX);
NFS_BIND_CODE(0x005ca750, nfs::math::QuaternionAxisX);
NFS_DIAGNOSTIC_CODE(0x005ca750, nfs::math::QuaternionAxisX);

NFS_BIND_CODE(0x005c5b10, nfs::math::Lerp4);
NFS_DIAGNOSTIC_CODE(0x005c5b10, nfs::math::Lerp4);
NFS_BIND_CODE(0x005c5b80, nfs::math::Lerp4);
NFS_DIAGNOSTIC_CODE(0x005c5b80, nfs::math::Lerp4);

NFS_BIND_CODE(0x004aa790, nfs::math::MultiplyAdd4);
NFS_DIAGNOSTIC_CODE(0x004aa790, nfs::math::MultiplyAdd4);
NFS_BIND_CODE(0x00667920, nfs::math::MultiplyAdd4);
NFS_DIAGNOSTIC_CODE(0x00667920, nfs::math::MultiplyAdd4);

NFS_BIND_CODE(0x006677c0, nfs::math::AddScaled4);
NFS_DIAGNOSTIC_CODE(0x006677c0, nfs::math::AddScaled4);
NFS_BIND_CODE(0x00667870, nfs::math::AddScaled4);
NFS_DIAGNOSTIC_CODE(0x00667870, nfs::math::AddScaled4);

NFS_BIND_CODE(0x00493ab0, nfs::math::TripleProduct);
NFS_DIAGNOSTIC_CODE(0x00493ab0, nfs::math::TripleProduct);
NFS_BIND_CODE(0x005c8e20, nfs::math::TripleProduct);
NFS_DIAGNOSTIC_CODE(0x005c8e20, nfs::math::TripleProduct);


NFS_BIND_CODE(0x004667e0, nfs::math::AddInto3);
NFS_DIAGNOSTIC_CODE(0x004667e0, nfs::math::AddInto3);
NFS_BIND_CODE(0x004695d0, nfs::math::AddInto3);
NFS_DIAGNOSTIC_CODE(0x004695d0, nfs::math::AddInto3);

NFS_BIND_CODE(0x005c5a90, nfs::math::Add4);
NFS_DIAGNOSTIC_CODE(0x005c5a90, nfs::math::Add4);
NFS_BIND_CODE(0x00667840, nfs::math::Add4);
NFS_DIAGNOSTIC_CODE(0x00667840, nfs::math::Add4);

NFS_BIND_CODE(0x00401380, nfs::math::Subtract3);
NFS_DIAGNOSTIC_CODE(0x00401380, nfs::math::Subtract3);
NFS_BIND_CODE(0x004013b0, nfs::math::Subtract3);
NFS_DIAGNOSTIC_CODE(0x004013b0, nfs::math::Subtract3);
NFS_BIND_CODE(0x00401ce0, nfs::math::Subtract3);
NFS_DIAGNOSTIC_CODE(0x00401ce0, nfs::math::Subtract3);
NFS_BIND_CODE(0x004869a0, nfs::math::Subtract3);
NFS_DIAGNOSTIC_CODE(0x004869a0, nfs::math::Subtract3);
NFS_BIND_CODE(0x0048db40, nfs::math::Subtract3);
NFS_DIAGNOSTIC_CODE(0x0048db40, nfs::math::Subtract3);

NFS_BIND_CODE(0x004664f0, nfs::math::Subtract4);
NFS_DIAGNOSTIC_CODE(0x004664f0, nfs::math::Subtract4);
NFS_BIND_CODE(0x004666e0, nfs::math::Subtract4);
NFS_DIAGNOSTIC_CODE(0x004666e0, nfs::math::Subtract4);

NFS_BIND_CODE(0x00466850, nfs::math::MultiplyInto3);
NFS_DIAGNOSTIC_CODE(0x00466850, nfs::math::MultiplyInto3);
NFS_BIND_CODE(0x00469680, nfs::math::MultiplyInto3);
NFS_DIAGNOSTIC_CODE(0x00469680, nfs::math::MultiplyInto3);

NFS_BIND_CODE(0x004013e0, nfs::math::Scale3);
NFS_DIAGNOSTIC_CODE(0x004013e0, nfs::math::Scale3);
NFS_BIND_CODE(0x00401440, nfs::math::Scale3);
NFS_DIAGNOSTIC_CODE(0x00401440, nfs::math::Scale3);
NFS_BIND_CODE(0x00401b80, nfs::math::Scale3);
NFS_DIAGNOSTIC_CODE(0x00401b80, nfs::math::Scale3);
NFS_BIND_CODE(0x00486930, nfs::math::Scale3);
NFS_DIAGNOSTIC_CODE(0x00486930, nfs::math::Scale3);
NFS_BIND_CODE(0x0048da90, nfs::math::Scale3);
NFS_DIAGNOSTIC_CODE(0x0048da90, nfs::math::Scale3);

NFS_BIND_CODE(0x004014b0, nfs::math::UMath_ScaleAdd);
NFS_DIAGNOSTIC_CODE(0x004014b0, nfs::math::UMath_ScaleAdd);
NFS_BIND_CODE(0x00401c10, nfs::math::UMath_ScaleAdd);
NFS_DIAGNOSTIC_CODE(0x00401c10, nfs::math::UMath_ScaleAdd);
NFS_BIND_CODE(0x004865d0, nfs::math::UMath_ScaleAdd);
NFS_DIAGNOSTIC_CODE(0x004865d0, nfs::math::UMath_ScaleAdd);
NFS_BIND_CODE(0x00486960, nfs::math::UMath_ScaleAdd);
NFS_DIAGNOSTIC_CODE(0x00486960, nfs::math::UMath_ScaleAdd);

NFS_BIND_CODE(0x00401470, nfs::math::AddScaled3);
NFS_DIAGNOSTIC_CODE(0x00401470, nfs::math::AddScaled3);
NFS_BIND_CODE(0x00401810, nfs::math::AddScaled3);
NFS_DIAGNOSTIC_CODE(0x00401810, nfs::math::AddScaled3);
NFS_BIND_CODE(0x00667800, nfs::math::AddScaled3);
NFS_DIAGNOSTIC_CODE(0x00667800, nfs::math::AddScaled3);
NFS_BIND_CODE(0x006678b0, nfs::math::AddScaled3);
NFS_DIAGNOSTIC_CODE(0x006678b0, nfs::math::AddScaled3);

NFS_BIND_CODE(0x00486690, nfs::math::Negate3Keep4);
NFS_DIAGNOSTIC_CODE(0x00486690, nfs::math::Negate3Keep4);
NFS_BIND_CODE(0x004869f0, nfs::math::Negate3Keep4);
NFS_DIAGNOSTIC_CODE(0x004869f0, nfs::math::Negate3Keep4);

NFS_BIND_CODE(0x00401b50, nfs::math::Negate3);
NFS_DIAGNOSTIC_CODE(0x00401b50, nfs::math::Negate3);
NFS_BIND_CODE(0x00762150, nfs::math::Negate3);
NFS_DIAGNOSTIC_CODE(0x00762150, nfs::math::Negate3);
NFS_BIND_CODE(0x00762240, nfs::math::Negate3);
NFS_DIAGNOSTIC_CODE(0x00762240, nfs::math::Negate3);

NFS_BIND_CODE(0x004015a0, nfs::math::UMath_LengthSquare);
NFS_DIAGNOSTIC_CODE(0x004015a0, nfs::math::UMath_LengthSquare);
NFS_BIND_CODE(0x00401600, nfs::math::UMath_LengthSquare);
NFS_DIAGNOSTIC_CODE(0x00401600, nfs::math::UMath_LengthSquare);
NFS_BIND_CODE(0x00401a20, nfs::math::UMath_LengthSquare);
NFS_DIAGNOSTIC_CODE(0x00401a20, nfs::math::UMath_LengthSquare);
NFS_BIND_CODE(0x005c5850, nfs::math::UMath_LengthSquare);
NFS_DIAGNOSTIC_CODE(0x005c5850, nfs::math::UMath_LengthSquare);
NFS_BIND_CODE(0x0068a160, nfs::math::UMath_LengthSquare);
NFS_DIAGNOSTIC_CODE(0x0068a160, nfs::math::UMath_LengthSquare);

NFS_BIND_CODE(0x0045f340, nfs::math::Distance3);
NFS_DIAGNOSTIC_CODE(0x0045f340, nfs::math::Distance3);
NFS_BIND_CODE(0x005c69a0, nfs::math::Distance3Reversed);
NFS_DIAGNOSTIC_CODE(0x005c69a0, nfs::math::Distance3Reversed);

NFS_BIND_CODE(0x00653620, nfs::math::BlendOne);
NFS_DIAGNOSTIC_CODE(0x00653620, nfs::math::BlendOne);
NFS_BIND_CODE(0x00653740, nfs::math::BlendOne);
NFS_DIAGNOSTIC_CODE(0x00653740, nfs::math::BlendOne);

NFS_BIND_CODE(0x0045c850, nfs::math::Length2<0x4u>);
NFS_DIAGNOSTIC_CODE(0x0045c850, nfs::math::Length2<0x4u>);
NFS_BIND_CODE(0x004667c0, nfs::math::Length2<0x4u>);
NFS_DIAGNOSTIC_CODE(0x004667c0, nfs::math::Length2<0x4u>);

NFS_BIND_CODE(0x00401910, nfs::math::Dot2);
NFS_DIAGNOSTIC_CODE(0x00401910, nfs::math::Dot2);
NFS_BIND_CODE(0x0045c870, nfs::math::Dot2);
NFS_DIAGNOSTIC_CODE(0x0045c870, nfs::math::Dot2);
NFS_BIND_CODE(0x007216c0, nfs::math::Dot2);
NFS_DIAGNOSTIC_CODE(0x007216c0, nfs::math::Dot2);

NFS_BIND_CODE(0x0045c810, nfs::math::ScaleWordRadians);
NFS_DIAGNOSTIC_CODE(0x0045c810, nfs::math::ScaleWordRadians);
NFS_BIND_CODE(0x00466780, nfs::math::ScaleWordDegrees);
NFS_DIAGNOSTIC_CODE(0x00466780, nfs::math::ScaleWordDegrees);


// 0x00492bb0 and 0x005d06a0 are cdecl and take the matrix first; 0x005c60e0
// is cdecl over the transpose; 0x005c8a30 is the fastcall pair above.
NFS_BIND_CODE(0x00492bb0, nfs::math::MatrixToQuaternion<3u, false>);
NFS_DIAGNOSTIC_CODE(0x00492bb0, nfs::math::MatrixToQuaternion<3u, false>);
NFS_BIND_CODE(0x005c60e0, nfs::math::MatrixToQuaternion<3u, true>);
NFS_DIAGNOSTIC_CODE(0x005c60e0, nfs::math::MatrixToQuaternion<3u, true>);
NFS_BIND_CODE(0x005d06a0, nfs::math::MatrixToQuaternion<4u, false>);
NFS_DIAGNOSTIC_CODE(0x005d06a0, nfs::math::MatrixToQuaternion<4u, false>);
NFS_BIND_CODE(0x005c8a30, nfs::math::MatrixToQuaternionFast);
NFS_DIAGNOSTIC_CODE(0x005c8a30, nfs::math::MatrixToQuaternionFast);

// A bare-jmp thunk onto the instantiation above: same body, new address.
NFS_BIND_CODE(0x004869d0, nfs::math::MatrixToQuaternion<4u, false>);
NFS_DIAGNOSTIC_CODE(0x004869d0, nfs::math::MatrixToQuaternion<4u, false>);

#endif
