#include "game/runtime/diagnostics/diagnostic_report.h"
#include "game/file/streams/buffers.h"
#include "game/string/formatting/formatter.h"
#include "core/hook.h"

namespace nfs::str::format {
namespace {
void ReportPointer(const void* pointer, int line, const char* message) {
    constexpr char source[] = R"(f:\vs70builds\3077\vc\crtbld\crt\src\vswprint.c)";
    if (!pointer && runtime::DiagnosticReport::Report(
                        2, source, line, nullptr, message) == 1)
        __asm__ volatile("int3");
}
}  // namespace

int WidePrintfFormatter::ToBuffer(unsigned short* buffer, int characters,
                                  const unsigned short* format, char* arguments) {
    ReportPointer(buffer, 0x5c, "string != NULL");
    ReportPointer(format, 0x5d, "format != NULL");
    file::Stream output;
    output.flag = 0x42;
    output.base = reinterpret_cast<char*>(buffer);
    output.ptr = output.base;
    output.count = static_cast<int>(static_cast<unsigned>(characters) * 2u);
    const int written = Write(&output, format, arguments);
    // The original terminates with two separate byte writes, even after error.
    for (unsigned byte = 0; byte != 2; ++byte) {
        output.count = static_cast<int>(static_cast<unsigned>(output.count) - 1u);
        if (output.count >= 0) {
            *output.ptr = '\0';
            ++output.ptr;
        } else file::StreamBuffers::WriteByte(0, &output);
    }
    return written;
}

}  // namespace nfs::str::format

NFS_BIND_CODE(0x0085da70, nfs::str::format::WidePrintfFormatter::ToBuffer);
NFS_DIAGNOSTIC_CODE(0x0085da70, nfs::str::format::WidePrintfFormatter::ToBuffer);
