#include "game/math/native_exponent.h"
#include "game/expr/numeric_expression.h"
#include "core/hash.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/f32_nan_selection.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/inverse_trigonometry.h"
#include "game/math/scalar/transcendentals.h"
#include "game/math/scalar/remainder.h"
#include "game/math/scalar/power.h"
#include <algorithm>
#include <bit>
#include <cmath>

namespace nfs::expr {
unsigned CallMathBuiltin(MathBuiltin function, const unsigned* arguments) {
    return math::WithPrecision([&]<class Real> {
        volatile math::Calculation loaded = std::bit_cast<float>(arguments[0]);
        const float x = math::StoreCalculation32(loaded);
        const auto at = [&](unsigned i) { return std::bit_cast<float>(arguments[i]); };
        using math::Calculation;
        const auto r = [](Calculation value) { return math::RoundCalculation<Real>(value); };
        Calculation result = 0;
        // Below this range the cubic correction is less than half a binary32
        // ULP, but its sign still determines directed rounding. Keeping the
        // subtraction avoids a libm tiny-argument shortcut returning x or 1.
        switch (function) {
        case MathBuiltin::Sin:
            result = x != 0 && std::fabs(x) < 0x1p-12f ? Calculation(x)-Calculation(x)*x*x/6 : nfs::Sine(x); break;
        case MathBuiltin::Cos:
            result = x != 0 && std::fabs(x) < 0x1p-12f ? 1-Calculation(x)*x/2 : nfs::Cosine(x); break;
        case MathBuiltin::Tan:
            if (std::isfinite(x) && std::fabs(x) >= 0x1p63f) return 0xffc00000u;
            result = std::tan(Calculation(x)); break;
        case MathBuiltin::Asin: result = std::fabs(x)<0x1p-33f ? Calculation(x) : math::ArcSine(x); break;
        case MathBuiltin::Acos: result = math::ArcCosine(x); break;
        case MathBuiltin::Atan:
            result = x != 0 && std::fabs(x) < 0x1p-12f ? Calculation(x)-Calculation(x)*x*x/3 : nfs::ArcTangent(x,1); break;
        case MathBuiltin::Atan2: {
            result=nfs::ArcTangent(x,at(1));
            if (arguments[1]>0 && arguments[1]<0x7f800000u &&
                (arguments[0]&0x7fffffffu)<0x7f800000u) {
                const Calculation ratio=Calculation(x)/at(1);
                if (ratio!=0 && std::fabs(ratio)<0x1p-12) result=ratio-ratio*ratio*ratio/3;
            }
            break;
        }
        case MathBuiltin::Sinh: result = math::HyperbolicSine(x); break;
        case MathBuiltin::Cosh: result = math::HyperbolicCosine(x); break;
        case MathBuiltin::Tanh: result = std::fabs(x)<0x1p-33f ? Calculation(x) : math::HyperbolicTangent(x); break;
        case MathBuiltin::Exp: {
            // 5CCE80 rounds the log2 multiplication and the addition after
            // F2XM1 under the caller's precision; it is not CRT exp(x).
            if (std::isinf(x)) { result=loaded-loaded; break; }
            const Calculation scaled = r(Calculation(x) * 0x1.71547652b82fep+0);
            const Calculation whole = std::nearbyint(scaled);
            const Calculation fraction = r(scaled - whole);
            const Calculation mantissa = r(std::expm1(fraction * 0x1.62e42fefa39efp-1) + 1);
            if (!std::isfinite(whole) || whole > 1024 || whole < -1075)
                result = std::exp(Calculation(x));
            else result = ::nfs::math::NativeLdexp(mantissa, static_cast<int>(whole));
            break;
        }
        case MathBuiltin::Log: result = x==1 ? 0.0 : std::log(Calculation(x)); break;
        case MathBuiltin::Log10: result = std::log10(Calculation(x)); break;
        case MathBuiltin::Mod: result = math::TruncatedRemainder(x,at(1)); break;
        case MathBuiltin::Pow:
            if ((arguments[0]&0x7fffffffu)>0x7f800000u ||
                (arguments[1]&0x7fffffffu)>0x7f800000u) {
                // The x87 CI entry propagates a NaN before testing y == 0.
                volatile Calculation base=x;
                volatile Calculation exponent=at(1);
                volatile float raised=math::StoreCalculation32(base+exponent);
                static_cast<void>(raised);
                return ((arguments[0]&0x7fffffffu)>0x7f800000u ? arguments[0] : arguments[1]) | 0x400000u;
            }
            result = math::PowerOfFloats(x,at(1)); break;
        case MathBuiltin::Sqrt: result = r(std::sqrt(Calculation(x))); break;
        case MathBuiltin::Ceil: result = std::ceil(Calculation(x)); break;
        case MathBuiltin::Abs: result = std::fabs(Calculation(x)); break;
        case MathBuiltin::Floor: result = std::floor(Calculation(x)); break;
        case MathBuiltin::Round: result = std::floor(r(Calculation(x) + (x < 0 ? -0.5f : 0.5f))); break;
        case MathBuiltin::Hypot:
            result = r(std::sqrt(r(r(Calculation(at(1))*at(1)) + r(Calculation(x)*x)))); break;
        case MathBuiltin::Hypot3d:
            result = r(std::sqrt(r(r(r(Calculation(at(2))*at(2)) + r(Calculation(at(1))*at(1))) + r(Calculation(x)*x)))); break;
        }
        unsigned answer=std::bit_cast<unsigned>(math::StoreCalculation32(result));
        const auto nan=[](unsigned word) {return (word&0x7fffffffu)>0x7f800000u;};
        const bool pair=function==MathBuiltin::Atan2 || function==MathBuiltin::Mod || function==MathBuiltin::Hypot || function==MathBuiltin::Hypot3d;
        if (pair) {
            const unsigned count=function==MathBuiltin::Hypot3d?3:2;
            unsigned selected=0;
            for(unsigned i=0;i!=count;++i) if(nan(arguments[i])) {
                const unsigned word=arguments[i]|0x400000u;
                selected=selected?math::SelectLoadedFloatNaN(selected,word,selected):word;
            }
            if(selected) return selected;
        }
        // Invalid x87 results use the negative indefinite NaN word.
        if(nan(answer) && !nan(arguments[0]) && (!pair || !nan(arguments[1]))) answer=0xffc00000u;
        return answer;
    });
}
std::span<const NumericBuiltin> MathBuiltins() {
    static const auto entries = [] {
        constexpr const char* names[] = {"sin","cos","tan","asin","acos","atan","atan2","sinh","cosh","tanh","exp","log","log10","mod","pow","sqrt","ceil","abs","floor","round","hypot","hypot3d"};
        std::array<NumericBuiltin,22> result;
        for (unsigned i = 0; i != result.size(); ++i)
            result[i] = {nfs::HashString(names[i]), i==6||i==13||i==14||i==20?2u:i==21?3u:1u, static_cast<MathBuiltin>(i)};
        std::sort(result.begin(),result.end(),[](auto a,auto b) {
            return a.arity < b.arity || (a.arity == b.arity && a.key < b.key);
        });
        return result;
    }();
    return entries;
}
} // namespace nfs::expr
