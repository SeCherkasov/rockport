#pragma once

namespace nfs::frontend {
class HudLayoutResources {
public:
    struct Buffer { char* data; int capacity; };
    static bool HasMinimapPackage(int mode, Buffer name, Buffer path);
    static void ResolveDragLine(unsigned layout, unsigned* texture, float* position);
    static unsigned MinimapArguments(unsigned originalEax, volatile unsigned* incoming);
    static unsigned DragLineArguments(volatile unsigned* incoming);
private:
    struct DragLineResolution;
    static void ResolveDragLineStages(void* payload);
    static void ReleaseDragLineCredit(void* payload);
    static void UnwindDragLine(void* payload);
};
}
