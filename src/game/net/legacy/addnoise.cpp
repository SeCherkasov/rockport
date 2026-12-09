#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/runtime/thread_random.h"
#include "game/string/formatting/formatter.h"
#include "game/string/line_endings.h"
#include "game/net/transport/protocol_ascii.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/frontend/legacy/class_008b7df8.h"
#include "game/frontend/original_data/objects.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
int Printf_5252d0(void* name, unsigned objectHash, const char* format, ...);;
using Printf_5252d0Fn = int(void* name, unsigned objectHash, const char* format, ...);;
}  // namespace nfs::frontend

namespace nfs::frontend {
void MarkSubtree(void* node);
using MarkSubtreeFn = void (void* node);
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* NFS_THISCALL RecordAt_56f120(void* self, unsigned char index);
}  // namespace nfs::frontend
namespace nfs::leaf18 {
}  // namespace nfs::leaf18
namespace nfs::net {
int FormatBoundedText_846010(char* destination, unsigned size, const char* format, ...);
}  // namespace nfs::net
namespace nfs::sweep04 {
}  // namespace nfs::sweep04
namespace nfs::sweep51 {
}  // namespace nfs::sweep51
namespace nfs::video {
}  // namespace nfs::video



// AddNoise, BuildRequest, Refresh, ScalePlane, EA library unit 15.

// Front-end screen refresh bodies, x87-heavy.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


}  // namespace

// 0x007FF0C2, 522 bytes. Scales one image plane in two passes through a
// buffer of rows: each source row is filtered horizontally by the line
// routine (0x007FEF9C, or the byte gather 0x007FF091 for a 2:1 x ratio)
// into the buffer, and the buffer's columns vertically (0x007FEF9C, or
// 0x007FF091 / the halving filter 0x007FF02B for a 2:1 y ratio, chosen by
// the last word) into the target. Equal heights skip the buffer. The rows
// are taken in groups of `perGroup` target rows fed by `span` + 1 source
// rows; source rows past the height repeat the previous buffer row
// (`rep movs`, 0x007FF23A), and the last buffer row is carried over as the
// first of the next group (0x007FF2A9). All divisions are unsigned `div`.
// cdecl, fifteen words, bare `ret`; the only caller 0x007FF2CC reads
// nothing back.
using Line7ff0c2Fn = void(const unsigned char* source, int sourceStride,
                          unsigned step, unsigned extent,
                          unsigned char* out, unsigned outStride,
                          unsigned denominator, unsigned count);

void ScalePlane_7ff0c2(const unsigned char* source, unsigned sourcePitch,
                       unsigned sourceWidth, unsigned sourceHeight,
                       unsigned char* target, unsigned targetPitch,
                       unsigned width, unsigned height,
                       unsigned char* buffer, unsigned char taps,
                       unsigned xDen, unsigned xNum, unsigned yDen,
                       unsigned yNum, unsigned smooth) {
    unsigned across = CodeAddress(0x007fef9cu);
    unsigned down = CodeAddress(0x007fef9cu);
    if (xDen == 2 && xNum == 1) {
        across = CodeAddress(0x007ff091u);
    }
    if (yDen == 2 && yNum == 1) {
        down = CodeAddress(0x007ff091u);
        if (smooth == 0) {
            down = CodeAddress(0x007ff02bu);
        }
    }

    if (height == sourceHeight) {
        if (height == 0) {
            return;
        }
        const unsigned char* row = source;
        unsigned char* out = target;
        unsigned count = height;
        do {
            CodeAt<Line7ff0c2Fn>(across)(row, 1, xDen, sourceWidth + 1, out,
                                         1, xNum, width);
            row += sourcePitch;
            out += targetPitch;
        } while (--count != 0);
        return;
    }

    unsigned span;
    unsigned perGroup;
    if (height > sourceHeight) {
        perGroup = static_cast<unsigned>(taps) - 1;
        span = perGroup * sourceHeight / height;
    } else {
        span = static_cast<unsigned>(taps) - 1;
        perGroup = span * yNum / yDen;
    }
    const unsigned extent = sourceWidth + 1;
    CodeAt<Line7ff0c2Fn>(across)(source, 1, xDen, extent, buffer, 1, xNum,
                                 width);
    unsigned groups = (perGroup + height - 1) / perGroup;
    if (groups == 0) {
        return;
    }
    unsigned char* const lastRow = buffer + span * targetPitch;
    const unsigned sourceStep = span * sourcePitch;
    const unsigned targetStep = perGroup * targetPitch;
    const unsigned char* nextSource = source + sourcePitch;
    unsigned char* out = target;
    unsigned sourceRow = 1;
    do {
        if (span + 1 > 1) {
            const unsigned char* row = nextSource;
            unsigned rowIndex = sourceRow;
            unsigned char* previous = buffer;
            unsigned char* line = buffer + targetPitch;
            unsigned count = span;
            do {
                if (rowIndex < sourceHeight) {
                    CodeAt<Line7ff0c2Fn>(across)(row, 1, xDen, extent, line,
                                                 1, xNum, width);
                } else {
                    ::nfs::CopyBlock(line, previous, targetPitch);
                }
                row += sourcePitch;
                ++rowIndex;
                previous += targetPitch;
                line += targetPitch;
            } while (--count != 0);
        }
        if (width != 0) {
            unsigned char* column = buffer;
            unsigned count = width;
            do {
                CodeAt<Line7ff0c2Fn>(down)(
                    column, static_cast<int>(targetPitch), yDen, span + 1,
                    out + (column - buffer), targetPitch, yNum, perGroup);
                ++column;
            } while (--count != 0);
        }
        sourceRow += span;
        out += targetStep;
        ::nfs::CopyBlock(buffer, lastRow, targetPitch);
        nextSource += sourceStep;
    } while (--groups != 0);
}

