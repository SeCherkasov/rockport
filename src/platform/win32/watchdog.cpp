#include "platform/win32/watchdog.h"

#include <windows.h>
#include <tlhelp32.h>

#include <cstdio>

#include "core/config.h"
#include "core/hook.h"
#include "core/log.h"
#include "platform/win32/crash.h"

namespace nfs {
namespace {

// How often the main thread is sampled. Suspending a thread costs a context
// switch, so this is not free, but once a second against a game that draws
// sixty frames in that time is noise.
const unsigned kProbeMs = 1000;

// A line every half minute. Its only job is to be the last line in the log
// when the game dies without saying anything: the timestamp it carries is then
// the whole of what is known about when that happened.
const unsigned kHeartbeatSeconds = 30;

// Standing still for this long is a hang -- when the instruction is ours or
// the game's. Sitting in a system module is a wait, and a level load waits for
// its file, so that one is given far longer before it is called a hang.
const unsigned kStallOwnCode = 10;
const unsigned kStallElsewhere = 45;

// The queue is asked less often than the thread is sampled: an unanswered ask
// costs the full timeout, and two in a row are needed before anything is said.
const unsigned kWindowSeconds = 5;
const unsigned kWindowTimeoutMs = 2000;
const unsigned kWindowStrikes = 2;

// eip moving inside one instruction's worth of bytes is not movement: a thread
// spinning on `jmp $` reports two or three different addresses.
const unsigned kSameSpot = 64;

// Where a module begins and ends. Held as plain numbers on purpose: asking
// GetModuleHandleEx which module an address belongs to takes the loader's
// lock, and the probe below runs every second for the whole of a session --
// contending for that lock against the game's own LoadLibrary once a second,
// for the whole run, to learn something that does not change.
struct Span {
    unsigned low;
    unsigned high;
};

HANDLE g_main = nullptr;
DWORD  g_main_id = 0;
DWORD  g_started = 0;
HWND   g_window = nullptr;
Span   g_game = {0, 0};
Span   g_self = {0, 0};

Span SpanOf(HMODULE module) {
    Span span = {0, 0};
    if (module == nullptr) {
        return span;
    }
    const auto* base = reinterpret_cast<const unsigned char*>(module);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) {
        return span;
    }
    const auto* nt =
        reinterpret_cast<const IMAGE_NT_HEADERS32*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) {
        return span;
    }
    span.low = reinterpret_cast<unsigned>(base);
    span.high = span.low + nt->OptionalHeader.SizeOfImage;
    return span;
}

unsigned ElapsedSeconds() {
    return (GetTickCount() - g_started) / 1000;
}

// Suspend, read, resume -- and resume before a single line is written. Both
// the log and GetModuleHandleEx take locks of their own, the latter the
// loader's, and a thread held suspended inside either would deadlock the
// reporter against the very thing it is reporting.
bool SampleThread(HANDLE thread, CONTEXT* context, unsigned long long* cpu) {
    context->ContextFlags = CONTEXT_FULL;
    if (SuspendThread(thread) == static_cast<DWORD>(-1)) {
        return false;
    }
    const BOOL got = GetThreadContext(thread, context);
    FILETIME created, exited, kernel, user;
    const BOOL timed =
        GetThreadTimes(thread, &created, &exited, &kernel, &user);
    ResumeThread(thread);

    if (cpu != nullptr) {
        *cpu = 0;
        if (timed != 0) {
            const unsigned long long k =
                (static_cast<unsigned long long>(kernel.dwHighDateTime) << 32) |
                kernel.dwLowDateTime;
            const unsigned long long u =
                (static_cast<unsigned long long>(user.dwHighDateTime) << 32) |
                user.dwLowDateTime;
            *cpu = k + u;
        }
    }
    return got != 0;
}

// Ours, the game's, or a system module. Only the first two are code that runs
// because we asked it to; the rest is somebody else's wait.
bool InOurOrGameCode(unsigned eip) {
    return (eip >= g_game.low && eip < g_game.high) ||
           (eip >= g_self.low && eip < g_self.high);
}

