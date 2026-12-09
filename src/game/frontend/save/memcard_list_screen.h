#pragma once
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/slider_row_list.h"
#include <cstddef>

namespace nfs::frontend {
// Create544A30 allocates 0xF0 bytes; table89E484 owns the save-file list.
struct __attribute__((may_alias)) MemcardListScreen {
    BaseScreen base;
    SliderRowList files;
    unsigned refreshCount;
    unsigned deviceChoice;
    unsigned lastMessage;
    unsigned unk_EC;

    MemcardListScreen* Initialize(volatile unsigned& setupWord);
    void Destroy();
    MemcardListScreen* Delete(const volatile unsigned& flags);
    static MemcardListScreen* Create(void* const volatile& setup);
    void* AddRecord(const volatile unsigned* arguments);
    void HandleMessage(const volatile unsigned* arguments);
private:
    enum class Credit { None, Base, Files };
    struct Lifetime;
    struct Allocation;
    static void ConstructBody(void*);
    static void DestroyBody(void*);
    static void ReleaseStage(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    void BuildDisplayRows(volatile unsigned& rowWord);
    void PublishDeviceChoice();
    void BindStartWidget(volatile unsigned& lengthWord);
    void StartRun(unsigned value);
    void SelectFirstRow();
    unsigned FillRecords(const volatile unsigned* arguments, unsigned message);
};
static_assert(sizeof(MemcardListScreen) == 0xf0);
static_assert(offsetof(MemcardListScreen,files) == 0x2c);
static_assert(offsetof(MemcardListScreen,refreshCount) == 0xe0);
static_assert(offsetof(MemcardListScreen,deviceChoice) == 0xe4);
static_assert(offsetof(MemcardListScreen,lastMessage) == 0xe8);
} // namespace nfs::frontend