// 0x00854AF0, 505 bytes. Builds an HTTP request into the connection's
// buffer at +0x628 (capacity +0x62C): the tail " HTTP/1.1\r\nHost: %s%s..."
// is formatted by 0x00846010 into a 0x480-byte local with the host, ":%d"
// of the port when non-zero (0x007C6100 into a zeroed 16-byte local), the
// content length and "Connection: Close\r\n" unless +0x654 is set (then the
// empty text 0x00890978). With extra headers at +0x404 the "User-Agent:"
// line found by 0x00854920 is replaced by them plus "\r\n" (0x008AF2D8).
// Answers -1 when method + path + tail + 1 exceeds the capacity (unsigned
// `jbe` at 0x00854C29), else writes method, path and tail, stores the
// length at +0x634 and answers 0. The /GS cookie (0x00906980, checked by
// 0x007D6CB0) guards only the local buffers and has no C++ form. cdecl,
// six words, bare `ret`; the caller 0x00855228 tests the answer (`jge`).
using Format854af0Fn = int(char* buffer, unsigned size, const char* format,
                           ...);

int BuildRequest_854af0(void* connection, const char* path,
                        const char* host, int port, const char* method,
                        int length) {
    char portText[16] = {};
    if (port != 0) {
        ::nfs::str::format::PrintfFormatter::PrintBuffer(
            portText, reinterpret_cast<const char*>(NFS_AT(rdata_008C7598, 0x14)), port);
    }
    const char* const closing =
        At<int>(connection, 0x654) != 0
            ? reinterpret_cast<const char*>(::nfs::Opaque(NFS_AT(sharedZeroSentinel)))
            : reinterpret_cast<const char*>(::nfs::Opaque(NFS_AT(rdata_008C7598)));
    char request[0x480];
    ::nfs::Named<Format854af0Fn>(&::nfs::net::FormatBoundedText_846010)(
        request, 0x480u, reinterpret_cast<const char*>(NFS_AT(rdata_008C7540)), host,
        portText, length, closing);
    const char* const extra =
        static_cast<const char*>(connection) + 0x404;
    if (*extra != '\0') {
        char* const found = const_cast<char*>(ProtocolAscii::FindNoCase(
            request, reinterpret_cast<const char*>(NFS_AT(rdata_008C7530))));
        if (found != nullptr) {
            ::nfs::CopyText(found, extra);
            char* const end = found + ::nfs::TextLength(found);
            const char* const newline = ::nfs::str::bytes::CRLF();
            __builtin_memcpy(end, newline, 2);
            end[2] = newline[2];
        }
    }
    const unsigned methodLength = ::nfs::TextLength(method);
    const unsigned pathLength = ::nfs::TextLength(path);
    const unsigned requestLength = ::nfs::TextLength(request);
    if (requestLength + pathLength + methodLength + 1 >
        At<unsigned>(connection, 0x62c)) {
        return -1;
    }
    ::nfs::CopyText(At<char*>(connection, 0x628), method);
    const unsigned pathBytes = ::nfs::TextLength(path) + 1;
    char* out = At<char*>(connection, 0x628);
    ::nfs::CopyBlock(out + ::nfs::TextLength(out), path, pathBytes);
    const unsigned requestBytes = ::nfs::TextLength(request) + 1;
    out = At<char*>(connection, 0x628);
    ::nfs::CopyBlock(out + ::nfs::TextLength(out), request, requestBytes);
    At<unsigned>(connection, 0x634) =
        ::nfs::TextLength(At<char*>(connection, 0x628));
    return 0;
}

