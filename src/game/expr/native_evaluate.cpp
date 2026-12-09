#include "game/expr/numeric_expression.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/f32_nan_selection.h"
#include "game/math/scalar/power.h"
#include <algorithm>
#include <bit>
#include <cstring>

namespace nfs::expr {
namespace {
unsigned Word(const void* base, unsigned offset) {
    unsigned value;
    std::memcpy(&value,static_cast<const std::byte*>(base)+offset,4);
    return value;
}
unsigned Slot(unsigned key,unsigned element,void* owner,void* context) {
    const unsigned count = Word(owner,0);
    unsigned index = 0;
    while (index < count) {
        const unsigned candidate = Word(owner,0x14+20*index);
        if (candidate == key) break;
        index = 2*index + 1 + (candidate < key ? 1u : 0u);
    }
    if (index >= count || element >= Word(owner,0x1c+20*index)) return 0;
    const auto* slots = static_cast<const std::uintptr_t*>(context);
    return static_cast<unsigned>(slots[Word(owner,0x18+20*index)+element]);
}
} // namespace
unsigned EvaluateNumericExpression(const void* program, ExpressionResolver* resolve,
                                   void* owner,void* context,ExpressionScratch& scratch,
                                   std::span<const NumericBuiltin> builtins) {
    return math::WithPrecision([&]<class Real> {
        const unsigned count = Word(program,0), operands = Word(program,4);
        const auto* stream = static_cast<const std::byte*>(program)+8;
        const auto* cursor = stream+4*operands;
        auto& values = scratch.words;
        int top = 0;
        const auto value = [&](int index) { return std::bit_cast<float>(values[index]); };
        const auto narrow = [](math::Calculation x) {
            return std::bit_cast<unsigned>(math::StoreCalculation32(math::RoundCalculation<Real>(x)));
        };
        const auto boolean = [](bool x) { return x?0x3f800000u:0u; };
        for (unsigned i = 0; i != count; ++i) {
            const unsigned opcode = std::to_integer<unsigned>(cursor[i]);
            if (opcode == 1 || opcode == 2) {
                const unsigned word = Word(stream,0); stream += 4;
                values[top++] = opcode==1?word:resolve(word,0,owner,context);
            } else if (opcode >= 3 && opcode <= 0x11) {
                const bool unary = opcode==8 || opcode==9;
                const float second = value(top-1), first = unary?second:value(top-2);
                top -= unary?1:2;
                unsigned result = 0;
                switch (opcode) {
                case 3: result = math::SelectLoadedFloatNaN(values[top+1],values[top],narrow(math::Calculation(second)+first)); break;
                case 4: result = math::SelectLoadedFloatNaN(values[top],values[top+1],narrow(math::Calculation(first)-second)); break;
                case 5: result = math::SelectLoadedFloatNaN(values[top+1],values[top],narrow(math::Calculation(second)*first)); break;
                case 6: result = math::SelectLoadedFloatNaN(values[top],values[top+1],narrow(math::Calculation(first)/second)); break;
                case 7: result = CallMathBuiltin(MathBuiltin::Pow,values.data()+top); break;
                case 8: result = narrow(-math::Calculation(first)); break;
                case 9: result = boolean(first==0); break;
                case 0xa: { volatile bool a=first!=0,b=second!=0; result=boolean(a&&b); break; }
                case 0xb: { volatile bool a=first!=0,b=second!=0; result=boolean(a||b); break; }
                case 0xc: case 0xd: result=boolean(first==second); break;
                case 0xe: result=boolean(first<second); break;
                case 0xf: result=boolean(first<=second); break;
                case 0x10: result=boolean(first>second); break;
                case 0x11: result=boolean(first>=second); break;
                }
                values[top++] = result;
            } else if (opcode == 0x12) {
                const unsigned second=values[top-1],first=values[top-2];
                const float condition=value(top-3);top-=3;
                values[top++]=condition==0?second:first;
            } else if (opcode >= 0x13 && opcode <= 0x16) {
                const unsigned arity=opcode-0x12,key=Word(stream,0);stream+=4;top-=arity;
                const auto found=std::lower_bound(builtins.begin(),builtins.end(),std::pair{arity,key},[](const NumericBuiltin& entry,auto sought) {
                    return entry.arity<sought.first || (entry.arity==sought.first && entry.key<sought.second);
                });
                // Arity four historically calls a unary function with only
                // the deepest value. Standard seeded builtins use arity1..3.
                if (arity == 3) {
                    const unsigned packet[] = {values[top],scratch.threeArgumentTail[0],scratch.threeArgumentTail[1]};
                    values[top]=CallMathBuiltin(found->function,packet);
                } else values[top]=CallMathBuiltin(found->function,values.data()+top);
                ++top;
            }
        }
        return values[top];
    });
}
std::uintptr_t FillExpressionSlots(const ExpressionSlotSource& source,std::uintptr_t fallback,
                                 ExpressionScratch& scratch) {
    const std::byte* block=source.block(source.context);
    if (!block) return fallback;
    std::uintptr_t slots[64];
    unsigned index=0;
    if (Word(block,0)) do {
        const auto* record=block+0x10+20*index;
        const unsigned kind=Word(record,0);
        if (kind) {
            const auto* data=block+0x10+20*Word(block,0)+Word(block,8)+Word(record,0x10);
            source.build(source.context,kind,data,Word(record,0xc),slots+Word(record,8));
        } else slots[index]=fallback;
        block=source.block(source.context);++index;
    } while (index<Word(block,0));
    block=source.block(source.context);
    const auto* program=block+0x10+20*Word(block,0);
    return EvaluateNumericExpression(program,Slot,const_cast<std::byte*>(block),slots,scratch);
}
} // namespace nfs::expr
