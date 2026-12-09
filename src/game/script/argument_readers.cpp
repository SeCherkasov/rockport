#include "game/script/speedscript.h"
#include "game/string/formatting/formatter.h"
#include "core/hook.h"
#include "game/script/original_data/objects.h"


namespace nfs::script {
namespace {
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}


int FormatAnswer(char* buffer, int capacity, const char* format, ...) {
    __builtin_va_list arguments;
    __builtin_va_start(arguments, format);
    const int written = ::nfs::str::format::PrintfFormatter::FormatBounded(buffer, capacity - 1, format,
                                            arguments);
    buffer[capacity - 1] = '\0';
    __builtin_va_end(arguments);
    return written;
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Position text uses the existing shared buffer. It is not owned by a call.
const char* NFS_THISCALL SpeedScript::GetPositionName(void* self) {
    auto* const script = static_cast<::nfs::script::SpeedScript*>(self);
    auto* const answer = reinterpret_cast<::nfs::copy::Bss_00910F08*>(
        NFS_AT(bss_00910F08));
    constexpr int kAnswerCapacity =
        static_cast<int>(sizeof(answer->text));

    const int index = script->field_160;
    if (index > 0 && index <= At<int>(self, 0x154)) {
        unsigned char* const record =
            At<unsigned char*>(self, 0x15c) + index * 12 - 12;
        if (record != nullptr) {
            const unsigned slot = record[0] * 0x54u;
            const char* const name =
                reinterpret_cast<const char*>(
                    static_cast<unsigned char*>(self) + slot + 4);
            const unsigned line = *reinterpret_cast<unsigned short*>(record + 8);
            FormatAnswer(answer->text, kAnswerCapacity,
                         Text(NFS_AT(rdata_008943E8)), line, name);
            return answer->text;
        }
    }

    FormatAnswer(answer->text, kAnswerCapacity, "%s",
                 reinterpret_cast<const char*>(
                     static_cast<unsigned char*>(self) + 4));
    return answer->text;
}

// 0x00464AE0. thiscall. The next argument of the script line, or null with a
// complaint written to the parser's message handler.
//
// A record is an argument only while its second byte is zero; the first byte
// picks the slot the text lives in, one slot further along than GetPositionName
// reads, and the word at +0x04 is the offset into it. A record whose text
// resolves to nothing is not an argument either, and takes the same way out
// as having none left -- but it has already been stepped over by then.
const char* NFS_THISCALL SpeedScript::ReadArgument(void* self) {
    auto* const script = static_cast<::nfs::script::SpeedScript*>(self);
    const char* argument = nullptr;

    const int index = script->field_160;
    if (index < At<int>(self, 0x154)) {
        unsigned char* const record = At<unsigned char*>(self, 0x15c) + index * 12;
        if (record != nullptr && record[1] == 0) {
            script->field_160 = index + 1;
            const unsigned slot = (record[0] + 1u) * 0x54u;
            argument = At<char*>(self, slot) +
                       *reinterpret_cast<unsigned*>(record + 4);
        }
    }

    if (argument == nullptr) {
        SpeedScript::LogFormat(
            self, Text(NFS_AT(rdata_008943F8)), GetPositionName(self));
    }
    return argument;
}

// If logging returns, range errors still return the parsed low byte/word.
// Keep the full integer alive across position formatting and logging.
char NFS_THISCALL SpeedScript::ReadByteArgument(void* self) {
    const int value = SpeedScript::ReadNumberArgument(self);
    if (value < -0x80 || value > 0xff) {
        SpeedScript::LogFormat(
            self, reinterpret_cast<const char*>(NFS_AT_INT(rdata_00894498)), value,
            GetPositionName(self));
    }
    return static_cast<char>(value);
}

short NFS_THISCALL SpeedScript::ReadShortArgument(void* self) {
    const int value = SpeedScript::ReadNumberArgument(self);
    if (value < -0x8000 || value > 0xffff) {
        SpeedScript::LogFormat(
            self, reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089443C)), value,
            GetPositionName(self));
    }
    return static_cast<short>(value);
}

}  // namespace nfs::script

NFS_BIND_CODE(0x00464a70, nfs::script::SpeedScript::GetPositionName);
NFS_DIAGNOSTIC_CODE(0x00464a70, nfs::script::SpeedScript::GetPositionName);
NFS_BIND_CODE(0x00464ae0, nfs::script::SpeedScript::ReadArgument);
NFS_DIAGNOSTIC_CODE(0x00464ae0, nfs::script::SpeedScript::ReadArgument);
NFS_BIND_CODE(0x00465390, nfs::script::SpeedScript::ReadByteArgument);
NFS_DIAGNOSTIC_CODE(0x00465390, nfs::script::SpeedScript::ReadByteArgument);
NFS_BIND_CODE(0x00464b90, nfs::script::SpeedScript::ReadShortArgument);
NFS_DIAGNOSTIC_CODE(0x00464b90, nfs::script::SpeedScript::ReadShortArgument);