// 0x007FCAEA, 390 bytes. Adds noise to an 8-bit plane: a 256-byte table is
// filled with the offsets -32..31, each repeated as often as the normal
// density 0x007FCABB (sigma 1 + (63 - level)/78.75, mean 0) at it says
// (times 256, plus 0.5, through _ftol), zero-padded to 256; 0x800 samples
// of it are drawn with rand() (0x007CBF90); then every row gets a run of
// them from a random start added, after each byte is clamped so the sum
// stays in 0..255. cdecl, five words, bare `ret`; no direct callers.
//
// Doubles: 0x007FCB10 `fstp QWORD` rounds sigma to double; 0x007FCB92
// `fst QWORD` rounds the next offset, and the loop test at 0x007FCB9D
// (`test ah,0x5` + `jnp` back) runs on plain `sum < 32` against the
// unrounded sum. 0x007FCABB ends in `fdivp; ret` and so answers wide,
// although src/ declares it `double`.
using Density7fcaeaFn = long double(double sigma, double mean, double x);

void AddNoise_7fcaea(unsigned char* rows, unsigned width, unsigned height,
                     int pitch, int level) {
    unsigned char levels[0x100];
    unsigned char samples[0x800];
    volatile double sigmaSlot =
        static_cast<long double>(0x3f - level) *
            NFS_OBJ(rdata_008C38B0) +
        NFS_OBJ(sharedDoubleOne);
    double offset = NFS_OBJ(sharedDoubleNegative32);
    int filled = 0;
    for (;;) {
        const long double density = ::nfs::CodeAt<Density7fcaeaFn>(0x007fcabbu)(
            sigmaSlot, 0.0, offset);
        const int count = ::nfs::math::IntegerConversion::ToInt32(
            density * NFS_OBJ(rdata_008C38A8) +
            NFS_OBJ(sharedDoubleHalf));
        if (count != 0) {
            int step = 0;
            if (count > 0) {
                const unsigned value = static_cast<unsigned char>(
                    ::nfs::math::IntegerConversion::ToInt32(offset));
                ::nfs::FillBlock(levels + filled, value * 0x01010101u,
                                 static_cast<unsigned>(count));
                step = count;
            }
            filled += step;
        }
        const long double next =
            static_cast<long double>(offset) + NFS_OBJ(sharedDoubleOne);
        volatile double offsetSlot = next;
        offset = offsetSlot;
        if (!(next < NFS_OBJ(rdata_008C38A0))) {
            break;
        }
    }
    if (filled < 0x100) {
        ::nfs::FillBlock(levels + filled, 0u,
                         static_cast<unsigned>(0x100 - filled));
    }
    for (unsigned i = 0; i < 0x800; ++i) {
        const unsigned pick =
            static_cast<unsigned>(::nfs::runtime::ThreadRandom::Next()) &
            0xffu;
        samples[i] = levels[pick];
    }
    if (height == 0) {
        return;
    }
    unsigned char* row = rows;
    unsigned remaining = height;
    do {
        const unsigned start =
            static_cast<unsigned>(::nfs::runtime::ThreadRandom::Next()) &
            0xffu;
        const unsigned char* const noise = samples + start;
        if (width != 0) {
            const int low = -static_cast<int>(
                static_cast<signed char>(levels[0]));
            const unsigned char lowByte =
                static_cast<unsigned char>(-levels[0]);
            const int high = low + 0xff;
            for (unsigned x = 0; x < width; ++x) {
                unsigned char* const pixel = ::nfs::Opaque(row + x);
                if (static_cast<int>(*pixel) < low) {
                    *pixel = lowByte;
                }
                if (static_cast<int>(*pixel) > high) {
                    *pixel = static_cast<unsigned char>(0xff - levels[0]);
                }
                *pixel = static_cast<unsigned char>(*pixel + noise[x]);
            }
        }
        row += pitch;
    } while (--remaining != 0);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007ff0c2, nfs::net::ScalePlane_7ff0c2);
NFS_DIAGNOSTIC_CODE(0x007ff0c2, nfs::net::ScalePlane_7ff0c2);
NFS_BIND_CODE(0x00854af0, nfs::net::BuildRequest_854af0);
NFS_DIAGNOSTIC_CODE(0x00854af0, nfs::net::BuildRequest_854af0);
NFS_BIND_CODE(0x007fcaea, nfs::net::AddNoise_7fcaea);
NFS_DIAGNOSTIC_CODE(0x007fcaea, nfs::net::AddNoise_7fcaea);
