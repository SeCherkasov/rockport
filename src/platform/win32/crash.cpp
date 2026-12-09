#include "platform/win32/crash.h"

#include <windows.h>

#include "core/config.h"
#include "core/log.h"
#include "core/target.h"

namespace nfs {
namespace {

// Our own module, so a faulting address can be told apart from the game's.
HMODULE g_self = nullptr;

const char* FaultName(DWORD code) {
    switch (code) {
        case EXCEPTION_ACCESS_VIOLATION:      return "обращение по недопустимому адресу";
        case EXCEPTION_ILLEGAL_INSTRUCTION:   return "недопустимая инструкция";
        case EXCEPTION_PRIV_INSTRUCTION:      return "привилегированная инструкция";
        case EXCEPTION_INT_DIVIDE_BY_ZERO:    return "целочисленное деление на ноль";
        case EXCEPTION_STACK_OVERFLOW:        return "переполнение стека";
        case EXCEPTION_BREAKPOINT:            return "точка останова (int3)";
        case EXCEPTION_DATATYPE_MISALIGNMENT: return "невыровненный доступ";
        default:                              return "исключение";
    }
}

bool Readable(const void* address, unsigned size) {
    MEMORY_BASIC_INFORMATION info;
    if (VirtualQuery(address, &info, sizeof(info)) == 0 || info.State != MEM_COMMIT) {
        return false;
    }
    if ((info.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0) {
        return false;
    }
    // Only within the one region VirtualQuery answered for.
    const auto start = reinterpret_cast<const unsigned char*>(info.BaseAddress);
    const auto end = start + info.RegionSize;
    const auto want = reinterpret_cast<const unsigned char*>(address);
    return want >= start && want + size <= end;
}

// Whether the page at this address may be executed. A slot that points into a
// module is not yet a return address: the report of 20 сентября 2026 printed
// 0x00914768 and 0x0091476c under "candidates", and both are cells in the
// game's .data -- GetModuleHandleEx finds a module for them exactly as it does
// for code. Asking the protection instead costs one more VirtualQuery and
// needs no table of section bounds, so it holds for the game, for us and for
// the system DLLs alike.
bool Executable(const void* address) {
    MEMORY_BASIC_INFORMATION info;
    if (VirtualQuery(address, &info, sizeof(info)) == 0 ||
        info.State != MEM_COMMIT) {
        return false;
    }
    if ((info.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0) {
        return false;
    }
    const DWORD runs = PAGE_EXECUTE | PAGE_EXECUTE_READ |
                       PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    return (info.Protect & runs) != 0;
}

// Keep private executable addresses and stale stack words distinguishable.
// ReadProcessMemory reports inaccessible memory without faulting the reporter.
void DumpFaultMemory(const char* label, unsigned address, unsigned words) {
    MEMORY_BASIC_INFORMATION info{};
    if (VirtualQuery(reinterpret_cast<const void*>(address), &info,
                     sizeof(info)) != 0) {
        LogError("%s 0x%08x: регион 0x%08x, размер 0x%x, состояние 0x%x, "
                 "тип 0x%x, защита 0x%x", label, address,
                 reinterpret_cast<unsigned>(info.BaseAddress),
                 static_cast<unsigned>(info.RegionSize),
                 static_cast<unsigned>(info.State),
                 static_cast<unsigned>(info.Type),
                 static_cast<unsigned>(info.Protect));
    }
    for (unsigned offset = 0; offset < words; offset += 4) {
        unsigned data[4]{};
        SIZE_T copied = 0;
        const unsigned at = address + offset * sizeof(unsigned);
        if (at < address || !Readable(reinterpret_cast<const void*>(at),
                                      sizeof(data)) ||
            !ReadProcessMemory(GetCurrentProcess(),
                               reinterpret_cast<const void*>(at), data,
                               sizeof(data), &copied) || copied != sizeof(data)) {
            LogError("%s 0x%08x: память недоступна", label, at);
            break;
        }
        LogError("%s 0x%08x: %08x %08x %08x %08x", label, at,
                 data[0], data[1], data[2], data[3]);
    }
}


// ------------------------------------------------------------ write watch --
//
// A stray write into the game's .data leaves nothing behind: the fault comes
// later, in whoever reads the field, and the writer is long gone. This turns
// the write itself into the report.
//
// The whole page holding the range goes read-only, so every write to it traps
// -- the ones inside the range are logged, the rest are not. Either way the
// write has to be let through: the page is put back as it was, the trap flag
// is set so the one instruction runs alone, and the single step that follows
// takes the page away again. Two exceptions per write to that page, which is
// why nothing is armed unless nfsmw_decomp.cfg asks for it.

struct WatchRange {
    unsigned low;        // inclusive
    unsigned high;       // inclusive
    unsigned page_low;   // first byte of the first page covering the range
    unsigned page_high;  // last byte of the last one
    DWORD    old;        // protection the pages had before we took it away
};

WatchRange g_watch[4];
unsigned   g_watch_count = 0;
unsigned   g_watch_page = 0x1000;
unsigned   g_watch_hits = 0;

// Every distinct instruction that writes into the range is reported, however
// many writes came before it. Counting the first N instead would hide the one
// write that matters behind the hundreds the game makes on purpose: the
// allocator taking a slot and the destructor giving it back write here all the
// time, and the stray write is the one that comes from somewhere else.
unsigned g_writers[64];
unsigned g_writer_count = 0;

// The single step is what puts the page back. If it never arrives -- and it is
// the one thing here that a host may not honour -- the watch quietly stops
// watching, which must not look like a run where nothing wrote.
unsigned g_steps_begun = 0;
unsigned g_steps_ended = 0;
bool     g_step_warned = false;
unsigned g_steps_given_up = 0;
bool     g_give_up_warned = false;

bool NewWriter(unsigned address) {
    for (unsigned i = 0; i < g_writer_count; ++i) {
        if (g_writers[i] == address) {
            return false;
        }
    }
    if (g_writer_count < sizeof g_writers / sizeof g_writers[0]) {
        g_writers[g_writer_count++] = address;
    }
    return true;
}

// The step that puts a page back belongs to the thread that took it off, and
// the game has more than one. Slots rather than TLS: a handful of threads, no
// runtime to depend on, and nothing to clean up.
struct StepSlot {
    volatile LONG tid;   // 0 when free
    unsigned      page;
    DWORD         old;
    unsigned      target;
    bool          logged;
};
StepSlot g_steps[16];

const WatchRange* WatchCovering(unsigned address) {
    for (unsigned i = 0; i < g_watch_count; ++i) {
        if (address >= g_watch[i].page_low && address <= g_watch[i].page_high) {
            return &g_watch[i];
        }
    }
    return nullptr;
}

unsigned WordAt(unsigned address) {
    const unsigned aligned = address & ~3u;
    if (!Readable(reinterpret_cast<const void*>(aligned), 4)) {
        return 0;
    }
    return *reinterpret_cast<const unsigned*>(aligned);
}

bool Protect(unsigned page, DWORD want, DWORD* had) {
    DWORD previous = 0;
    if (VirtualProtect(reinterpret_cast<void*>(page), g_watch_page, want,
                       &previous) == 0) {
        return false;
    }
    if (had != nullptr) {
        *had = previous;
    }
    return true;
}

// The write is let through and the page taken away again on the step after it.
bool BeginStep(unsigned page, DWORD old, unsigned target, bool logged,
               CONTEXT* context) {
    const LONG tid = static_cast<LONG>(GetCurrentThreadId());
    for (auto& slot : g_steps) {
        if (InterlockedCompareExchange(&slot.tid, tid, 0) != 0) {
            continue;
        }
        slot.page = page;
        slot.old = old;
        slot.target = target;
        slot.logged = logged;
        if (!Protect(page, old, nullptr)) {
            InterlockedExchange(&slot.tid, 0);
            return false;
        }
        context->EFlags |= 0x100u;  // TF
        ++g_steps_begun;
        if (!g_step_warned && g_steps_begun >= 32 && g_steps_ended == 0) {
            g_step_warned = true;
            LogError("сторож: одиночный шаг не возвращается — страницы больше "
                     "не защищены, наблюдение неполное");
        }
        return true;
    }
    // Every slot taken: better to let the write through for good than to leave
    // the thread spinning on a page it cannot write. The page stays writable
    // from here on, so every later write into it is invisible -- which must be
    // said out loud, or a run that saw one write looks like a run where one
    // write happened.
    ++g_steps_given_up;
    if (!g_give_up_warned) {
        g_give_up_warned = true;
        LogError("сторож: свободных слотов шага нет — страница 0x%08x отдана "
                 "насовсем, дальнейшие записи в неё не видны",
                 page);
    }
    Protect(page, old, nullptr);
    return true;
}

bool FinishStep(CONTEXT* context) {
    const LONG tid = static_cast<LONG>(GetCurrentThreadId());
    for (auto& slot : g_steps) {
        if (slot.tid != tid) {
            continue;
        }
        context->EFlags &= ~0x100u;
        ++g_steps_ended;
        if (slot.logged) {
            LogError("      стало 0x%08x", WordAt(slot.target));
        }
        Protect(slot.page, PAGE_READONLY, nullptr);
        InterlockedExchange(&slot.tid, 0);
        return true;
    }
    return false;
}

bool OnWatchException(EXCEPTION_POINTERS* info) {
    if (g_watch_count == 0) {
        return false;
    }
    const EXCEPTION_RECORD* const record = info->ExceptionRecord;

    if (record->ExceptionCode == EXCEPTION_SINGLE_STEP) {
        return FinishStep(info->ContextRecord);
    }
    if (record->ExceptionCode != EXCEPTION_ACCESS_VIOLATION ||
        record->NumberParameters < 2 || record->ExceptionInformation[0] != 1) {
        return false;
    }

    const unsigned target =
        static_cast<unsigned>(record->ExceptionInformation[1]);
    const WatchRange* const watch = WatchCovering(target);
    if (watch == nullptr) {
        return false;
    }

    bool logged = false;
    if (target >= watch->low && target <= watch->high) {
        ++g_watch_hits;
        const unsigned writer =
            reinterpret_cast<unsigned>(record->ExceptionAddress);
        // A new instruction always, and the first forty writes whoever made
        // them -- enough to read the order of events without the log becoming
        // the flood it was meant to catch.
        if (NewWriter(writer) || g_watch_hits <= 40) {
            logged = true;
            LogError("сторож: запись #%u по 0x%08x (было 0x%08x)", g_watch_hits,
                     target, WordAt(target));
            DescribeAddress("      писал", record->ExceptionAddress);
        }
    }

    const unsigned page = target & ~(g_watch_page - 1u);
    return BeginStep(page, watch->old, target, logged, info->ContextRecord);
}

LONG CALLBACK OnException(EXCEPTION_POINTERS* info) {
    // The watch answers first: its faults are ones we made on purpose, and
    // they are not the game dying.
    if (OnWatchException(info)) {
        return EXCEPTION_CONTINUE_EXECUTION;
    }

    const EXCEPTION_RECORD* const record = info->ExceptionRecord;
    const DWORD code = record->ExceptionCode;

    // Only genuine faults. Everything else — C++ throws on their way to a
    // handler, debugger notifications — passes through unremarked.
    const bool fatal = code == EXCEPTION_ACCESS_VIOLATION ||
                       code == EXCEPTION_ILLEGAL_INSTRUCTION ||
                       code == EXCEPTION_PRIV_INSTRUCTION ||
                       code == EXCEPTION_INT_DIVIDE_BY_ZERO ||
                       code == EXCEPTION_STACK_OVERFLOW ||
                       code == EXCEPTION_DATATYPE_MISALIGNMENT;

    // The runtime linked into speed.exe is the *debug* one -- dbgheap.c is in
    // the image, and so are `_CrtIsValidHeapPointer(pUserData)` and
    // `DAMAGE: before %hs block (#%d) at 0x%p.` -- so every free validates the
    // block it is given and reports through a dialog. Nothing faults there:
    // the dialog's Retry button runs the runtime's own `int 3` and Ignore
    // carries on. That leaves heap damage as the one failure the log has
    // nothing to say about, though the stack under the break names the caller
    // that handed the runtime the bad pointer.
    //
    // So the break is logged too. It is not a fault and the game is not dying,
    // hence its own counter: a break must not spend the single report the real
    // faults below are allowed, and there may be several dialogs in a row.
    const bool trap = code == EXCEPTION_BREAKPOINT;
    if (!fatal && !trap) {
        return EXCEPTION_CONTINUE_SEARCH;
    }

    // Once only: a fault inside the reporter would loop forever.
    static bool reported = false;
    static int traps = 0;
    if (trap) {
        if (traps >= 4) {
            return EXCEPTION_CONTINUE_SEARCH;
        }
        ++traps;
    } else {
        if (reported) {
            return EXCEPTION_CONTINUE_SEARCH;
        }
        reported = true;
    }

    LogError("=== %s (0x%08x) ===", FaultName(code),
             static_cast<unsigned>(code));

    if (code == EXCEPTION_ACCESS_VIOLATION && record->NumberParameters >= 2) {
        const char* what = record->ExceptionInformation[0] == 0   ? "чтение"
                           : record->ExceptionInformation[0] == 1 ? "запись"
                                                                  : "исполнение";
        LogError("%s по адресу 0x%08x", what,
                 static_cast<unsigned>(record->ExceptionInformation[1]));
    }

    DescribeAddress("сбой в", record->ExceptionAddress);

    // The casts are not decoration: a CONTEXT register is a DWORD, which is
    // long unsigned here, and %08x is an unsigned. They are the same width, but
    // the compiler is right to say so and vararg promotion would not fix it.
    const CONTEXT* const context = info->ContextRecord;
    LogError("eax=%08x ebx=%08x ecx=%08x edx=%08x",
             static_cast<unsigned>(context->Eax), static_cast<unsigned>(context->Ebx),
             static_cast<unsigned>(context->Ecx), static_cast<unsigned>(context->Edx));
    LogError("esi=%08x edi=%08x ebp=%08x esp=%08x",
             static_cast<unsigned>(context->Esi), static_cast<unsigned>(context->Edi),
             static_cast<unsigned>(context->Ebp), static_cast<unsigned>(context->Esp));

    DumpFaultMemory("код", static_cast<unsigned>(context->Eip), 8);
    DumpFaultMemory("сырой стек", static_cast<unsigned>(context->Esp), 128);
    DumpFaultMemory("ecx", static_cast<unsigned>(context->Ecx), 8);
    DumpFaultMemory("esi", static_cast<unsigned>(context->Esi), 8);
    DumpFaultMemory("edi", static_cast<unsigned>(context->Edi), 8);
    DumpFaultMemory("ebp", static_cast<unsigned>(context->Ebp), 8);
    WalkFrames(reinterpret_cast<const void*>(context->Ebp),
               reinterpret_cast<const void*>(context->Eip));
    ScanStack(reinterpret_cast<const void*>(context->Esp));

    // What the watched words hold at the moment of the fault. A register that
    // no longer matches the cell it was loaded from says the value was spoiled
    // on its way, not in memory, and that is a different search: the writes
    // above answer only for memory.
    for (unsigned i = 0; i < g_watch_count; ++i) {
        LogError("сторож 0x%08x-0x%08x: сейчас 0x%08x", g_watch[i].low,
                 g_watch[i].high, WordAt(g_watch[i].low));
    }
    if (g_watch_count != 0) {
        LogError("сторож: записей в окно %u, шагов начато %u, кончено %u, "
                 "страниц отдано %u",
                 g_watch_hits, g_steps_begun, g_steps_ended,
                 g_steps_given_up);
    }

    // Not handled here: the game gets the fault it would have got anyway.
    return EXCEPTION_CONTINUE_SEARCH;
}

}  // namespace

void InstallCrashHandler() {
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCSTR>(&InstallCrashHandler), &g_self);

    // First in the chain, so the report is written before anything else can
    // swallow the fault.
    if (AddVectoredExceptionHandler(1, &OnException) == nullptr) {
        LogWarn("не удалось поставить обработчик исключений");
    }
}

void ArmWatches() {
    SYSTEM_INFO system;
    GetSystemInfo(&system);
    if (system.dwPageSize != 0) {
        g_watch_page = system.dwPageSize;
    }

    const unsigned wanted = WatchCount();
    for (unsigned i = 0; i < wanted && g_watch_count < 4; ++i) {
        unsigned low = 0;
        unsigned high = 0;
        if (!WatchRangeAt(i, &low, &high)) {
            continue;
        }

        WatchRange range{};
        range.low = low;
        range.high = high;
        range.page_low = low & ~(g_watch_page - 1u);
        range.page_high =
            (high & ~(g_watch_page - 1u)) + g_watch_page - 1u;

        bool armed = true;
        DWORD old = 0;
        for (unsigned page = range.page_low; page < range.page_high;
             page += g_watch_page) {
            DWORD had = 0;
            if (!Protect(page, PAGE_READONLY, &had)) {
                armed = false;
                break;
            }
            old = had;
        }
        if (!armed) {
            LogWarn("сторож 0x%08x-0x%08x: страницу не защитить, не armed",
                    low, high);
            continue;
        }
        range.old = old;
        g_watch[g_watch_count++] = range;
        LogWarn("сторож: 0x%08x-0x%08x под наблюдением, страницы "
                "0x%08x-0x%08x были 0x%x — игра будет медленнее",
                low, high, range.page_low, range.page_high,
                static_cast<unsigned>(old));
    }
}


// Shared with the watchdog: a thread standing still is described exactly
// like a thread that faulted, and there is no second copy of either.
// Where an address lives. Ours, the game's, or somewhere else entirely — that
// alone usually says whether a replacement is at fault.
void DescribeAddress(const char* label, const void* address) {
    HMODULE module = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                               GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           static_cast<LPCSTR>(address), &module) == 0) {
        LogError("%s 0x%08x — вне какого-либо модуля", label,
                 reinterpret_cast<unsigned>(address));
        return;
    }