BOOL CALLBACK KeepFirstWindow(HWND window, LPARAM out) {
    DWORD owner = 0;
    GetWindowThreadProcessId(window, &owner);
    if (owner != GetCurrentProcessId() || IsWindowVisible(window) == 0 ||
        GetWindow(window, GW_OWNER) != nullptr) {
        return TRUE;
    }
    *reinterpret_cast<HWND*>(out) = window;
    return FALSE;
}

// The window is looked for rather than assumed, and the thread that owns it is
// believed over the one that loaded us. The ASI loader runs inside the startup
// thread, which is the main one in this game -- but that is a fact about this
// loader, not a rule, and the window says who really pumps the queue.
void FindGameWindow() {
    EnumWindows(&KeepFirstWindow, reinterpret_cast<LPARAM>(&g_window));
    if (g_window == nullptr) {
        return;
    }
    DWORD ignored = 0;
    const DWORD owner = GetWindowThreadProcessId(g_window, &ignored);
    if (owner == 0 || owner == g_main_id) {
        LogInfo("сторож: окно 0x%08x, его поток %u -- тот же, за которым следим",
                reinterpret_cast<unsigned>(g_window), static_cast<unsigned>(owner));
        return;
    }
    const HANDLE thread = OpenThread(
        THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, owner);
    if (thread == nullptr) {
        LogWarn("сторож: окном владеет поток %u, но открыть его не вышло",
                static_cast<unsigned>(owner));
        return;
    }
    LogInfo("сторож: окном владеет поток %u, а не %u -- слежу за ним",
            static_cast<unsigned>(owner), static_cast<unsigned>(g_main_id));
    CloseHandle(g_main);
    g_main = thread;
    g_main_id = owner;
}

// True while the queue is being pumped. A window that has gone away answers
// false too, so the caller tells the two apart by the error.
bool WindowAnswers() {
    DWORD_PTR ignored = 0;
    if (SendMessageTimeoutA(g_window, WM_NULL, 0, 0, SMTO_ABORTIFHUNG,
                            kWindowTimeoutMs, &ignored) != 0) {
        return true;
    }
    if (GetLastError() != ERROR_TIMEOUT) {
        // Destroyed, most likely: the game is on its way out. Not a hang, and
        // the next sweep looks for a window again.
        g_window = nullptr;
        return true;
    }
    return false;
}

// Where every other thread of the process stands. At a deadlock the thread
// that is stuck is rarely the one holding what it waits for, so a hang report
// that names only the main thread names the victim and not the cause.
void ReportOtherThreads() {
    const HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return;
    }
    THREADENTRY32 entry;
    entry.dwSize = sizeof(entry);
    if (Thread32First(snapshot, &entry) != 0) {
        unsigned printed = 0;
        do {
            if (entry.th32OwnerProcessID != GetCurrentProcessId() ||
                entry.th32ThreadID == g_main_id ||
                entry.th32ThreadID == GetCurrentThreadId() || printed >= 16) {
                continue;
            }
            const HANDLE other = OpenThread(
                THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE,
                entry.th32ThreadID);
            if (other == nullptr) {
                continue;
            }
            CONTEXT context;
            if (SampleThread(other, &context, nullptr)) {
                char label[64];
                snprintf(label, sizeof(label), "   поток %u в",
                         static_cast<unsigned>(entry.th32ThreadID));
                DescribeAddress(label, reinterpret_cast<const void*>(context.Eip));
                ++printed;
            }
            CloseHandle(other);
        } while (Thread32Next(snapshot, &entry) != 0);
    }
    CloseHandle(snapshot);
}

