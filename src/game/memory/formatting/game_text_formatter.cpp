#include "game/memory/formatting/game_text_formatter.h"
#include "game/memory/formatting/game_format.h"
#include "game/frontend/language/package_text.h"
#include "game/time/counter_calibration.h"
#include "core/hook.h"
#include "game/string/debug_text_buffer.h"

namespace nfs::memory {
unsigned IsReadableAligned_45cd30(const void*, unsigned);
namespace {
struct Console final : GameFormatConsole {
    void SetLevel(unsigned char level) override { string::DebugTextBuffer::SetLevel(level); }
    void Append(char ch) override { string::DebugTextBuffer::Append(ch); }
    void FlushPending() override { string::DebugTextBuffer::FlushPending(); }
};
bool Readable(const void* pointer) { return IsReadableAligned_45cd30(pointer, 1) != 0; }
}
// 462A80 keeps its raw i686 argument and sixteen-byte sink ABI. Decoding
// happens here; the parser, arithmetic and final byte emission are shared.
int GameTextFormatter::Format(void* sink, const char* format, char* arguments) {
    auto values = GameFormatArguments::Legacy(arguments);
    Console console;
    const auto environment = GameFormattingEnvironment(&Readable, &console);
    GameFormatTiming timing{time::counterCalibration, GameFormattingStatistics(),
                            frontend::PackageTextBuffer()};
    return FormatGameText(*static_cast<GameFormatSink*>(sink), format, values, environment, &timing);
}
} // namespace nfs::memory
NFS_BIND_CODE(0x00462a80, nfs::memory::GameTextFormatter::Format);
NFS_DIAGNOSTIC_CODE(0x00462a80, nfs::memory::GameTextFormatter::Format);