    char path[MAX_PATH] = {0};
    GetModuleFileNameA(module, path, sizeof(path));
    const char* name = path;
    for (const char* p = path; *p != '\0'; ++p) {
        if (*p == '\\' || *p == '/') {
            name = p + 1;
        }
    }

    const unsigned offset = reinterpret_cast<unsigned>(address) -
                            reinterpret_cast<unsigned>(module);
    if (module == g_self) {
        LogError("%s 0x%08x — наш код, %s + 0x%x", label,
                 reinterpret_cast<unsigned>(address), name, offset);
    } else {
        LogError("%s 0x%08x — %s (база 0x%08x, смещение 0x%x)", label,
                 reinterpret_cast<unsigned>(address), name,
                 reinterpret_cast<unsigned>(module), offset);
    }
}

// No debug information anywhere, so the stack is scanned rather than walked:
// anything on it that points into a loaded module is reported as a possible
// return address. False positives are expected — stale slots look the same as
// live ones — but the real chain is in there, in order.
void WalkFrames(const void* frame_pointer, const void* instruction) {
    LogError("кадры (по цепочке ebp, изнутри наружу):");
    DescribeAddress("   ", instruction);

    const auto* frame = static_cast<const unsigned* const*>(frame_pointer);
    for (unsigned depth = 0; depth < 16; ++depth) {
        if (!Readable(frame, sizeof(unsigned) * 2)) {
            break;
        }
        const auto* const next =
            reinterpret_cast<const unsigned* const*>(frame[0]);
        const void* const back = reinterpret_cast<const void*>(frame[1]);
        if (!Executable(back)) {
            break;
        }
        DescribeAddress("   ", back);
        // The chain must climb: a frame pointer that stays put or walks back
        // down is a register holding something else, and following it further
        // prints numbers that look like a stack and are not one.
        if (next <= frame) {
            break;
        }
        frame = next;
    }
}

void ScanStack(const void* stack_pointer) {
    const auto* slot = static_cast<const unsigned*>(stack_pointer);
    LogError("стек (кандидаты в адреса возврата, сверху вниз):");

    unsigned printed = 0;
    for (unsigned i = 0; i < 256 && printed < 12; ++i) {
        if (!Readable(slot + i, sizeof(unsigned))) {
            break;
        }
        const unsigned value = slot[i];
        if (!Executable(reinterpret_cast<const void*>(value))) {
            continue;
        }
        HMODULE module = nullptr;
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                   GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               reinterpret_cast<LPCSTR>(value), &module) == 0) {
            continue;
        }
        DescribeAddress("   ", reinterpret_cast<const void*>(value));
        ++printed;
    }
}

}  // namespace nfs