// Four quick samples a quarter of a second apart, taken after the stall is
// already declared. The probe that runs every second cannot tell a thread
// waiting on something from a thread spinning in a loop -- both keep the same
// esp and burn no measurable time -- but over a quarter of a second a spin
// lands on a different instruction every time while a wait does not move at
// all. The samples are collected first and printed afterwards, for the same
// reason SampleThread resumes before it logs.
void ProbeMotion() {
    const unsigned kShots = 4;
    unsigned eip[kShots];
    unsigned esp[kShots];
    unsigned taken = 0;
    for (unsigned i = 0; i < kShots; ++i) {
        CONTEXT shot;
        if (!SampleThread(g_main, &shot, nullptr)) {
            break;
        }
        eip[taken] = static_cast<unsigned>(shot.Eip);
        esp[taken] = static_cast<unsigned>(shot.Esp);
        ++taken;
        Sleep(250);
    }
    if (taken == 0) {
        return;
    }

    bool moved = false;
    for (unsigned i = 1; i < taken; ++i) {
        if (eip[i] != eip[0] || esp[i] != esp[0]) {
            moved = true;
        }
    }
    LogError("проб за секунду: %u, %s", taken,
             moved ? "адрес меняется — поток крутится, а не ждёт"
                   : "адрес не меняется — поток чего-то ждёт");
    for (unsigned i = 0; i < taken; ++i) {
        LogError("    #%u eip=%08x esp=%08x", i, eip[i], esp[i]);
    }
}

void ReportStall(const char* what, const CONTEXT& context, unsigned seconds) {
    LogError("=== %s, уже %u c (прожито %u:%02u) ===", what, seconds,
             ElapsedSeconds() / 60, ElapsedSeconds() % 60);
    LogError("eax=%08x ebx=%08x ecx=%08x edx=%08x",
             static_cast<unsigned>(context.Eax), static_cast<unsigned>(context.Ebx),
             static_cast<unsigned>(context.Ecx), static_cast<unsigned>(context.Edx));
    LogError("esi=%08x edi=%08x ebp=%08x esp=%08x",
             static_cast<unsigned>(context.Esi), static_cast<unsigned>(context.Edi),
             static_cast<unsigned>(context.Ebp), static_cast<unsigned>(context.Esp));
    DescribeAddress("стои́т в", reinterpret_cast<const void*>(context.Eip));
    ProbeMotion();
    WalkFrames(reinterpret_cast<const void*>(context.Ebp),
               reinterpret_cast<const void*>(context.Eip));
    ScanStack(reinterpret_cast<const void*>(context.Esp));
    ReportOtherThreads();
}

