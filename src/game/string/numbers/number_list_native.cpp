#include "game/string/numbers/number_list.h"
#include "game/math/sampling/sample_table.h"
#include "game/math/precision_arithmetic.h"
#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

namespace nfs::str::numbers {
// 5E8CC0/5E8B50: same splitter, decimal accumulation and resampling; native
// containers replace the original arrays of DWORD pointers, not the numbers.
int NumberList::IsOutside(int first){
    const auto raw=static_cast<unsigned char>(first);
    if(raw=='-'||raw=='.')return 0;
    const int value=static_cast<signed char>(raw);
    if(value<='0')return value!='0';
    return value>(int)'9';
}
math::Calculation NumberList::ParseScalar(const char* text) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const char* cursor = text + (text[0] == '-' ? 1 : 0);
        math::Calculation value = 0, scale = 1;
        int exponent = 0;
        bool fraction = false;
        for (; *cursor; ++cursor) {
            if (*cursor == '.') {
                fraction = true;
                continue;
            }
            if (fraction) {
                // Keep leading fractional zeros within the normal exponent range
                // until the final binary64 return, including subnormal replies.
                if (value == 0 && scale < 0x1p-512) {
                    if (exponent <= -1024) return 0;
                    scale *= 0x1p512;
                    exponent -= 512;
                }
                scale = math::RoundCalculation<Real>(scale * .1f);
            } else {
                value = math::RoundCalculation<Real>(value * 10.f);
            }
            const int digit = std::clamp(int(static_cast<signed char>(*cursor)) - '0', 0, 9);
            const auto term = math::RoundCalculation<Real>(digit * scale);
            value = math::RoundCalculation<Real>(value + term);
        }
        return exponent ? math::NativeLdexp(value, exponent) : value;
    });
}
int NumberList::Parse(const char* text,float* into,int room){
    std::vector<std::string> runs;
    while(*text){
        while(*text&&IsOutside(static_cast<unsigned char>(*text)))++text;
        const char* begin=text;
        while(*text&&!IsOutside(static_cast<unsigned char>(*text)))++text;
        if(text!=begin)runs.emplace_back(begin,text);
    }
    int found=static_cast<int>(runs.size());
    if(found>room){
        std::vector<float> gathered;gathered.reserve(runs.size());
        for(const auto& run:runs)gathered.push_back(static_cast<float>(ParseScalar(run.c_str())));
        volatile float divisor=static_cast<float>(room-1);
        const float spacing = math::WithPrecision([&]<class Real> {
            return math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(found-1)/divisor));
        });
        const math::SampleTable table{found,0,divisor,spacing,gathered.data()};
        for(int i=0;i<room;++i)into[i]=static_cast<float>(table.Sample(static_cast<float>(i)));
        found=room;
    }else{
        for(int i=0;i<found;++i)into[i]=static_cast<float>(ParseScalar(runs[i].c_str()));
        if(found==1){std::memcpy(into+1,into,sizeof(float));found=2;}
    }
    return found;
}
}
