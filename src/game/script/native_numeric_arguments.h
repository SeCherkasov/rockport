#pragma once
#include "game/math/calculation.h"
#include <cstddef>
#include <span>

namespace nfs::script {
struct ScriptArgumentRecord {
    unsigned char source;
    unsigned char kind;
    unsigned short unknown;
    unsigned offset;
    unsigned short line;
    unsigned short unknownA;
};
static_assert(sizeof(ScriptArgumentRecord) == 12);

enum class ScriptArgumentError { Missing, Number, ByteRange, ShortRange };

// The owner supplies the original token records and borrowed text blocks.
// Diagnostics run after the same cursor changes as the i686 parser.
struct SpeedScript {
    std::span<const ScriptArgumentRecord> arguments;
    std::span<const char* const> sources;
    int cursor = 0;
    void* diagnosticContext = nullptr;
    void (*diagnostic)(void*, const SpeedScript&, ScriptArgumentError,
                       const char*, int) = nullptr;

    static const char* ReadArgument(void* self);
    static int ReadNumberArgument(void* self);
    static char ReadByteArgument(void* self);
    static short ReadShortArgument(void* self);
    static math::Calculation ReadFloatArgument(void* self);
    static void ReadVector2Argument(void* self, float* out);
    static float* ReadVector3Argument(void* self, float* out);
    static void ReadVector4Argument(void* self, float* out);
};
math::Calculation bStrToFloat_461020(const char* text);
} // namespace nfs::script