DWORD WINAPI WatchdogThread(LPVOID) {
    unsigned prev_eip = 0;
    unsigned prev_esp = 0;
    unsigned long long prev_cpu = 0;
    DWORD moved_at = GetTickCount();  // when the thread was last seen working
    DWORD next_window = GetTickCount() + kWindowSeconds * 1000;
    DWORD next_beat = GetTickCount() + kHeartbeatSeconds * 1000;
    unsigned strikes = 0;
    unsigned told_at = 0;   // seconds of the stall already reported
    bool queue_alive = false;  // the window answered the last time it was asked
    bool told_queue = false;
    bool told_lost = false;

    for (;;) {
        Sleep(kProbeMs);

        CONTEXT context;
        unsigned long long cpu = 0;
        if (!SampleThread(g_main, &context, &cpu)) {
            if (!told_lost) {
                LogWarn("сторож: контекст потока %u не читается, слежение "
                        "за ним прекращено", static_cast<unsigned>(g_main_id));
                told_lost = true;
            }
            continue;
        }

        const DWORD now = GetTickCount();
        const unsigned eip = static_cast<unsigned>(context.Eip);
        const unsigned esp = static_cast<unsigned>(context.Esp);
        const unsigned drift = eip > prev_eip ? eip - prev_eip : prev_eip - eip;

        // A main loop that enters its wait from the same place every frame
        // shows the same eip and the same esp at every probe -- the stack is
        // where it always is at that instruction. The time the thread actually
        // ran was meant to settle it and does not: a loop that sleeps out its
        // frame spends less than one scheduling quantum a second, and the
        // counter has a quantum's worth of resolution, so it reads the same
        // twice running. Measured, not assumed -- a test window doing nothing
        // but pumping its queue was declared stalled for thirteen seconds.
        //
        // So all three together are taken as suspicion and nothing more. What
        // decides is the question below: a window that still answers belongs
        // to a thread that is alive, whatever these three say about it.
        const bool moved = cpu != prev_cpu || esp != prev_esp || drift > kSameSpot;

        if (moved) {
            const unsigned stalled = (now - moved_at) / 1000;
            // Only a stall that was reported is worth reporting the end of.
            // Suspicion that never became a hang is the ordinary state of a
            // thread waiting out its frame, and a line for every one of those
            // would bury the run in noise.
            if (told_at != 0) {
                LogWarn("поток %u пошёл дальше, простояв %u c в 0x%08x",
                        static_cast<unsigned>(g_main_id), stalled, prev_eip);
            }
            moved_at = now;
            told_at = 0;
        } else {
            const unsigned stalled = (now - moved_at) / 1000;
            const unsigned threshold =
                InOurOrGameCode(eip) ? kStallOwnCode : kStallElsewhere;
            if (told_at == 0 && stalled >= threshold && !queue_alive) {
                ReportStall("поток стои́т на месте", context, stalled);
                told_at = stalled;
            } else if (told_at != 0 && stalled >= told_at + 60) {
                LogError("всё ещё стои́т в 0x%08x, уже %u c", eip, stalled);
                told_at = stalled;
            }
        }
        prev_eip = eip;
        prev_esp = esp;
        prev_cpu = cpu;

        if (now - next_window < 0x80000000u) {
            next_window = now + kWindowSeconds * 1000;
            if (g_window == nullptr) {
                FindGameWindow();
            } else if (WindowAnswers()) {
                if (strikes >= kWindowStrikes) {
                    LogWarn("окно снова отвечает, молчало около %u c",
                            strikes * kWindowSeconds);
                }
                strikes = 0;
                told_queue = false;
                queue_alive = true;
            } else {
                ++strikes;
                queue_alive = false;
                if (strikes >= kWindowStrikes && !told_queue) {
                    // Caught here and nowhere above: a thread going round a
                    // loop for ever spends time, moves eip and moves esp the
                    // whole while, so every test above says it is working.
                    ReportStall("окно не качает очередь", context,
                                strikes * kWindowSeconds);
                    told_queue = true;
                }
            }
        }

        if (now - next_beat < 0x80000000u) {
            next_beat = now + kHeartbeatSeconds * 1000;
            const unsigned lived = ElapsedSeconds();
            LogInfo("пульс: %u:%02u, поток %u в 0x%08x, очередь %s", lived / 60,
                    lived % 60, static_cast<unsigned>(g_main_id), eip,
                    g_window == nullptr ? "окна нет"
                                        : (strikes == 0 ? "отвечает" : "молчит"));
        }
    }
}

// ---------------------------------------------------------------------------
// The sampler.
//
// A different question from the watchdog's, asked of the same thread with the
// same instrument: not "is it moving" but "where is it". A drop in frame rate
// does not bisect — every intermediate set of replacements runs somewhere in
// between, so the answer is a matter of opinion — but a few thousand samples
// of eip say which of our replacements the time goes into, in one run.
// ---------------------------------------------------------------------------

// The histogram. Open addressing, power of two, never grown: a run that
// overflows it loses samples rather than its accounting, and the report says
// how many were lost.
const unsigned kSlots = 1u << 14;

struct Spot {
    unsigned eip;
    unsigned hits;
};

Spot     g_spots[kSlots];
unsigned g_taken = 0;
unsigned g_lost = 0;
unsigned g_profile_ms = 0;

