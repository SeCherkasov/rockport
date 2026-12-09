#include "game/car/render/heli_service.h"
#include "core/hook.h"
#include "game/car/render/drawheli.h"

namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* bindings, unsigned key);
}

namespace nfs::car {
namespace {
template<class T> T Held(T value) {
    asm volatile("" : "+r"(value) : : "memory");
    return value;
}
template<class Entry> Entry* Slot(void* object, unsigned offset) {
    void* const table = *static_cast<void* volatile*>(object);
    return *reinterpret_cast<Entry* volatile*>(
        static_cast<unsigned char*>(table) + offset);
}
using SuppressedEntry = bool NFS_THISCALL(void*);
// Both samples arrive in ST0 and are rounded only at their output word.
using SampleEntry = long double NFS_THISCALL(void*);
}  // namespace

HeliService::HeliService(void* behavior)
    : state_(Held(static_cast<DrawHeli*>(behavior))) {}

void* HeliService::CacheRequest(const HeliServiceRecord& record) {
    state_->serviceEnabled = record.enabled;
    void* const owner = state_->serviceOwner;
    state_->serviceWord = record.value;
    return owner;
}

void HeliService::PublishSamples(void* firstSource, HeliServiceRecord& record) {
    record.firstSample = static_cast<float>(
        Slot<SampleEntry>(firstSource, 0x3c)(firstSource));
    // The first callback and output store can both replace the interface.
    void* const secondSource = state_->serviceSource;
    record.secondSample = static_cast<float>(
        Slot<SampleEntry>(secondSource, 0x44)(secondSource));
}

void HeliService::ApplyRecord(HeliServiceRecord* incoming) {
    auto* const record = Held(incoming);
    void* const owner = CacheRequest(*record);
    if (owner == nullptr) return;
    void* const bindings = *reinterpret_cast<void* volatile*>(
        static_cast<unsigned char*>(owner) + 4);
    void* const found = stl::SortedFindValue8(bindings, CodeAddress(0x00404060u));
    state_->serviceSource = found;
    if (found != nullptr) PublishSamples(found, *record);
}

bool HeliService::ModelSuppressesService() const {
    void* const model = &state_->field_54;
    return Slot<SuppressedEntry>(model, 0x24)(model);
}

void NFS_THISCALL HeliService::FillRecord(void* behavior,
                                       HeliServiceRecord* record) {
    HeliService(behavior).ApplyRecord(record);
}

bool HeliService::ServiceArguments(void* behavior,
                                   volatile unsigned* arguments) {
    const unsigned task = arguments[0];
    HeliService service(behavior);
    if (task != reinterpret_cast<unsigned>(service.state_->serviceTask)) {
        return false;
    }
    if (service.ModelSuppressesService()) {
        service.state_->serviceEnabled = 0;
        return false;
    }
    // Borrow the original second cell after the model callback, not at entry.
    auto* const record = reinterpret_cast<HeliServiceRecord*>(arguments[1]);
    FillRecord(service.state_, record);
    return true;
}

__attribute__((naked)) bool NFS_THISCALL HeliService::OnService(
    void*, void*, HeliServiceRecord*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P0\n\taddl $8,%%esp\n\tleave\n\t"
        ".cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $8"
        :: "i"(&HeliService::ServiceArguments));
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a3bd0, nfs::car::HeliService::FillRecord);
NFS_DIAGNOSTIC_CODE(0x006a3bd0, nfs::car::HeliService::FillRecord);
NFS_BIND_CODE(0x006a3c30, nfs::car::HeliService::OnService);
NFS_DIAGNOSTIC_CODE(0x006a3c30, nfs::car::HeliService::OnService);
