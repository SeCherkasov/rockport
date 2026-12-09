#if defined(__x86_64__)
#include "game/audio/vehicle/sparkchatter_sound.h"
namespace nfs::audio { void SparkChatterSound::Update() { UpdateSparkChatterSound(*this); } void SparkChatterSound::Publish() { PublishSparkChatterSound(*this); } void SparkChatterSound::PublishLimit() { PublishSparkChatterLimit(*this); } }
#else
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/vehicle/sparkchatter_sound.h"
#include "core/original.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
int Clamp(int value, int ceiling) {
    if (value < 0) return 0;
    return value > ceiling ? ceiling : value;
}
// 4E87A0: hold word0 before the eight-word outgoing packet is formed.
__attribute__((naked, noinline)) void RequestPacket(SparkChatterSound*, const void*) {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6, -8\n\t"
        "movl 8(%%esp), %%ecx\n\tmovl 12(%%esp), %%eax\n\tmovl (%%eax), %%edx\n\t"
        "pushl $1\n\t.cfi_adjust_cfa_offset 4\n\tpushl $-1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $4\n\t.cfi_adjust_cfa_offset 4\n\tpushl $1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "subl $16, %%esp\n\t.cfi_adjust_cfa_offset 16\n\tmovl %%edx, (%%esp)\n\t"
        "movl 4(%%eax), %%esi\n\tmovl %%esi, 4(%%esp)\n\t"
        "movl 8(%%eax), %%esi\n\tmovl %%esi, 8(%%esp)\n\t"
        "movl 12(%%eax), %%eax\n\tmovl %%eax, 12(%%esp)\n\t"
        "call " NFS_ASM_CODE(5132992) "\n\t.cfi_adjust_cfa_offset -32\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        : : : "memory");
}
}
void SparkChatterSound::Request() {
    void* const source = static_cast<volatile SparkChatterSound*>(this)->source;
    const bool alternate = Field<unsigned>(source, 0x34) != 0;
    void* const instance = static_cast<unsigned char*>(source) + (alternate ? 0xd0 : 0x48);
    void* value = CodeAt<void* NFS_THISCALL(void*, unsigned, int)>(0x00454810u)(
        instance, 0xee501c6au, 0);
    if (value == nullptr) value = CodeAt<void*(unsigned)>(0x006269b0u)(16);
    RequestPacket(this, value);
}
void SparkChatterSound::Update() {
    auto* const fields = static_cast<volatile SparkChatterSound*>(this);
    if (fields->enabled == 0) return;
    if (Field<int>(fields->car, 0x14) != 2) return;
    void* const source = fields->source;
    if (Field<unsigned char>(source, 0x138) == 0) return;
    void* const held = fields->node;
    if (held == nullptr) return;
    const int mode = Field<int>(source, 0x6c);
    if (mode != 2 && mode != 1) return;
    if (Field<int>(held, 0x24) == 1) {
        Field<int>(held, 0x24) = 0;
    } else {
        Field<unsigned char>(source, 0x138) = 0;
        Field<int>(fields->node, 0x24) = 1;
    }
    MessageBankNodeLists::NotifyFromHolder(fields->node);
}
void SparkChatterSound::Publish() {
    auto* const fields = static_cast<volatile SparkChatterSound*>(this);
    if (fields->node == nullptr) return;
    void* const initialPacked = fields->packedParameters;
    const unsigned weight = initialPacked != nullptr ? (Field<unsigned>(initialPacked) >> 16) & 0x7fff : 0;
    void* value = CodeAt<void* NFS_THISCALL(void*, unsigned, int)>(0x00454810u)(
        fields->attributes, 0xc1eddd78u, 0);
    if (value == nullptr) value = CodeAt<void*(unsigned)>(0x006269b0u)(4);
    const unsigned multiplier = Field<unsigned>(value);
    void* const packed = fields->packedParameters;
    const int scaled = static_cast<int>(multiplier * weight) >> 15;
    int level = 0;
    if (packed != nullptr) {
        void* const world = Global<void*>(NFS_AT(bss_00911FA8));
        void* const stage = Field<void*>(world, 0x24);
        const unsigned gate = Field<unsigned>(stage, 0x24);
        const unsigned raw = Field<unsigned>(packed);
        if (gate != 0) level = static_cast<int>(raw & 0xffff);
    }
    Field<int>(fields->node, 0x14) = Clamp(level, 0x10000);
    Field<unsigned>(fields->node, 0x18) = 0;
    Field<unsigned>(fields->node, 0x1c) = 0;
    Field<unsigned>(fields->node, 0x24) = 0;
    const int clock = math::IntegerConversion::ToInt32(Field<float>(fields->source, 0x64));
    Field<int>(fields->node, 0xc) = Clamp(clock, 0x2710);
    const long double speed = static_cast<long double>(Field<float>(fields->source, 0x60)) *
        Global<float>(NFS_AT(rdata_0089913C));
    const int pitch = math::IntegerConversion::ToInt32(speed);
    Field<int>(fields->node, 0x20) = Clamp(pitch, 0x400);
    Field<int>(fields->node, 0x10) = Clamp(scaled, 0x8013);
    const unsigned char flag = Field<unsigned char>(fields->source, 0x68);
    Field<int>(fields->node, 0x28) = Clamp(flag, 1);
    const int state = Field<int>(fields->record, 0x38);
    Field<int>(fields->node, 0x2c) = state != 0 ? 1 : 0;
    void* const node = fields->node;
    void* const listener = Field<void*>(node);
    if (listener != nullptr)
        CodeAt<void* NFS_THISCALL(void*, void*)>(0x0083179cu)(
            listener, static_cast<unsigned char*>(node) + 4);
}
void SparkChatterSound::PublishLimit() {
    auto* const fields = static_cast<volatile SparkChatterSound*>(this);
    if (fields->selected == nullptr) {
        Field<unsigned>(fields->levels, 8) = 0;
        return;
    }
    Field<unsigned>(fields->levels, 8) = 0x7fff;
    void* const levels = fields->levels;
    const void* const selected = fields->selected;
    Field<const void*>(levels) = selected;
}
}  // namespace nfs::audio

#endif