void Record(unsigned eip) {
    unsigned slot = (eip * 2654435761u) % kSlots;
    for (unsigned step = 0; step < 64; ++step) {
        if (g_spots[slot].hits == 0) {
            g_spots[slot].eip = eip;
            g_spots[slot].hits = 1;
            return;
        }
        if (g_spots[slot].eip == eip) {
            ++g_spots[slot].hits;
            return;
        }
        slot = (slot + 1) % kSlots;
    }
    ++g_lost;
}

// Where the whole thing stands, before any name: a sample outside both our
// module and the game is somebody else's wait, and if most samples land there
// the frame time is not ours to explain.
struct Tally {
    unsigned ours;
    unsigned game;
    unsigned other;
};

Tally Count() {
    Tally tally = {0, 0, 0};
    for (unsigned slot = 0; slot < kSlots; ++slot) {
        const unsigned hits = g_spots[slot].hits;
        if (hits == 0) {
            continue;
        }
        const unsigned eip = g_spots[slot].eip;
        if (eip >= g_self.low && eip < g_self.high) {
            tally.ours += hits;
        } else if (eip >= g_game.low && eip < g_game.high) {
            tally.game += hits;
        } else {
            tally.other += hits;
        }
    }
    return tally;
}

// Roll the per-address histogram up to one line per replacement. Done here and
// not per sample because naming an address walks the whole hook list, and the
// list is 38 774 long: paying that once per distinct address at the end is
// cheap, paying it on every sample would be the measurement.
const unsigned kLines = 24;

struct Hot {
    Address     original;
    const char* name;
    unsigned    hits;
    bool        ours;
};

Hot      g_hot[kLines];
unsigned g_hot_count = 0;

void Credit(Address original, const char* name, unsigned hits, bool ours) {
    for (unsigned index = 0; index < g_hot_count; ++index) {
        if (g_hot[index].original == original && g_hot[index].ours == ours) {
            g_hot[index].hits += hits;
            return;
        }
    }
    // Keep the top few by displacing the smallest. The tail is not interesting:
    // what is being looked for is one replacement eating the frame, not the
    // shape of the whole distribution.
    if (g_hot_count < kLines) {
        g_hot[g_hot_count].original = original;
        g_hot[g_hot_count].name = name;
        g_hot[g_hot_count].hits = hits;
        g_hot[g_hot_count].ours = ours;
        ++g_hot_count;
        return;
    }
    unsigned weakest = 0;
    for (unsigned index = 1; index < kLines; ++index) {
        if (g_hot[index].hits < g_hot[weakest].hits) {
            weakest = index;
        }
    }
    if (g_hot[weakest].hits < hits) {
        g_hot[weakest].original = original;
        g_hot[weakest].name = name;
        g_hot[weakest].hits = hits;
        g_hot[weakest].ours = ours;
    }
}

void Report() {
    if (g_taken == 0) {
        LogWarn("замер: ни одного отсчёта");
        return;
    }
    const Tally tally = Count();
    LogInfo("замер: отсчётов %u (шаг %u мс). В нашем коде %u (%u%%), "
            "в коде игры %u (%u%%), в чужом %u (%u%%)",
            g_taken, g_profile_ms,
            tally.ours, tally.ours * 100 / g_taken,
            tally.game, tally.game * 100 / g_taken,
            tally.other, tally.other * 100 / g_taken);
    if (g_lost != 0) {
        LogWarn("замер: не влезло в таблицу отсчётов: %u", g_lost);
    }

    g_hot_count = 0;
    for (unsigned slot = 0; slot < kSlots; ++slot) {
        const unsigned hits = g_spots[slot].hits;
        if (hits == 0) {
            continue;
        }
        const unsigned eip = g_spots[slot].eip;
        Address     original = 0;
        const char* name = nullptr;
        if (eip >= g_self.low && eip < g_self.high) {
            if (OwnerOfOurCode(reinterpret_cast<const void*>(eip), &original,
                               &name)) {
                Credit(original, name, hits, true);
            }
        } else if (eip >= g_game.low && eip < g_game.high) {
            if (OwnerOfGameCode(eip, &original, &name)) {
                Credit(original, name, hits, false);
            }
        }
    }

    LogInfo("замер: где стои́т главный поток, по убыванию");
    for (unsigned printed = 0; printed < g_hot_count; ++printed) {
        unsigned best = 0;
        bool     any = false;
        for (unsigned index = 0; index < g_hot_count; ++index) {
            if (g_hot[index].hits != 0 &&
                (!any || g_hot[index].hits > g_hot[best].hits)) {
                best = index;
                any = true;
            }
        }
        if (!any) {
            break;
        }
        LogInfo("  %5u (%2u%%)  0x%08x  %s  %s", g_hot[best].hits,
                g_hot[best].hits * 100 / g_taken, g_hot[best].original,
                g_hot[best].ours ? "наш код " : "оригинал",
                g_hot[best].name);
        g_hot[best].hits = 0;
    }
}

