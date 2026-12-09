#include "game/string/debug_text_buffer.h"

#include "core/hook.h"
#include "game/string/string.h"

namespace nfs::string {
namespace {

constexpr unsigned kPayloadCapacity = 0x7fu;

struct DebugTextState {
    char text[kPayloadCapacity + 1u];
    unsigned cursor;
    unsigned char level;
};

constinit DebugTextState state{};

char* Text() {
    return state.text;
}

unsigned& Cursor() {
    return state.cursor;
}

unsigned char& Level() {
    return state.level;
}

void Emit(unsigned level) {
    ReportDebugText_45cc70(level, Text());
    // The handler can reenter while the old cursor is still published.
    Cursor() = 0u;
}

}  // namespace

void DebugTextBuffer::SetLevel(unsigned char level) {
    Level() = level;
}

// 0x0045EE20. Publish the masked cursor before sending a full buffer.
void DebugTextBuffer::Append(char ch) {
    const unsigned previous = Cursor();
    Text()[previous] = ch;
    const unsigned filled = (previous + 1u) & kPayloadCapacity;
    Cursor() = filled;
    if (filled == kPayloadCapacity) {
        const unsigned level = Level();
        Text()[filled] = '\0';
        Emit(level);
    }
}

void DebugTextBuffer::FlushPending() {
    const unsigned filled = Cursor();
    if (filled != 0u) {
        Text()[filled] = '\0';
        Emit(Level());
    }
}

}  // namespace nfs::string

NFS_BIND_CODE(0x0045ee20, nfs::string::DebugTextBuffer::Append);
NFS_DIAGNOSTIC_CODE(0x0045ee20, nfs::string::DebugTextBuffer::Append);
