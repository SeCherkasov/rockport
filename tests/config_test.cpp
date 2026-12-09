// Checks the parser of rockport.cfg.
//
// This one builds and runs on the host: config.cpp needs nothing from Windows
// beyond PathNextToModule and the log, both stubbed here. It is worth having
// because the file is edited by whoever is testing the game, on a machine
// where a rebuild is not available — a parser that quietly swallows a typo
// would send them looking for a write the watch was never armed to see.

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "core/config.h"

namespace nfs {

char g_directory[512] = "";

void PathNextToModule(const char* filename, char* out, unsigned size) {
    snprintf(out, size, "%s%s", g_directory, filename);
}

namespace {
bool g_quiet = false;
void Say(const char* level, const char* fmt, va_list args) {
    if (g_quiet) return;
    fputs(level, stdout);
    vprintf(fmt, args);
    putchar('\n');
}
}  // namespace

void LogInfo(const char* f, ...)  { va_list a; va_start(a, f); Say("    info  ", f, a); va_end(a); }
void LogWarn(const char* f, ...)  { va_list a; va_start(a, f); Say("    warn  ", f, a); va_end(a); }
void LogError(const char* f, ...) { va_list a; va_start(a, f); Say("    error ", f, a); va_end(a); }

}  // namespace nfs

namespace {

int g_failures = 0;

// Every case gets a fresh process image would be cleaner, but the rules live in
// file-scope arrays, so the cases run in one process and each writes its own
// config into its own directory instead.
void Load(const char* directory, const char* text) {
    snprintf(nfs::g_directory, sizeof(nfs::g_directory), "%s", directory);
    char path[512];
    snprintf(path, sizeof(path), "%s" NFS_CONFIG_NAME, directory);
    if (text != nullptr) {
        FILE* file = fopen(path, "wb");
        if (file == nullptr) {
            printf("  ПРОВАЛ  не удалось записать %s\n", path);
            ++g_failures;
            return;
        }
        fputs(text, file);
        fclose(file);
    } else {
        remove(path);
    }
    nfs::LoadConfig();
}

void Fail(const char* what) {
    printf("  ПРОВАЛ  %s\n", what);
    ++g_failures;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        fputs("нужен каталог для временных файлов\n", stderr);
        return 2;
    }
    char dir[480];
    snprintf(dir, sizeof(dir), "%s/", argv[1]);

    puts("-- мусор в файле не должен ронять разбор годных правил --");
    Load(dir,
         "# комментарий\n"
         "bogus 5\n"
         "skip 14-27\n"
         "watch\n"
         "watch 14\n"
         "watch 0x9-0x2\n"
         "profile 5   # хвостовой комментарий\n"
         "collide 60\n"
         "strmtrap\n");
    if (nfs::WatchCount() != 0) {
        Fail("негодный watch взят");
    }
    if (nfs::ProfileIntervalMs() != 5) {
        Fail("profile 5 не прочитан");
    }
    if (nfs::CollideWatchDepthMilli() != 60) {
        Fail("collide 60 не прочитан");
    }
    if (!nfs::StreamTrapEnabled()) {
        Fail("strmtrap не прочитан");
    }

    puts("-- watch: диапазоны читаются, больше четырёх не берётся --");
    Load(dir,
         "watch 0x009383b0-0x0093862f\n"
         "watch 0x00925b30-0x00925b3f 0x00925b40\n"
         "watch bogus\n"
         "watch 0x1 0x2\n");
    if (nfs::WatchCount() != 4) {
        printf("  ПРОВАЛ  watch: диапазонов %u, ожидалось 4\n",
               nfs::WatchCount());
        ++g_failures;
    }
    unsigned low = 0;
    unsigned high = 0;
    if (!nfs::WatchRangeAt(0, &low, &high) || low != 0x009383b0u ||
        high != 0x0093862fu) {
        printf("  ПРОВАЛ  watch[0] = 0x%08x-0x%08x\n", low, high);
        ++g_failures;
    }
    if (!nfs::WatchRangeAt(2, &low, &high) || low != 0x00925b40u ||
        high != 0x00925b40u) {
        printf("  ПРОВАЛ  watch[2] = 0x%08x-0x%08x\n", low, high);
        ++g_failures;
    }
    if (nfs::WatchRangeAt(4, &low, &high)) {
        Fail("watch: пятый диапазон есть, а не должен");
    }

