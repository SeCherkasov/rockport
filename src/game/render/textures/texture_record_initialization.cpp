#include "game/render/textures/textureinfoplatinterface.h"
#include "core/hook.h"

namespace nfs::render {

// Borrow the public argument words. Subword reads below retain native widths.
struct __attribute__((may_alias)) TextureRecordArguments {
    const void* volatile name;
    void* volatile owner;
    volatile unsigned width;
    volatile unsigned height;
    volatile unsigned format;
    const unsigned* volatile extra;
    volatile unsigned tag;
    volatile unsigned first;
    volatile unsigned second;
    volatile unsigned unused;
};
static_assert(sizeof(TextureRecordArguments) == 0x28);
static_assert(offsetof(TextureRecordArguments, width) == 8);
static_assert(offsetof(TextureRecordArguments, tag) == 0x18);
static_assert(offsetof(TextureRecordArguments, second) == 0x20);

namespace {
template<class T> T Read(const volatile void* storage, unsigned offset = 0) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<const volatile Aliased*>(
        static_cast<const volatile unsigned char*>(storage) + offset);
}
template<class T> void Write(volatile void* storage, T value) {
    typedef T Aliased __attribute__((may_alias));
    *reinterpret_cast<volatile Aliased*>(storage) = value;
}

// SHL masks CL to five bits, and the following comparison is signed.
unsigned ExtentShift(unsigned extent) {
    const int bound = __builtin_bit_cast(int, extent);
    if (bound <= 1) return 0;
    unsigned count = 0;
    do {
        ++count;
    } while (__builtin_bit_cast(int, 1u << (count & 31u)) < bound);
    return count;
}

struct RecordStorage {
    unsigned height;
    unsigned widthShift;
    unsigned heightShift;
    unsigned bytes;
};

RecordStorage MeasureStorage(TextureRecordArguments& arguments) {
    const unsigned width = arguments.width;
    const unsigned widthShift = ExtentShift(width);
    const unsigned height = arguments.height;
    const unsigned heightShift = ExtentShift(height);
    const unsigned format = arguments.format;
    unsigned bytes = 0;
    if (format - 4u <= 0x7du) {
        switch (format) {
            case 0x08: case 0x80: case 0x81:
                bytes = width * height;
                break;
            case 0x10: case 0x11: case 0x12: case 0x13:
                bytes = width * height * 2u;
                break;
            case 0x18:
                bytes = width * height * 3u;
                break;
            case 0x20:
                bytes = width * height * 4u;
                break;
            case 0x04: case 0x21: case 0x22: case 0x24:
                bytes = ((width - 1u) & 1u) * height;
                break;
        }
    }
    return {height, widthShift, heightShift, bytes};
}

unsigned CopyAndHashName(TextureInfoPlatInterface* texture,
                         TextureRecordArguments& arguments) {
    const void* const name = arguments.name;
    for (unsigned offset = 0; offset != 0x14; offset += 4) {
        const unsigned word = Read<unsigned>(name, offset);
        Write<unsigned>(texture->field_0c + offset, word);
    }
    const unsigned last = Read<unsigned>(name, 0x14);
    // This fresh original S4 read precedes the last copy store and terminator.
    const void* const hashName = arguments.name;
    Write<unsigned>(texture->field_0c + 0x14, last);
    Write<unsigned char>(texture->field_0c + 0x17, 0);
    return CodeAt<unsigned(const void*)>(0x00460bf0u)(hashName);
}
}  // namespace

void* TextureInfoPlatInterface::InitializeRecordBorrowed(
    TextureInfoPlatInterface* texture, TextureRecordArguments& arguments) {
    const RecordStorage storage = MeasureStorage(arguments);
    const unsigned hash = CopyAndHashName(texture, arguments);
    const auto tag = Read<unsigned short>(&arguments.tag);
    const auto width = Read<unsigned short>(&arguments.width);
    Write<unsigned>(&texture->field_24, hash);
    const auto format = Read<unsigned char>(&arguments.format);
    Write<unsigned char>(&texture->field_4a, format);
    Write<unsigned short>(&texture->field_44, width);
    Write<unsigned short>(&texture->field_4c, tag);
    const auto first = Read<unsigned char>(&arguments.first);
    Write<unsigned char>(&texture->field_49,
                         static_cast<unsigned char>(storage.heightShift));
    Write<unsigned char>(&texture->field_48,
                         static_cast<unsigned char>(storage.widthShift));
    const auto second = Read<unsigned char>(&arguments.second);
    Write<unsigned char>(&texture->field_55, first);
    const unsigned* const extra = arguments.extra;
    Write<unsigned short>(&texture->field_62, 0x100);
    Write<unsigned short>(&texture->field_64, 0x100);
    void* const owner = arguments.owner;
    Write<unsigned>(&texture->field_40, storage.bytes);
    Write<unsigned>(&texture->field_38, storage.bytes);
    Write<unsigned short>(&texture->field_46,
                          static_cast<unsigned short>(storage.height));
    Write<unsigned>(&texture->field_30, 0);
    Write<unsigned>(&texture->field_34, 0);
    Write<unsigned>(&texture->field_3c, 0);
    Write<unsigned char>(&texture->field_4b, 0);
    Write<unsigned char>(&texture->field_54, 0);
    Write<unsigned char>(&texture->field_51, 0);
    Write<unsigned char>(&texture->field_4f, 0);
    Write<unsigned char>(&texture->field_57, 0);
    Write<unsigned char>(&texture->field_52, 0);
    Write<unsigned short>(&texture->field_5e, 0);
    Write<unsigned short>(&texture->field_60, 0);
    Write<TextureInfoField68Prefix*>(&texture->field_68, nullptr);
    Write<unsigned char>(&texture->field_4e, 1);
    Write<unsigned char>(&texture->field_56, second);
    Write<TextureInfoPlatInterface*>(&texture->field_6c, texture);
    Write<void*>(&texture->field_70, owner);
    Write<const unsigned*>(&texture->field_74, extra);
    Write<unsigned>(&texture->field_78, 1);
    return owner;
}

void* NFS_THISCALL TextureInfoPlatInterface::InitializeRecord(
    TextureInfoPlatInterface*, const void*, void*, unsigned, unsigned,
    unsigned, const unsigned*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret $0x28\n\t"
        : : [body] "i"(&TextureInfoPlatInterface::InitializeRecordBorrowed)
        : "memory");
}
}  // namespace nfs::render

NFS_BIND_CODE(0x004FD070, nfs::render::TextureInfoPlatInterface::InitializeRecord);
NFS_DIAGNOSTIC_CODE(0x004FD070, nfs::render::TextureInfoPlatInterface::InitializeRecord);
