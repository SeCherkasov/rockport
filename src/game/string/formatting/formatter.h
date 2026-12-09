#pragma once
#include "game/file/streams/stream.h"

namespace nfs::str::format {
// The packed argument list belongs to the 32-bit game ABI. Publish its new
// cursor before fetching a value: the input storage may alias the cursor.
class ArgumentWords {
public:
    static int TakeWord(char** cursor);
    static unsigned long long TakePair(char** cursor);
    static unsigned short TakeHalf(char** cursor);
};

// A borrowed stream and count form either an output sink or a counting sink.
// Every character can modify the count; a negative count stops further output.
class StreamTextWriter {
public:
    static void Put(int character, file::Stream* stream, int* written);
    static void Repeat(char character, int count, file::Stream* stream, int* written);
    static void Write(const char* text, int count, file::Stream* stream, int* written);
};

class WideStreamTextWriter {
public:
    static void Put(unsigned short character, file::Stream* stream, int* written);
    static void Repeat(unsigned short character, int count, file::Stream* stream, int* written);
    static void Write(const unsigned short* text, int count, file::Stream* stream, int* written);
};

class WidePrintfFormatter {
public:
    static int Write(file::Stream* stream, const unsigned short* format, char* arguments);
    static int ToBuffer(unsigned short* buffer, int characters,
                        const unsigned short* format, char* arguments);
};

class PrintfFormatter {
public:
    // These variadic entry points use the 32-bit game's printf dialect. The
    // Argument forms consume the same packed argument list as Write.
    static int PrintStandard(const char* format, ...);
    static int FormatStandard(const char* format, char* arguments);
    static int PrintStream(file::Stream* stream, const char* format, ...);
    static int FormatStream(file::Stream* stream, const char* format, __builtin_va_list arguments);
    // PrintBuffer and FormatBuffer require sufficient writable storage.
    static int PrintBuffer(char* buffer, const char* format, ...);
    static int FormatBuffer(char* buffer, const char* format, char* arguments);
    static int PrintBounded(char* buffer, int room, const char* format, ...);
    static int FormatBounded(char* buffer, int room, const char* format,
                             __builtin_va_list arguments);

    static int Write(file::Stream* stream, const char* format, char* arguments);
    static int ToStream(file::Stream* stream, const char* format, char* arguments,
                        int standardSlot = -1);
    static int ToBuffer(char* buffer, int capacity, const char* format, char* arguments);
};
}  // namespace nfs::str::format