    puts("-- выбор рендера и неподдерживаемые значения --");
    Load(dir, "renderer vulkan\n");
    if (nfs::ConfiguredRenderBackend() != nfs::RenderBackend::Vulkan) Fail("Vulkan не выбран");
    Load(dir, "renderer opengl # комментарий\n");
    if (nfs::ConfiguredRenderBackend() != nfs::RenderBackend::OpenGL) Fail("OpenGL не выбран");
    Load(dir, "renderer d3d9\n");
    if (nfs::ConfiguredRenderBackend() != nfs::RenderBackend::Invalid) Fail("удалённый D3D9 принят");
    Load(dir, "renderer vulkn\n");
    if (nfs::ConfiguredRenderBackend() != nfs::RenderBackend::Invalid) Fail("опечатка скрыта");
    Load(dir, "renderer vulkan extra\n");
    if (nfs::ConfiguredRenderBackend() != nfs::RenderBackend::Invalid) Fail("лишний аргумент скрыт");
    Load(dir, "renderer\n");
    if (nfs::ConfiguredRenderBackend() != nfs::RenderBackend::Invalid) Fail("пустой renderer скрыт");

    puts("-- present samples do not enable attribution capture --");
    Load(dir, "perf_frames 1\n");
    if (!nfs::PerfFramesEnabled() || nfs::PerfCaptureEnabled()) Fail("present samples/capture independence");
    Load(dir, "# reset optional present samples\n");
    if (nfs::PerfFramesEnabled()) Fail("present samples not reset on reload");
    for (const char* malformed : {"perf_frames\n", "perf_frames 2\n", "perf_frames 1 extra\n"}) {
        Load(dir, malformed);
        if (nfs::PerfFramesEnabled()) Fail("malformed present samples enabled capture");
    }

    puts("-- startup compute worker budget --");
    Load(dir, "# default worker budget\n");
    if (nfs::ConfiguredComputeWorkers() != -1) Fail("compute workers default is not auto");
    for (const char* value : {"0", "1", "2", "3", "4", "5", "6", "7"}) {
        char setting[64];
        snprintf(setting, sizeof(setting), "compute_workers %s # bounded request\n", value);
        Load(dir, setting);
        if (nfs::ConfiguredComputeWorkers() != value[0]-'0') Fail("explicit compute workers rejected");
    }
    Load(dir, "compute_workers 0\ncompute_workers auto\n");
    if (nfs::ConfiguredComputeWorkers() != -1) Fail("explicit compute workers not replaced by auto");
    for (const char* malformed : {"compute_workers\n", "compute_workers 8\n", "compute_workers -1\n",
             "compute_workers +1\n", "compute_workers 00\n", "compute_workers 1x\n",
             "compute_workers AUTO\n", "compute_workers auto extra\n", "compute_workers 7 extra\n",
             "compute_workers 999999999999999999999999\n"}) {
        Load(dir, malformed);
        if (nfs::ConfiguredComputeWorkers() != -1) Fail("malformed compute workers accepted");
    }
    Load(dir, "compute_workers 2\ncompute_workers invalid\n");
    if (nfs::ConfiguredComputeWorkers() != 2) Fail("malformed compute workers changed valid request");
    if (!nfs::SaveFpsLimit(144) || !nfs::SavePerfOverlay(true)) Fail("saving with worker budget failed");
    nfs::LoadConfig();
    if (nfs::ConfiguredComputeWorkers() != 2 || nfs::ConfiguredFpsLimit() != 144 || !nfs::PerfOverlayEnabled())
        Fail("saving unrelated settings lost compute workers");
    Load(dir, "# reset compute workers\n");
    if (nfs::ConfiguredComputeWorkers() != -1) Fail("compute workers not reset on reload");

    puts("-- presentation settings are independent of obsolete simulation settings --");
    Load(dir, "fps_limit auto\nvsync 1\nsim_rate -2\ngamepad_icons 4\n");
    if (nfs::ConfiguredFpsLimit() != -1 || !nfs::VSyncEnabled()) Fail("presentation defaults");
    for (int rate : {30, 40, 60, 75, 90, 120, 144, 165, 240, 360, 480, 1000}) {
        if (!nfs::SaveFpsLimit(rate)) Fail("save explicit FPS");
        nfs::LoadConfig();
        if (nfs::ConfiguredFpsLimit() != rate || nfs::GamepadIcons() != 4) Fail("FPS round trip lost settings");
    }
    if (!nfs::SaveVSync(false) || !nfs::SaveFpsLimit(0)) Fail("save unlimited/VSync");
    nfs::LoadConfig();
    if (nfs::VSyncEnabled() || nfs::ConfiguredFpsLimit() != 0) Fail("unlimited/VSync round trip");
    if (!nfs::SaveFpsLimit(-1)) Fail("save automatic FPS");
    nfs::LoadConfig();
    if (nfs::ConfiguredFpsLimit() != -1) Fail("automatic FPS round trip");
    if (nfs::SaveFpsLimit(-2) || nfs::SaveFpsLimit(29) || nfs::SaveFpsLimit(1001)) Fail("invalid FPS accepted");
    Load(dir, "fps_limit unlimited\nvsync 0\n");
    if (nfs::ConfiguredFpsLimit() != 0 || nfs::VSyncEnabled()) Fail("unlimited parser");
    Load(dir, "fps_limit 144 extra\nvsync invalid\n");
    if (nfs::ConfiguredFpsLimit() != 60 || !nfs::VSyncEnabled()) Fail("invalid presentation input");

