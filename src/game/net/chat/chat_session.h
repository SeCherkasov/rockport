#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::net {
struct ChatSessionEntries;

// Borrowed prefix shared by the four connection/parameter-line operations.
// No allocation size or fields beyond flagsLine are inferred here.
struct ChatSession {
    static bool NFS_THISCALL Open(ChatSession*, void* context, const char* host,
                                  int code, const void* settings, const char* text);
    static bool NFS_THISCALL SendName(ChatSession*, const char* name, int port, int time);
    static bool NFS_THISCALL SendLogin(ChatSession*, const char* name, const char* password);
    static bool NFS_THISCALL SendFlags(ChatSession*, unsigned char first, unsigned char second);

private:
    friend struct ChatSessionEntries;
    struct OpenArguments;
    struct NameArguments;
    struct LoginArguments;
    struct FlagArguments;
    struct ParameterLine;
    bool OpenConnection(OpenArguments& arguments);
    bool SendNameLine(NameArguments& arguments);
    bool SendLoginLine(LoginArguments& arguments);
    bool SendFlagLine(FlagArguments& arguments);
    bool CreateOrCloseTransport(void* const volatile& context, const char* host);
    void SelectTransportStep(int code);
    bool SendParameterLine(int code, char* line, void* callback,
                           volatile unsigned char& empty);

public:
    void* volatile transport;
    unsigned stateWords[0x21];
    char nameLine[0x48];
    char loginLine[0x60];
    unsigned char unknown130[8];
    char flagsLine[0xc];
};
static_assert(offsetof(ChatSession, transport) == 0);
static_assert(offsetof(ChatSession, stateWords) == 4);
static_assert(offsetof(ChatSession, nameLine) == 0x88);
static_assert(offsetof(ChatSession, loginLine) == 0xd0);
static_assert(offsetof(ChatSession, unknown130) == 0x130);
static_assert(offsetof(ChatSession, flagsLine) == 0x138);
}  // namespace nfs::net
