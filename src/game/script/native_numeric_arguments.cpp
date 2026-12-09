#include "game/script/native_numeric_arguments.h"
#include "game/math/precision_arithmetic.h"
#include "game/string/integer_parse.h"
#include <bit>

#if defined(__x86_64__)
namespace nfs::script {
namespace {
void Diagnose(SpeedScript& script, ScriptArgumentError error,
              const char* token = nullptr, int value = 0) {
    if (script.diagnostic)
        script.diagnostic(script.diagnosticContext, script, error, token, value);
}
template<class Real> math::Calculation Parse(const char* text) {
    using math::Calculation;
    const auto round = [](Calculation value) {
        return math::RoundCalculation<Real>(value);
    };
    const char* at = text;
    bool negative = false;
    if (*at == '-') { negative = true; ++at; }
    else if (*at == '+') ++at;
    Calculation value = 0;
    while (*at >= '0' && *at <= '9') {
        value = round(round(value * 10) + (*at++ - '0'));
    }
    constexpr float tenth = std::bit_cast<float>(0x3dcccccdu);
    if (*at == '.') {
        Calculation fraction = 0, scale = 1;
        for (;;) {
            const char letter = *++at;
            if (letter < '0' || letter > '9') break;
            scale = round(scale * tenth);
            fraction = round(fraction + round(Calculation(letter - '0') * scale));
        }
        const float rounded = math::StoreCalculation32(fraction);
        if (fraction != 0) {
            const float nudged = std::bit_cast<float>(std::bit_cast<unsigned>(rounded) + 1u);
            value = round(value + nudged);
        } else value = round(value + fraction);
    }
    if (*at == 'e' || *at == 'E') {
        int power = str::IntegerFromText(at + 1);
        Calculation scale = 1;
        if (power >= 8) {
            int groups = int((unsigned(power - 8) >> 3)) + 1;
            power -= groups * 8;
            do {
                --groups;
                for (int step = 0; step != 8; ++step) scale = round(scale * 10);
            } while (groups != 0);
        }
        if (power > 0) {
            do { --power; scale = round(scale * 10); } while (power != 0);
        } else if (power < 0) {
            unsigned remaining = 0u - unsigned(power);
            do { --remaining; scale = round(scale * tenth); } while (remaining != 0);
        }
        value = round(value * scale);
    }
    return negative ? -value : value;
}
} // namespace

math::Calculation bStrToFloat_461020(const char* text) {
    return math::WithPrecision([&]<class Real> { return Parse<Real>(text); });
}
const char* SpeedScript::ReadArgument(void* self) {
    auto& script = *static_cast<SpeedScript*>(self);
    const char* argument = nullptr;
    if (script.cursor < static_cast<int>(script.arguments.size())) {
        const auto& record = script.arguments[script.cursor];
        if (record.kind == 0) {
            ++script.cursor;
            argument = script.sources[record.source] + record.offset;
        }
    }
    if (argument == nullptr) Diagnose(script, ScriptArgumentError::Missing);
    return argument;
}
int SpeedScript::ReadNumberArgument(void* self) {
    const char* token = ReadArgument(self);
    if (!token) return 0;
    const signed char first = static_cast<signed char>(token[0]);
    if (!((first >= '0' && first <= '9') || first == '-')) {
        Diagnose(*static_cast<SpeedScript*>(self), ScriptArgumentError::Number, token);
        return 0;
    }
    return str::IntegerFromText(token);
}
char SpeedScript::ReadByteArgument(void* self) {
    const int value = ReadNumberArgument(self);
    if (value < -0x80 || value > 0xff)
        Diagnose(*static_cast<SpeedScript*>(self), ScriptArgumentError::ByteRange, nullptr, value);
    return static_cast<char>(value);
}
short SpeedScript::ReadShortArgument(void* self) {
    const int value = ReadNumberArgument(self);
    if (value < -0x8000 || value > 0xffff)
        Diagnose(*static_cast<SpeedScript*>(self), ScriptArgumentError::ShortRange, nullptr, value);
    return static_cast<short>(value);
}
math::Calculation SpeedScript::ReadFloatArgument(void* self) {
    return bStrToFloat_461020(ReadArgument(self));
}
void SpeedScript::ReadVector2Argument(void* self, float* out) {
    const float first = ReadFloatArgument(self), second = ReadFloatArgument(self);
    out[0] = first; out[1] = second;
}
float* SpeedScript::ReadVector3Argument(void* self, float* out) {
    const float first = ReadFloatArgument(self), second = ReadFloatArgument(self);
    const float third = ReadFloatArgument(self);
    out[0] = first; out[1] = second; out[2] = third;
    return out;
}
void SpeedScript::ReadVector4Argument(void* self, float* out) {
    const float first = ReadFloatArgument(self), second = ReadFloatArgument(self);
    const float third = ReadFloatArgument(self), fourth = ReadFloatArgument(self);
    out[0] = first; out[1] = second; out[2] = third; out[3] = fourth;
}
} // namespace nfs::script
#endif
