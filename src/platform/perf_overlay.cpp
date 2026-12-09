#include "platform/perf_overlay.h"
#include "core/config.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <cstdio>
#include <cstring>
#include <string>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#else
#include <dlfcn.h>
#include <pthread.h>
#include <unistd.h>
#endif

namespace nfs::platform::perf {
namespace {
using Clock = std::chrono::steady_clock;
constexpr double MiB = 1048576.0;
struct ProcessMemory {
    std::uint64_t rss = 0, privateBytes = 0, virtualBytes = 0;
    bool residentKnown = false, privateKnown = false, virtualKnown = false;
};
ProcessMemory ReadProcess() {
    ProcessMemory result;
#ifdef _WIN32
    // Resolve dynamically: no SDK/runtime import dependency on newer PSAPI APIs.
    using Query = BOOL(WINAPI*)(HANDLE, PPROCESS_MEMORY_COUNTERS, DWORD);
    static auto query = reinterpret_cast<Query>(GetProcAddress(GetModuleHandleA("kernel32.dll"), "K32GetProcessMemoryInfo"));
    PROCESS_MEMORY_COUNTERS_EX counters{};
    counters.cb = sizeof(counters);
    if (query && query(GetCurrentProcess(), reinterpret_cast<PPROCESS_MEMORY_COUNTERS>(&counters), sizeof(counters))) {
        result.rss = counters.WorkingSetSize;
        result.privateBytes = counters.PrivateUsage;
        result.residentKnown = result.privateKnown = true;
    }
    // Total reserved/committed address space, excluding free regions.
    MEMORY_BASIC_INFORMATION region{};
    std::uintptr_t cursor = 0;
    while (VirtualQuery(reinterpret_cast<void*>(cursor), &region, sizeof(region))) {
        if (region.State != MEM_FREE) result.virtualBytes += region.RegionSize;
        const auto next = reinterpret_cast<std::uintptr_t>(region.BaseAddress) + region.RegionSize;
        if (next <= cursor) break;
        cursor = next;
    }
    result.virtualKnown = true;
#else
    if (FILE* file = std::fopen("/proc/self/statm", "r")) {
        unsigned long long size = 0, resident = 0;
        if (std::fscanf(file, "%llu %llu", &size, &resident) == 2) {
            const long page = sysconf(_SC_PAGESIZE);
            if (page > 0) {
                result.virtualBytes = size * page;
                result.rss = resident * page;
                result.residentKnown = result.virtualKnown = true;
            }
        }
        std::fclose(file);
    }
    if (FILE* file = std::fopen("/proc/self/smaps_rollup", "r")) {
        char line[256];
        while (std::fgets(line, sizeof(line), file)) {
            unsigned long long kb;
            if (std::sscanf(line, "Private_Clean: %llu kB", &kb) == 1 ||
                std::sscanf(line, "Private_Dirty: %llu kB", &kb) == 1 ||
                std::sscanf(line, "Private_Hugetlb: %llu kB", &kb) == 1) {
                result.privateBytes += kb * 1024;
                result.privateKnown = true;
            }
        }
        std::fclose(file);
    }
#endif
    return result;
}

// The panel owns this sampler. It sleeps between refresh requests and never
// holds its mutex while the OS walks process memory.
class ProcessMemorySampler {
public:
    ProcessMemorySampler() {
#ifdef _WIN32
        thread_ = CreateThread(nullptr, stackBytes, Run, this,
                               STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
#else
        pthread_attr_t attributes;
        if (pthread_attr_init(&attributes) != 0) return;
        if (pthread_attr_setstacksize(&attributes, stackBytes) == 0)
            started_ = pthread_create(&thread_, &attributes, Run, this) == 0;
        pthread_attr_destroy(&attributes);
#endif
    }
    ~ProcessMemorySampler() {
        if (!Started()) return;
        {
            std::lock_guard lock(mutex_);
            stopping_ = true;
        }
        wake_.notify_one();
#ifdef _WIN32
        WaitForSingleObject(thread_, INFINITE);
        CloseHandle(thread_);
#else
        pthread_join(thread_, nullptr);
#endif
    }

    // Populate the first visible panel immediately. Later refreshes keep
    // drawing the previous RAM counters until a complete sample is available.
    bool Sample(Clock::time_point now, bool first, ProcessMemory& result) {
        if (first || !Started()) {
            result = ReadProcess();
            return true;
        }
        std::unique_lock lock(mutex_);
        if (state_ == State::Ready) {
            state_ = State::Idle;
            if (now - collected_ < std::chrono::seconds(1)) {
                result = latest_;
                return true;
            }
        }
        if (state_ == State::Idle) {
            state_ = State::Requested;
            lock.unlock();
            wake_.notify_one();
        }
        return false;
    }

private:
    static constexpr unsigned stackBytes = 256 * 1024;
    enum class State { Idle, Requested, Ready };
    std::mutex mutex_;
    std::condition_variable wake_;
    State state_ = State::Idle;
    bool stopping_ = false;
    ProcessMemory latest_;
    Clock::time_point collected_{};

    void Collect() {
        std::unique_lock lock(mutex_);
        for (;;) {
            wake_.wait(lock, [this] { return stopping_ || state_ == State::Requested; });
            if (stopping_) return;
            lock.unlock();
            const auto sample = ReadProcess();
            const auto collected = Clock::now();
            lock.lock();
            latest_ = sample;
            collected_ = collected;
            state_ = State::Ready;
        }
    }
#ifdef _WIN32
    HANDLE thread_ = nullptr;
    bool Started() const { return thread_ != nullptr; }
    static DWORD WINAPI Run(void* data) {
        static_cast<ProcessMemorySampler*>(data)->Collect();
        return 0;
    }
#else
    pthread_t thread_{};
    bool started_ = false;
    bool Started() const { return started_; }
    static void* Run(void* data) {
        pthread_setname_np(pthread_self(), "rockport-stats");
        static_cast<ProcessMemorySampler*>(data)->Collect();
        return nullptr;
    }
#endif
};

// Optional NVML ABI, loaded locally; no vendor SDK is required to build or run.
// These counters describe NVIDIA adapter 0, not the game's process or rendering device.
struct Nvidia {
    struct Utilization { unsigned gpu, memory; };
    struct Memory { unsigned long long total, free, used; };
    using Init = int(*)();
    using Handle = int(*)(unsigned, void**);
    using GetUtil = int(*)(void*, Utilization*);
    using GetMemory = int(*)(void*, Memory*);
    using Shutdown = int(*)();
#ifdef _WIN32
    HMODULE library = nullptr;
    void* Symbol(const char* name) { return reinterpret_cast<void*>(GetProcAddress(library, name)); }
#else
    void* library = nullptr;
    void* Symbol(const char* name) { return dlsym(library, name); }
#endif
    void* device = nullptr;
    GetUtil utilization = nullptr;
    GetMemory memory = nullptr;
    Shutdown shutdown = nullptr;
    bool initialized = false;
    Nvidia() {
#ifdef _WIN32
        library = LoadLibraryA("nvml.dll");
#else
        library = dlopen("libnvidia-ml.so.1", RTLD_NOW | RTLD_LOCAL);
#endif
        if (!library) return;
        auto init = reinterpret_cast<Init>(Symbol("nvmlInit_v2"));
        auto handle = reinterpret_cast<Handle>(Symbol("nvmlDeviceGetHandleByIndex_v2"));
        utilization = reinterpret_cast<GetUtil>(Symbol("nvmlDeviceGetUtilizationRates"));
        memory = reinterpret_cast<GetMemory>(Symbol("nvmlDeviceGetMemoryInfo"));
        shutdown = reinterpret_cast<Shutdown>(Symbol("nvmlShutdown"));
        if (!init || !handle || !shutdown || init() != 0) return;
        initialized = true;
        if (handle(0, &device) != 0) device = nullptr;
    }
    ~Nvidia() {
        if (initialized) shutdown();
#ifdef _WIN32
        if (library) FreeLibrary(library);
#else
        if (library) dlclose(library);
#endif
    }
};

// Five columns, seven rows, MSB is the top pixel. Only the panel's ASCII alphabet.
std::array<unsigned char, 5> Glyph(char c) {
    switch (c) {
#define G(c,a,b,d,e,f) case c: return {a,b,d,e,f}
    G('0',0x3e,0x51,0x49,0x45,0x3e); G('1',0,0x42,0x7f,0x40,0);
    G('2',0x42,0x61,0x51,0x49,0x46); G('3',0x21,0x41,0x45,0x4b,0x31);
    G('4',0x18,0x14,0x12,0x7f,0x10); G('5',0x27,0x45,0x45,0x45,0x39);
    G('6',0x3c,0x4a,0x49,0x49,0x30); G('7',1,0x71,9,5,3);
    G('8',0x36,0x49,0x49,0x49,0x36); G('9',6,0x49,0x49,0x29,0x1e);
    G('A',0x7e,0x11,0x11,0x11,0x7e); G('B',0x7f,0x49,0x49,0x49,0x36);
    G('C',0x3e,0x41,0x41,0x41,0x22); G('D',0x7f,0x41,0x41,0x22,0x1c);
    G('E',0x7f,0x49,0x49,0x49,0x41); G('F',0x7f,9,9,9,1);
    G('G',0x3e,0x41,0x49,0x49,0x7a); G('H',0x7f,8,8,8,0x7f);
    G('I',0,0x41,0x7f,0x41,0); G('J',0x20,0x40,0x41,0x3f,1);
    G('K',0x7f,8,0x14,0x22,0x41); G('L',0x7f,0x40,0x40,0x40,0x40);
    G('M',0x7f,2,0xc,2,0x7f); G('N',0x7f,4,8,0x10,0x7f);
    G('O',0x3e,0x41,0x41,0x41,0x3e); G('P',0x7f,9,9,9,6);
    G('Q',0x3e,0x41,0x51,0x21,0x5e); G('R',0x7f,9,0x19,0x29,0x46);
    G('S',0x46,0x49,0x49,0x49,0x31); G('T',1,1,0x7f,1,1);
    G('U',0x3f,0x40,0x40,0x40,0x3f); G('V',0x1f,0x20,0x40,0x20,0x1f);
    G('W',0x3f,0x40,0x38,0x40,0x3f); G('X',0x63,0x14,8,0x14,0x63);
    G('Y',7,8,0x70,8,7); G('Z',0x61,0x51,0x49,0x45,0x43);
    G('.',0,0x60,0x60,0,0); G('/',0x20,0x10,8,4,2);
    G(':',0,0x36,0x36,0,0); G('%',0x63,0x13,8,0x64,0x63);
    G('-',8,8,8,8,8);
#undef G
    default: return {};
    }
}
std::string Bytes(std::uint64_t value, bool known) {
    if (!known) return "N/A";
    char text[32]; std::snprintf(text, sizeof(text), "%.0f", value / MiB); return text;
}
}

const Panel& Frame(unsigned width, unsigned height, AllocationStats allocations) {
    static Panel panel;
    static auto sampled = Clock::now();
    static double frameMs = 0;
    static unsigned frames = 0, oldWidth = 0, oldHeight = 0;
    static std::array<std::string, 6> lines;
    const auto now = Clock::now();
    ++frames;
    const double elapsed = std::chrono::duration<double>(now - sampled).count();
    static ProcessMemorySampler memorySampler;
    ProcessMemory ram;
    const bool refresh = elapsed >= 1.0 || lines[0].empty();
    static bool awaitingMemory = false;
    if (refresh || awaitingMemory) {
        awaitingMemory = !memorySampler.Sample(now, lines[0].empty(), ram);
        if (!awaitingMemory) {
            const auto resident = "RAM RSS " + Bytes(ram.rss, ram.residentKnown) + " PRIVATE " + Bytes(ram.privateBytes, ram.privateKnown) + " MIB";
            const auto addressSpace = "VIRTUAL " + Bytes(ram.virtualBytes, ram.virtualKnown) + " MIB";
            if (lines[1] != resident || lines[2] != addressSpace) {
                lines[1] = resident;
                lines[2] = addressSpace;
                oldWidth = oldHeight = 0;
            }
        }
    }
    if (refresh) {
        frameMs = lines[0].empty() ? 0.0 : elapsed * 1000.0 / frames;
        frames = 0; sampled = now;
        char text[160];
        const char* api = ConfiguredRenderBackend() == RenderBackend::Vulkan ? "VK" :
            ConfiguredRenderBackend() == RenderBackend::OpenGL ? "GL" : "?";
        if (frameMs > 0)
            std::snprintf(text, sizeof(text), "%s FPS %.1f FRAME %.2f MS", api, 1000.0 / frameMs, frameMs);
        else std::snprintf(text, sizeof(text), "%s FPS N/A FRAME N/A MS", api);
        lines[0] = text;
        lines[3] = allocations.available ? "VK ALLOC IMG " + Bytes(allocations.images, true) + " BUF " + Bytes(allocations.buffers, true) + " MIB" : "GPU ALLOC N/A";
        static Nvidia nvidia;
        Nvidia::Utilization util{}; Nvidia::Memory memory{};
        if (nvidia.device && nvidia.utilization && nvidia.utilization(nvidia.device, &util) == 0) {
            std::snprintf(text, sizeof(text), "NVIDIA GPU0 LOAD %u%%", util.gpu); lines[4] = text;
        } else lines[4] = "GPU LOAD N/A";
        if (nvidia.device && nvidia.memory && nvidia.memory(nvidia.device, &memory) == 0)
            lines[5] = "GPU0 VRAM ADAPTER " + Bytes(memory.used, true) + "/" + Bytes(memory.total, true) + " MIB";
        else lines[5] = "VRAM ADAPTER N/A";
        oldWidth = oldHeight = 0;
    }
    if (width == oldWidth && height == oldHeight) return panel;
    oldWidth = width; oldHeight = height;
    panel.pixels.clear();
    const int scale = width >= 1000 && height >= 650 ? 2 : 1;
    const int margin = 8, pad = 4;
    unsigned longest = 0;
    for (const auto& line : lines) longest = std::max(longest, static_cast<unsigned>(line.size()));
    panel.background = {margin, margin, std::min(static_cast<int>(width), margin + pad*2 + static_cast<int>(longest)*6*scale),
        std::min(static_cast<int>(height), margin + pad*2 + static_cast<int>(lines.size())*9*scale)};
    for (unsigned row = 0; row < lines.size(); ++row) {
        int x = margin + pad;
        const int y = margin + pad + row*9*scale;
        for (char c : lines[row]) {
            const auto glyph = Glyph(c);
            for (int bit = 0; bit < 7; ++bit) {
                for (int col = 0; col < 5;) {
                    if (!(glyph[col] & (1u << bit))) { ++col; continue; }
                    const int first = col++;
                    while (col < 5 && (glyph[col] & (1u << bit))) ++col;
                    render::gpu::Rect rect{x + first*scale, y + bit*scale, x + col*scale, y + (bit+1)*scale};
                    rect.right = std::min(rect.right, static_cast<int>(width));
                    rect.bottom = std::min(rect.bottom, static_cast<int>(height));
                    if (rect.left < rect.right && rect.top < rect.bottom) panel.pixels.push_back(rect);
                }
            }
            x += 6*scale;
        }
    }
    return panel;
}
}
