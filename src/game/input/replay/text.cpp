#include "game/input/replay/session.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::str {
unsigned Length(const char* text);
unsigned WideLength(const unsigned short* text);
}

namespace nfs::replay {

void ReplaySession::SyncText(char* text, unsigned channel) {
    if (IsPlaying()) {
        const int count = static_cast<int>(Read(0x10, channel));
        int index = 0;
        for (; index < count; ++index) {
            text[index] = static_cast<char>(Read(8, channel));
        }
        text[index] = '\0';
    }
    if (!IsRecording()) return;
    const int length = static_cast<int>(str::Length(text));
    Record(static_cast<unsigned>(length), 0x10, channel);
    RecordBytes(reinterpret_cast<const signed char*>(text), length, channel);
}

void ReplaySession::SyncText(unsigned short* text, unsigned channel) {
    if (IsPlaying()) {
        const int count = static_cast<int>(Read(0x10, channel));
        int index = 0;
        for (; index < count; ++index) {
            text[index] = static_cast<unsigned short>(Read(0x10, channel));
        }
        text[index] = 0;
    }
    if (!IsRecording()) return;
    const int length = static_cast<int>(str::WideLength(text));
    Record(static_cast<unsigned>(length), 0x10, channel);
    for (int index = 0; index < length; ++index) {
        if (IsRecording()) Record(text[index], 0x10, channel);
    }
}

int ReplaySession::SyncTextBounded(char* text, unsigned channel, unsigned capacity) {
    const unsigned limit = capacity == 0 ? 0 : capacity - 1;
    if (IsPlaying()) {
        const int count = static_cast<int>(Read(0x10, channel));
        unsigned copied = 0;
        for (int index = 0; index < count; ++index) {
            const char character = static_cast<char>(Read(8, channel));
            if (static_cast<unsigned>(index) < limit) {
                text[index] = character;
                copied = static_cast<unsigned>(index) + 1;
            }
        }
        if (capacity != 0) text[copied] = '\0';
    }
    if (capacity == 0) return 0;
    text[limit] = '\0';
    if (!IsRecording()) return 0;
    unsigned length = 0;
    while (length < limit && text[length] != '\0') ++length;
    if (length > 0x7fffffffu) length = 0x7fffffffu;
    int position = Record(length, 0x10, channel);
    for (unsigned index = 0; index < length; ++index) {
        position = IsRecording() ? Record(
            static_cast<unsigned>(static_cast<signed char>(text[index])), 8, channel) : 0;
    }
    return position;
}
}  // namespace nfs::replay

namespace nfs::frontend {
void SyncNarrowString_660320(char* text, unsigned channel) {
    replay::CurrentSession().SyncText(text, channel);
}
void* SyncNarrowStringBounded_660320(char* text, unsigned channel, unsigned capacity) {
    return reinterpret_cast<void*>(static_cast<unsigned>(
        replay::CurrentSession().SyncTextBounded(text, channel, capacity)));
}
}
namespace nfs::input {
void SyncWideString_660400(unsigned short* text, unsigned channel) {
    replay::CurrentSession().SyncText(text, channel);
}
}
NFS_BIND_CODE(0x00660320, nfs::frontend::SyncNarrowString_660320);
NFS_DIAGNOSTIC_CODE(0x00660320, nfs::frontend::SyncNarrowString_660320);
NFS_BIND_CODE(0x00660400, nfs::input::SyncWideString_660400);
NFS_DIAGNOSTIC_CODE(0x00660400, nfs::input::SyncWideString_660400);
