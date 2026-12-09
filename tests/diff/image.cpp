#include "image.h"

#include <windows.h>

#include <stdio.h>
#include <string.h>

#include "core/target.h"

namespace nfs::diff {
namespace {

// The headers are read by hand rather than through the loader: the file is
// data here, not something to be started, and no import or relocation of it is
// wanted. Only the fields the copy needs are named.
struct Header {
    unsigned timestamp;
    unsigned sizeOfImage;
    unsigned entryPointRva;
    unsigned imageBase;
    unsigned sectionCount;
    unsigned sectionTable;  // file offset of the first section header
};

const char* ReadHeader(const unsigned char* file, unsigned size, Header* out) {
    if (size < 0x40 || file[0] != 'M' || file[1] != 'Z') {
        return "это не PE-файл";
    }
    const unsigned peOffset = *reinterpret_cast<const unsigned*>(file + 0x3c);
    if (peOffset + 0xf8 > size) { return "заголовок PE за концом файла"; }

    const unsigned char* pe = file + peOffset;
    if (memcmp(pe, "PE\0\0", 4) != 0) { return "нет подписи PE"; }

    const unsigned optionalSize = *reinterpret_cast<const unsigned short*>(pe + 0x14);

    out->sectionCount = *reinterpret_cast<const unsigned short*>(pe + 0x06);
    out->timestamp = *reinterpret_cast<const unsigned*>(pe + 0x08);
    out->entryPointRva = *reinterpret_cast<const unsigned*>(pe + 0x28);
    out->imageBase = *reinterpret_cast<const unsigned*>(pe + 0x34);
    out->sizeOfImage = *reinterpret_cast<const unsigned*>(pe + 0x50);
    out->sectionTable = peOffset + 0x18 + optionalSize;
    return nullptr;
}

}  // namespace

const char* MapImage(const char* path) {
    // Область игры входит в наш собственный образ (см. image.h), поэтому она
    // уже отведена загрузчиком — выделять нечего, надо только убедиться, что
    // это действительно так, иначе стенд собран не теми ключами.
    MEMORY_BASIC_INFORMATION region;
    if (VirtualQuery(reinterpret_cast<void*>(kTextStart), &region,
                     sizeof region) == 0 ||
        region.State != MEM_COMMIT) {
        return "область игры не отведена — стенд собран без --image-base "
               "0x400000 и -Ttext 0xa80000";
    }

    HANDLE handle = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr,
                                OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle == INVALID_HANDLE_VALUE) { return "файл не открывается"; }

    const DWORD size = GetFileSize(handle, nullptr);
    unsigned char* file = static_cast<unsigned char*>(
        VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    DWORD read = 0;
    const BOOL ok = file != nullptr &&
                    ReadFile(handle, file, size, &read, nullptr);
    CloseHandle(handle);
    if (!ok || read != size) { return "файл не читается целиком"; }

    Header header;
    if (const char* why = ReadHeader(file, size, &header)) { return why; }

    // Тот же отказ, что и у модуля в игре, и по тем же полям: адреса прибиты
    // к одной-единственной сборке, и сверять нашу реализацию с чужой — хуже,
    // чем не сверять вовсе.
    if (header.imageBase != kImageBase) { return "другая база образа"; }
    if (header.timestamp != kTimeDateStamp) { return "другая сборка speed.exe"; }
    if (header.entryPointRva != kEntryPointRva) { return "другая точка входа"; }
    if (header.sizeOfImage != kSizeOfImage) { return "другой размер образа"; }

    // Заголовки игры не переносятся: по 0x00400000 лежат заголовки самого
    // стенда, и они ещё нужны его загрузчику. Ни одна проверяемая функция к
    // ним не обращается.
    unsigned char* const base = reinterpret_cast<unsigned char*>(kImageBase);
    for (unsigned index = 0; index < header.sectionCount; ++index) {
        const unsigned char* section = file + header.sectionTable + index * 40;
        const unsigned rva = *reinterpret_cast<const unsigned*>(section + 0x0c);
        const unsigned rawSize = *reinterpret_cast<const unsigned*>(section + 0x10);
        const unsigned rawOffset = *reinterpret_cast<const unsigned*>(section + 0x14);
        if (rawSize == 0 || rva < 0x1000) { continue; }
        if (rawOffset + rawSize > size) { return "секция за концом файла"; }

        DWORD was = 0;
        if (!VirtualProtect(base + rva, rawSize, PAGE_EXECUTE_READWRITE, &was)) {
            return "секция не открывается на запись";
        }
        memcpy(base + rva, file + rawOffset, rawSize);
    }

    VirtualFree(file, 0, MEM_RELEASE);
    return nullptr;
}

const char* InstallDirectSpans(const DirectSpan* spans, unsigned count) {
    unsigned end = 0x00a80000;
    for (unsigned i = 0; i < count; ++i) {
        const DirectSpan& span = spans[i];
        if (span.address < end || span.address >= 0x02000000 ||
            span.size == 0 || span.size > 0x02000000 - span.address) {
            return "диапазон direct view вне выделенной области";
        }
        void* const address = reinterpret_cast<void*>(span.address);
        DWORD previous;
        if (!VirtualProtect(address, span.size, PAGE_EXECUTE_READWRITE, &previous)) {
            return "не удалось установить диапазон direct view";
        }
        memcpy(address, span.bytes, span.size);
        FlushInstructionCache(GetCurrentProcess(), address, span.size);
        end = span.address + span.size;
    }
    return nullptr;
}

}  // namespace nfs::diff
