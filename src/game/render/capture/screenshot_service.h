#pragma once

namespace nfs::render {

class ScreenshotService {
public:
    static void Update();
    static void Capture(const char* path);
    static void SaveTarga(const void* surface, const void* lock, const char* path);

    static void WriteTargaHeader(void* file, unsigned width, unsigned height);
    static void WriteTargaFooter(void* file);
};

}  // namespace nfs::render
