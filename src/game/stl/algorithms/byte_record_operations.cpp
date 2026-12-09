#include "game/stl/algorithms/byte_record_operations.h"

namespace nfs::stl {
namespace {
volatile unsigned char& Byte(std::uintptr_t address) {
    return *reinterpret_cast<volatile unsigned char*>(address);
}
const void* Pointer(std::uintptr_t address) { return reinterpret_cast<const void*>(address); }
}
void ByteRecordOperations::Swap(void* first, void* second, unsigned count) {
    ByteSwapArguments arguments{reinterpret_cast<std::uintptr_t>(first), reinterpret_cast<std::uintptr_t>(second), count};
    SwapIncoming(&arguments);
}
void ByteRecordOperations::SortShortRun(void* first, void* last, unsigned width, RecordComparison* comparison) {
    ShortRecordRunArguments arguments{reinterpret_cast<std::uintptr_t>(first), reinterpret_cast<std::uintptr_t>(last), width, comparison};
    SortIncoming(&arguments);
}
void ByteRecordOperations::SwapIncoming(volatile ByteSwapArguments* arguments) {
    const std::uintptr_t first = arguments->first;
    const std::uintptr_t second = arguments->second;
    if (first == second) return;
    for (;;) {
        const unsigned count = arguments->count;
        arguments->count = count - 1u;
        if (count == 0) return;
        const unsigned char saved = Byte(arguments->first);
        const std::uintptr_t destination = arguments->first;
        const std::uintptr_t source = arguments->second;
        const unsigned char replacement = Byte(source);
        Byte(destination) = replacement;
        arguments->first = arguments->first + 1u;
        // The first pointer publication precedes this fresh second pointer.
        Byte(arguments->second) = saved;
        arguments->second = arguments->second + 1u;
    }
}
void ByteRecordOperations::SortIncoming(volatile ShortRecordRunArguments* arguments) {
    for (;;) {
        const std::uintptr_t last = arguments->last;
        const std::uintptr_t first = arguments->first;
        if (last <= first) return;
        std::uintptr_t largest = arguments->first;
        const std::uintptr_t begin = arguments->first;
        std::uintptr_t current = begin + arguments->width;
        while (current <= arguments->last) {
            RecordComparison* const comparison = arguments->comparison;
            if (comparison(Pointer(current), Pointer(largest)) > 0) largest = current;
            current += arguments->width;
        }
        const unsigned width = arguments->width;
        const std::uintptr_t end = arguments->last;
        Swap(reinterpret_cast<void*>(largest), reinterpret_cast<void*>(end), width);
        const std::uintptr_t freshEnd = arguments->last;
        arguments->last = freshEnd - arguments->width;
    }
}
}
