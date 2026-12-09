#include "game/lua/values/numeric_runtime.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/f32_nan_selection.h"
#include <bit>
#include <cmath>
#include <cstring>

namespace nfs::lua::numeric {
namespace {
unsigned Kind(const Value* value) { return static_cast<const volatile Value*>(value)->kind; }
unsigned Payload(const Value* value) { return static_cast<const volatile Value*>(value)->payload; }
float Float(unsigned word) { return std::bit_cast<float>(word); }
float LoadNumber(unsigned word) {
    // FLD quiets an SNaN even when no arithmetic follows it. A direct
    // float-double-float cast can be optimized into an unmodified bit copy.
    volatile math::Calculation loaded=Float(word);
    return math::StoreCalculation32(loaded);
}
void Store(Value* destination,unsigned kind,unsigned payload) {
    static_cast<volatile Value*>(destination)->kind=kind;
    static_cast<volatile Value*>(destination)->payload=payload;
}
const str::numbers::DecimalRuntime& Decimal(const Runtime& runtime) {
    static const str::numbers::DecimalRuntime cLocale;
    return runtime.decimal ? *runtime.decimal : cLocale;
}
Value* Convert(Value* value,Value& temporary,const Runtime& runtime) {
    const unsigned kind=Kind(value);
    if (kind==3) return value;
    if (kind!=4) return nullptr;
    float parsed;
    if (!ParseNumber(runtime.text(runtime.context,Payload(value)),&parsed,Decimal(runtime))) return nullptr;
    Store(&temporary,3,std::bit_cast<unsigned>(parsed));
    return &temporary;
}

template<class Real> void Publish(Value* left,Value* right,Value* destination,unsigned event) {
    // This write can replace either operand payload through partial overlap.
    static_cast<volatile Value*>(destination)->kind=3;
    const bool reverse=event==5||event==7;
    const float loaded=Float(Payload(reverse?right:left));
    volatile math::Calculation registerValue=loaded;
    const float memory=Float(Payload(reverse?left:right));
    math::Calculation result;
    switch(event) {
    case 5:result=registerValue+memory;break;
    case 6:result=registerValue-memory;break;
    case 7:result=registerValue*memory;break;
    default:result=registerValue/memory;break;
    }
    const float rounded=math::StoreCalculation32(math::RoundCalculation<Real>(result));
    unsigned answer=std::bit_cast<unsigned>(rounded);
    const unsigned loadedWord=std::bit_cast<unsigned>(loaded),memoryWord=std::bit_cast<unsigned>(memory);
    answer=math::SelectLoadedFloatNaN(loadedWord,memoryWord,answer);
    static_cast<volatile Value*>(destination)->payload=answer;
}
Value* Find(Stack& stack,int index) {
    if (index>0) {
        const std::ptrdiff_t offset=std::ptrdiff_t(index)-1;
        return offset<stack.top-stack.base?stack.base+offset:nullptr;
    }
    return stack.pseudoIndex(stack.context,index);
}
void ErrorFor(const Runtime& runtime,const Value* value,Error error,int index=0) {
    runtime.error(runtime.context,value,error,index);
}
} // namespace
bool ParseNumber(const char* text,float* output,const str::numbers::DecimalRuntime& runtime) {
    const char* end;
    const double value = str::numbers::ParseDecimalDouble(text,&end,runtime);
    const float rounded = math::StoreCalculation32(value);
    if (end == text) return false;
    while (str::numbers::DecimalWhitespace(runtime,static_cast<unsigned char>(*end))) ++end;
    if (*end) return false;
    // ParseNumber reloads the rounded binary32 only after validation.
    *output = math::StoreCalculation32(math::Calculation(rounded));
    return true;
}

void Arithmetic(Value* left,Value* destination,Value* right,unsigned event,const Runtime& runtime) {
    Value temporaryLeft,temporaryRight;
    Value* convertedLeft=Convert(left,temporaryLeft,runtime);
    Value* convertedRight=convertedLeft?Convert(right,temporaryRight,runtime):nullptr;
    if(convertedRight) {
        if(event>=5&&event<=8)math::WithPrecision([&]<class Real>{Publish<Real>(convertedLeft,convertedRight,destination,event);});
        else if(event==9)runtime.powerMethod(runtime.context,destination,convertedLeft,convertedRight);
        return;
    }
    if(runtime.binaryEvent(runtime.context,left,right,destination,event))return;
    const Value* subject=right;
    if(Kind(left)!=3) {
        float unused;
        if(Kind(left)!=4||!ParseNumber(runtime.text(runtime.context,Payload(left)),&unused,Decimal(runtime)))subject=left;
    }
    ErrorFor(runtime,subject,Error::Arithmetic);
}
void Negate(Value* source,Value* destination,const Runtime& runtime) {
    Value temporary;
    if(Value* converted=Convert(source,temporary,runtime)) {
        // 60F281 publishes the tag before loading the numeric operand.
        // A destination displaced by one DWORD can replace that payload.
        static_cast<volatile Value*>(destination)->kind=3;
        volatile math::Calculation loaded=Float(Payload(converted));
        const float answer=math::StoreCalculation32(-loaded);
        static_cast<volatile Value*>(destination)->payload=std::bit_cast<unsigned>(answer);return;
    }
    Value nil{0,0};
    if(runtime.binaryEvent(runtime.context,source,&nil,destination,10))return;
    float unused;
    const Value* subject=Kind(source)!=3&&(Kind(source)!=4||!ParseNumber(runtime.text(runtime.context,Payload(source)),&unused,Decimal(runtime)))?source:&nil;
    ErrorFor(runtime,subject,Error::Arithmetic);
}
bool AdvanceNumericFor(const Value* index,const Value* step,const Value* limit,float* next) {
    return math::WithPrecision([&]<class Real> {
        const float increment=Float(Payload(step));
        const unsigned bound=Payload(limit);
        const unsigned indexWord=Payload(index);
        const unsigned answerWord=math::SelectLoadedFloatNaN(std::bit_cast<unsigned>(increment),indexWord,
            std::bit_cast<unsigned>(math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(increment)+Float(indexWord)))));
        const float answer=Float(answerWord);
        *next=answer;
        volatile bool positive=increment>0;
        return positive?answer<=Float(bound):answer>=Float(bound);
    });
}
bool NumericFor(Value* index,Value* limit,Value* step,unsigned bx,unsigned& programCounter,const Runtime& runtime) {
    if(Kind(index)!=3){ErrorFor(runtime,index,Error::InitialFor);return false;}
    for(Value* value:{limit,step})if(Kind(value)!=3) {
        float number;
        if(Kind(value)!=4||!ParseNumber(runtime.text(runtime.context,Payload(value)),&number,Decimal(runtime))) {
            ErrorFor(runtime,value,value==limit?Error::LimitFor:Error::StepFor);return false;
        }
        Store(value,3,std::bit_cast<unsigned>(number));
    }
    float next;
    if(!AdvanceNumericFor(index,step,limit,&next))return false;
    programCounter+=bx-0x1ffffu;
    static_cast<volatile Value*>(index)->payload=std::bit_cast<unsigned>(next);
    return true;
}
float Number(Stack& stack,int index) {
    Value* value=Find(stack,index);if(!value)return 0;
    Value temporary;
    value=Convert(value,temporary,stack.runtime);
    return value?LoadNumber(Payload(value)):0;
}
bool IsNumber(Stack& stack,int index) {
    Value* value=Find(stack,index);if(!value)return false;
    Value temporary;return Convert(value,temporary,stack.runtime)!=nullptr;
}
float CheckArgument(Stack& stack,int index) {
    volatile float rounded=Number(stack,index);
    if(rounded==0&&!IsNumber(stack,index))ErrorFor(stack.runtime,nullptr,Error::Argument,index);
    return rounded;
}
float OptionalArgument(Stack& stack,int index,const volatile float& fallback) {
    Value* value=Find(stack,index);
    if(!value||std::bit_cast<int>(Kind(value))<=0)return LoadNumber(std::bit_cast<unsigned>(static_cast<float>(fallback)));
    return CheckArgument(stack,index);
}
void PushNumberBits(Stack& stack,unsigned word) {
    Store(stack.top,3,word);++stack.top;
}
} // namespace nfs::lua::numeric