    puts("-- render resolution preview, cancellation, confirmation and reload --");
    Load(dir,"screen_resolution 1920 1080\ngamepad_icons 4\n");
    if(nfs::ConfiguredScreenWidth()!=1920 || nfs::ConfiguredScreenHeight()!=1080)Fail("resolution parser");
    nfs::BeginVideoOptions();
    nfs::EditableVideoOptions().screenWidth=2560;
    nfs::EditableVideoOptions().screenHeight=1440;
    nfs::PreviewVideoOptions();
    if(nfs::ConfiguredScreenWidth()!=2560 || nfs::ConfiguredScreenHeight()!=1440)Fail("resolution preview");
    nfs::CancelVideoOptions();
    if(nfs::ConfiguredScreenWidth()!=1920 || nfs::ConfiguredScreenHeight()!=1080)Fail("resolution cancel");
    nfs::BeginVideoOptions();
    nfs::EditableVideoOptions().screenWidth=2560;
    nfs::EditableVideoOptions().screenHeight=1440;
    if(!nfs::AcceptVideoOptions())Fail("resolution accept");
    nfs::LoadConfig();
    if(nfs::ConfiguredScreenWidth()!=2560 || nfs::ConfiguredScreenHeight()!=1440 || nfs::GamepadIcons()!=4)
        Fail("resolution round trip");
    Load(dir,"screen_resolution 0 1080\nscreen_resolution 1920 0\nscreen_resolution 1920 1080 extra\n");
    if(nfs::ConfiguredScreenWidth()!=1280 || nfs::ConfiguredScreenHeight()!=720)Fail("invalid resolution accepted");

    puts("-- screen calibration preview, cancel and confirmation --");
    Load(dir, "console_gamma 1\nscreen_brightness 90\ngamepad_icons 4\n");
    nfs::BeginVideoOptions();
    auto& video = nfs::EditableVideoOptions();
    video.gammaPercent = 125;
    video.brightnessPercent = 80;
    video.fpsLimit = 120;
    if (nfs::ScreenGammaPercent() != 125 || nfs::ScreenBrightnessPercent() != 80 ||
        nfs::ConfiguredFpsLimit() == 120) Fail("live calibration preview");
    nfs::PreviewVideoOptions();
    nfs::CancelVideoOptions();
    if (nfs::ScreenGammaPercent() != 100 || nfs::ScreenBrightnessPercent() != 90 ||
        nfs::ConfiguredFpsLimit() == 120) Fail("video cancellation");
    nfs::BeginVideoOptions();
    video.gammaPercent = 105;
    video.brightnessPercent = 95;
    if (!nfs::AcceptVideoOptions()) Fail("save screen calibration");
    nfs::LoadConfig();
    if (nfs::ScreenGammaPercent() != 105 || nfs::ScreenBrightnessPercent() != 95 ||
        nfs::GamepadIcons() != 4) Fail("screen calibration round trip");

    puts("-- второй разбор заменяет первый --");
    // Правила живут в файловых переменных, и второй разбор обязан заменить
    // прочитанное первым, а не добавиться к нему.
    Load(dir, "# ничего кроме комментария\n");
    if (nfs::WatchCount() != 0 || nfs::ProfileIntervalMs() != 0 ||
        nfs::CollideWatchDepthMilli() != -1 || nfs::StreamTrapEnabled()) {
        Fail("файл без правил оставил что-то взведённым");
    }
    if (nfs::ConfiguredRenderBackend() != nfs::RenderBackend::Vulkan) Fail("выбор renderer не сброшен на Vulkan");

    puts("-- файла нет: создаётся шаблон, ничего не взведено --");
    Load(dir, nullptr);
    if (nfs::ConfiguredComputeWorkers() != -1) Fail("missing config does not default compute workers to auto");
    if (nfs::WatchCount() != 0 || nfs::StreamTrapEnabled()) {
        Fail("без файла что-то взведено");
    }
    char path[512];
    snprintf(path, sizeof(path), "%s" NFS_CONFIG_NAME, dir);
    if (FILE* written = fopen(path, "rb")) {
        fclose(written);
    } else {
        Fail("шаблон не создан");
    }

    if (g_failures != 0) {
        printf("\nПРОВАЛОВ: %d\n", g_failures);
        return 1;
    }
    puts("\nвсе проверки прошли");
    return 0;
}