// Reported on the way as well as at the end: a run that is killed outright
// never reaches DllMain, and a measurement that only existed at exit would be
// lost exactly in the runs worth measuring.
const unsigned kReportSeconds = 60;

DWORD WINAPI ProfilerThread(LPVOID) {
    unsigned next = kReportSeconds;
    for (;;) {
        Sleep(g_profile_ms);
        CONTEXT context;
        if (!SampleThread(g_main, &context, nullptr)) {
            continue;
        }
        Record(context.Eip);
        ++g_taken;

        if (ElapsedSeconds() >= next) {
            next += kReportSeconds;
            Report();
        }
    }
}

}  // namespace

void StartWatchdog() {
    g_started = GetTickCount();
    g_game = SpanOf(GetModuleHandleA(nullptr));
    HMODULE self = nullptr;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCSTR>(&StartWatchdog), &self);
    g_self = SpanOf(self);

    g_main_id = GetCurrentThreadId();
    if (DuplicateHandle(GetCurrentProcess(), GetCurrentThread(),
                        GetCurrentProcess(), &g_main,
                        THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT |
                            THREAD_QUERY_INFORMATION,
                        FALSE, 0) == 0) {
        LogWarn("сторож не поставлен: не вышло взять ссылку на свой поток");
        return;
    }

    const HANDLE thread =
        CreateThread(nullptr, 0, &WatchdogThread, nullptr, 0, nullptr);
    if (thread == nullptr) {
        LogWarn("сторож не поставлен: поток не создался");
        CloseHandle(g_main);
        g_main = nullptr;
        return;
    }
    CloseHandle(thread);
    LogInfo("сторож: слежу за потоком %u, порог застоя %u c в своём коде и "
            "%u c в чужом, пульс раз в %u c",
            static_cast<unsigned>(g_main_id), kStallOwnCode, kStallElsewhere,
            kHeartbeatSeconds);
}

void StartProfiler() {
    g_profile_ms = ProfileIntervalMs();
    if (g_profile_ms == 0 || g_main == nullptr) {
        return;
    }
    const HANDLE thread =
        CreateThread(nullptr, 0, &ProfilerThread, nullptr, 0, nullptr);
    if (thread == nullptr) {
        LogWarn("замер не начат: поток не создался");
        g_profile_ms = 0;
        return;
    }
    CloseHandle(thread);
    LogWarn("замер включён: снимаю, где стои́т поток %u, раз в %u мс. "
            "Это не бесплатно — убрать строку profile из " NFS_CONFIG_NAME
            ", когда виновник назван",
            static_cast<unsigned>(g_main_id), g_profile_ms);
}

void LogProcessExit() {
    if (g_started == 0) {
        return;
    }
    if (g_profile_ms != 0) {
        Report();
    }
    const unsigned lived = ElapsedSeconds();
    // Not written when the process is killed outright, and that is the whole
    // value of the line: a log that ends without it ended some other way.
    LogInfo("процесс завершается штатно, прожито %u:%02u", lived / 60,
            lived % 60);
}

}  // namespace nfs
