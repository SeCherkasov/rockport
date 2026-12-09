#pragma once
#include <cstddef>
#include "game/string/numbers/native_decimal_parser.h"

namespace nfs::lua::numeric {
// Numeric payloads retain their original two-word representation. Non-number
// payloads are opaque owner tokens, resolved to native storage by the source.
struct __attribute__((may_alias)) Value { unsigned kind, payload; };
static_assert(sizeof(Value) == 8);
enum class Error { Arithmetic, InitialFor, LimitFor, StepFor, Argument };
struct Runtime {
    void* context;
    const char* (*text)(void*, unsigned token);
    bool (*binaryEvent)(void*, Value*, Value*, Value*, unsigned event);
    void (*powerMethod)(void*, Value*, Value*, Value*);
    void (*error)(void*, const Value*, Error, int index);
    const str::numbers::DecimalRuntime* decimal = nullptr;
};
bool ParseNumber(const char* text, float* output,
                 const str::numbers::DecimalRuntime& = {});
void Arithmetic(Value* left, Value* destination, Value* right, unsigned event,
                const Runtime& runtime);
void Negate(Value* source, Value* destination, const Runtime& runtime);
bool AdvanceNumericFor(const Value* index, const Value* step,
                       const Value* limit, float* next);
bool NumericFor(Value* index, Value* limit, Value* step, unsigned bx,
                unsigned& programCounter, const Runtime& runtime);
struct Stack {
    Value* base;
    Value* top;
    void* context;
    Value* (*pseudoIndex)(void*, int);
    Runtime runtime;
};
float Number(Stack&, int index);
bool IsNumber(Stack&, int index);
float CheckArgument(Stack&, int index);
float OptionalArgument(Stack&, int index, const volatile float& fallback);
void PushNumberBits(Stack&, unsigned word);
} // namespace nfs::lua::numeric
