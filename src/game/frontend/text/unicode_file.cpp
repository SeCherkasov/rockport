#include "game/frontend/text/unicode_file.h"

namespace nfs::file { void* ReadWhole(const char*, int*, unsigned); }
namespace nfs::frontend {
void Swap_45d8f0(unsigned char*);
namespace {
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned short* AtAddress(unsigned address) { return reinterpret_cast<unsigned short*>(address); }
unsigned short* Step(unsigned short* pointer) { return AtAddress(Address(pointer) + 2u); }
unsigned short Read(const unsigned short* pointer) {
    return *static_cast<const volatile unsigned short*>(pointer);
}
void Store(unsigned short* pointer, unsigned short value) {
    *static_cast<volatile unsigned short*>(pointer) = value;
}
}
unsigned short* UnicodeFile::Begin() {
    unsigned short* const first = storage;
    if (first == nullptr) return nullptr;
    cursor = first;
    if (Read(first) == 0xfeff) cursor = Step(first);
    return cursor;
}
UnicodeFile::LineStep UnicodeFile::AdvanceLine(unsigned incomingReply) {
    if (storage == nullptr) return {nullptr, incomingReply};
    unsigned short* scan = cursor;
    if (scan == nullptr) return {nullptr, 0};
    unsigned short* const heldEnd = end;
    unsigned reply = Address(scan);
    if (scan != heldEnd) {
        for (;;) {
            scan = cursor;
            reply = Address(scan);
            if (Read(scan) == 0) break;
            scan = Step(scan);
            reply = Address(scan);
            cursor = scan;
            unsigned short* const freshEnd = end;
            if (scan == freshEnd) break;
        }
    }
    if (cursor != heldEnd) {
        for (;;) {
            scan = cursor;
            reply = Address(scan);
            if (Read(scan) != 0) break;
            scan = Step(scan);
            reply = Address(scan);
            cursor = scan;
            unsigned short* const freshEnd = end;
            if (scan == freshEnd) break;
        }
    }
    if (cursor == heldEnd) cursor = nullptr;
    // Wrap's inlined walker leaves its scan reply in EAX; Next returns the
    // fresh cursor instead. Keep both outcomes at this shared algorithm step.
    return {cursor, reply};
}
unsigned short* UnicodeFile::Next() { return AdvanceLine(0).next; }
unsigned UnicodeFile::SwapEndian(unsigned incomingReply) {
    unsigned short* scan = storage;
    unsigned reply = incomingReply;
    if (scan == end) return reply;
    do {
        Swap_45d8f0(reinterpret_cast<unsigned char*>(scan));
        unsigned short* const freshEnd = end;
        reply = Address(freshEnd);
        scan = Step(scan);
        if (scan == freshEnd) break;
    } while (true);
    return reply;
}
unsigned short* UnicodeFile::SplitLines() {
    unsigned short* scan = storage;
    if (scan == end) return scan;
    do {
        const unsigned short character = Read(scan);
        if (character == 0xa || character == 0xd) Store(scan, 0);
        unsigned short* const freshEnd = end;
        scan = Step(scan);
        if (scan == freshEnd) return scan;
    } while (true);
}
unsigned UnicodeFile::LoadArguments(volatile unsigned* pathThenLength) {
    const char* const path = reinterpret_cast<const char*>(*pathThenLength);
    auto* const loaded = static_cast<unsigned short*>(file::ReadWhole(path,
        reinterpret_cast<int*>(const_cast<unsigned*>(pathThenLength)), 0));
    storage = loaded;
    cursor = nullptr;
    unsigned reply = Address(loaded);
    if (loaded != nullptr) {
        const int bytes = static_cast<int>(*pathThenLength);
        const unsigned characters = static_cast<unsigned>(bytes / 2);
        end = AtAddress(Address(loaded) + characters * 2u);
        if (Read(loaded) == 0xfffe) SwapEndian(reply);
        SplitLines();
        unsigned short* const finalEnd = end;
        reply = Address(finalEnd);
        Store(AtAddress(reply - 2u), 0);
    }
    const bool loadedNow = storage != nullptr;
    return (reply & 0xffffff00u) | static_cast<unsigned>(loadedNow);
}
unsigned UnicodeFile::WrapLines(const volatile unsigned* columns, unsigned short* scan) {
    unsigned reply = 0;
    while (scan != nullptr) {
        unsigned short character = Read(scan);
        int column = 0;
        unsigned short* breakSpace = nullptr;
        reply = 0;
        while (character != 0) {
            column = static_cast<int>(static_cast<unsigned>(column) + 1u);
            if (column > 1 && character == 0x20 && Read(AtAddress(Address(scan) - 2u)) != 0x20) {
                breakSpace = scan;
                reply = Address(scan);
            }
            const int width = static_cast<int>(*columns);
            if (column >= width && breakSpace != nullptr) {
                if (Read(breakSpace) == 0x20) {
                    do {
                        Store(breakSpace, 0);
                        breakSpace = Step(breakSpace);
                    } while (Read(breakSpace) == 0x20);
                }
                const int byteDistance = static_cast<int>(Address(scan) - Address(breakSpace));
                column = byteDistance >> 1;
                breakSpace = nullptr;
                reply = 0;
            }
            character = Read(Step(scan));
            scan = Step(scan);
        }
        const LineStep step = AdvanceLine(reply);
        scan = step.next;
        reply = step.reply;
    }
    return reply;
}
}  // namespace nfs::frontend
