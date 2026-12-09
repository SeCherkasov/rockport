#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/string/numbers/number_list.h"
#include "game/string/byte_string.h"
#include "game/memory/runtime_memory.h"
#include "game/math/sampling/sample_table.h"
#include "core/fill.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str::numbers {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
bool IsSeparator(NumberList::Separator* separator, const char* at) {
    return separator(static_cast<unsigned char>(*at)) != 0;
}
}
int NumberList::IsOutside(int first) {
    const unsigned char raw = static_cast<unsigned char>(first);
    if (raw == 0x2du || raw == 0x2eu) {
        return 0;
    }
    const int value = static_cast<int>(static_cast<signed char>(raw));
    if (value <= 0x30) {
        return value != 0x30 ? 1 : 0;
    }
    const int clamped = value <= 0x39 ? value : 0x39;
    return value != clamped ? 1 : 0;
}

int NumberList::Split(char* text, char*** runs, Separator* separator) {
    while (*text != '\0' && IsSeparator(separator, text)) {
        ++text;
    }
    int count = 0;
    for (const char* scan = text; *scan != '\0';) {
        if (IsSeparator(separator, scan)) {
            ++scan;
            continue;
        }
        ++count;
        while (*scan != '\0' && !IsSeparator(separator, scan)) {
            ++scan;
        }
    }
    *runs = static_cast<char**>(
        ::nfs::memory::runtime::Allocate(static_cast<unsigned>(count) * 4u));
    for (int run = 0; run < count; ++run) {
        (*runs)[run] = text;
        while (*text != '\0' && !IsSeparator(separator, text)) {
            ++text;
        }
        char* const end = text;
        while (*text != '\0' && IsSeparator(separator, text)) {
            ++text;
        }
        *end = '\0';
    }
    return count;
}

long double NumberList::ParseScalar(const char* text) {
    const char* cursor = text + (text[0] == '-' ? 1 : 0);
    long double value = Global<const float>(NFS_AT(sharedFloatZero));
    long double scale = Global<const float>(NFS_AT(sharedUnitAndBaseInterface));
    if (*cursor == '\0') { return value; }
    bool fraction = false;
    do {
        const char letter = *cursor;
        if (letter == '.') {
            fraction = true;
        } else {
            if (fraction) {
                scale *= Global<const float>(NFS_AT(earlySharedFloat0p1));
            } else {
                value *= Global<const float>(NFS_AT(earlySharedFloatTen));
            }
            int digit = static_cast<signed char>(letter) - 0x30;
            if (digit <= 0) {
                digit = 0;
            } else if (digit > 9) {
                digit = 9;
            }
            value += static_cast<long double>(digit) * scale;
        }
        ++cursor;
    } while (*cursor != '\0');
    return value;
}

int NumberList::Parse(const char* text, float* into, int room) {
    // 0x005E8CCB: the copy the splitter is allowed to cut, terminator and all.
    const unsigned bytes = ::nfs::str::bytes::Length(text) + 1u;
    char* const copy =
        static_cast<char*>(::nfs::memory::runtime::Allocate(bytes));
    ::nfs::CopyBlock(copy, text, bytes);

    char** runs = nullptr;
    int found = Split(copy, &runs, IsOutside);

    if (found > room) {
        // 0x005E8D11: more runs than slots. They are read into a block of
        // their own and the slots take a resampling of it.
        float* const gathered = static_cast<float*>(
            ::nfs::memory::runtime::Allocate(static_cast<unsigned>(found) * 4u));
        for (int run = 0; run < found; ++run) {
            gathered[run] =
                static_cast<float>(ParseScalar(runs[run]));
        }

        ::nfs::math::SampleTable table;
        table.count = found;
        table.start = 0.0f;
        // 0x005E8D5A: the original rounds the divisor to four bytes with
        // `fstp` and then divides by the four bytes it wrote. Written without
        // the slot, GCC keeps the wide `fild` in st(0) and divides by that
        // instead; the slot is what makes the store happen.
        volatile float divisor = static_cast<float>(room - 1);
        table.span = divisor;
        table.step = static_cast<float>(static_cast<long double>(found - 1) /
                                        table.span);
        table.values = gathered;

        for (int slot = 0; slot < room; ++slot) {
            into[slot] = static_cast<float>(
                table.Sample(static_cast<float>(slot)));
        }

        // 0x00652B10 jumps to the one-block CRT release; this caller discards
        // its unspecified EAX reply and uses the void runtime contract.
        ::nfs::memory::runtime::Release(gathered);
        found = room;
    } else {
        // 0x005E8DBB: one run per slot.
        for (int run = 0; run < found; ++run) {
            into[run] =
                static_cast<float>(ParseScalar(runs[run]));
        }
        if (found == 1) {
            // 0x005E8DE9: the original copies the word, not the number --
            // `mov ecx,[eax]; mov [eax+0x4],ecx` -- so a signalling pattern
            // stays what it was. A pass through the coprocessor would quiet
            // it, which is why this is a byte copy and not `into[1] =
            // into[0]`.
            __builtin_memcpy(into + 1, into, sizeof *into);
            found = 2;
        }
    }

    ::nfs::memory::runtime::Release(runs);
    ::nfs::memory::runtime::Release(copy);
    return found;
}
}  // namespace nfs::str::numbers
