#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace nfs::expr {
enum class MathBuiltin : unsigned {
    Sin, Cos, Tan, Asin, Acos, Atan, Atan2, Sinh, Cosh, Tanh, Exp, Log,
    Log10, Mod, Pow, Sqrt, Ceil, Abs, Floor, Round, Hypot, Hypot3d
};
struct NumericBuiltin {
    unsigned key;
    unsigned arity;
    MathBuiltin function;
};
unsigned CallMathBuiltin(MathBuiltin function, const unsigned* arguments);
std::span<const NumericBuiltin> MathBuiltins();
struct ExpressionScratch {
    // The historical evaluator returns the slot above its top. The owner
    // supplies the initial bytes for programs that never wrote that slot.
    std::array<unsigned, 129> words;
    // 5D5C30 pushes only the first operand. Its callee sees these two
    // additional words from the dispatch packet, not operands two/three.
    // The VM owner must supply them when it uses the historical arity3 ABI.
    std::array<unsigned, 2> threeArgumentTail;
};
using ExpressionResolver = unsigned(unsigned, unsigned, void*, void*);
unsigned EvaluateNumericExpression(const void* program, ExpressionResolver* resolve,
                                   void* owner, void* context, ExpressionScratch& scratch,
                                   std::span<const NumericBuiltin> builtins = MathBuiltins());

// Packed 20-byte records remain data. Slot values are native pointer-sized
// words; the expression stream itself continues to carry binary32 words.
struct ExpressionSlotSource {
    void* context;
    const std::byte* (*block)(void*);
    void (*build)(void*, unsigned kind, const std::byte* data, unsigned count,
                   std::uintptr_t* result);
};
std::uintptr_t FillExpressionSlots(const ExpressionSlotSource&, std::uintptr_t fallback,
                                 ExpressionScratch& scratch);
} // namespace nfs::expr
