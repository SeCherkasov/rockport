#include "core/original_data/shared/text_tokens.h"
#include "game/render/capture/targa_file_constants.h"
#include "game/render/capture/screenshot_service.h"
#include "platform/render/resources.h"
#include "platform/imports.h"
#include "game/memory/runtime_memory.h"
#include "game/string/formatting/formatter.h"
#include "game/file/streams/stream.h"
#include "game/file/streams/registry.h"
#include "platform/files.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
char* Concat(char* dst, const char* head, const char* tail);
}  // namespace nfs::str



// SaveScreenshotTarga, zPlatform.obj.

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

// 0x00652AD0, which is one `jmp` into the CRT allocator at 0x007C66D0.

// 0x00460ED0, bStrCat: copies the second string into the first and appends the
// third. The original calls it with the same buffer as both destination and
// first source, so each byte of the folder is copied over itself before the
// pattern is appended -- reproduced literally, because the function is reached
// by address and its behaviour on that overlap is its own.
using StrCatFn = char*(char* destination, const char* first,
                       const char* second);

// The CRT, reached by address the way the original reaches it: 0x007C6100 is
// sprintf, 0x007C9790 fopen, 0x007C94F0 fclose, 0x007CB730 fwrite.

// 0x006C0330 writes the eighteen-byte Targa header; 0x006C03B0 writes the
// twenty-six-byte footer that ends with " DTRUEVISION-XFILE" at 0x008AE8FC.

// Two imports, called through their slots exactly as the original does:
// SHGetFolderPathA from SHFOLDER.dll at 0x008902EC and DeleteFileA from
// KERNEL32.dll at 0x008900F8. Both are stdcall and clean their own arguments,
// which is why the original has no `add esp` after either call.
using ShGetFolderPathFn = int NFS_STDCALL(void* owner, int folder, void* token,
                                          unsigned flags, char* path);
using DeleteFileFn = int NFS_STDCALL(const char* path);

}  // namespace

// 0x006C0450. Writes the locked surface out as a 32-bit Targa.
//
// ImageInfo supplies the dimensions; the mapping carries the row pitch and
// pixel pointer. The picture is repacked into one width*height*4 block first, because
// the rows of a locked surface are pitch bytes apart and Targa wants them
// packed: three bytes are copied straight across and the fourth is forced to
// 0xFF, so whatever the surface kept in its high byte is discarded.
//
// The block is never freed. That is the original's, not an omission here.
//
// The name comes from the third argument when there is one. Otherwise it is
// built: CSIDL 0x8027 -- the per-user documents folder, created if missing --
// then "\nfsmw%03d.tga" appended to it as a format, and then numbers tried
// from zero upward until one of them cannot be opened for reading. The probe
// closes every file it manages to open, so the first free number wins.
//
// A short write deletes the file again. The footer and the close happen either
// way, and the delete only after the close.
void ScreenshotService::SaveTarga(const void* surface, const void* lock,
                                  const char* supplied) {
    const auto& image = *static_cast<const platform::render::ImageInfo*>(surface);
    const unsigned width = image.size.width;
    const unsigned height = image.size.height;

    unsigned char* const packed = static_cast<unsigned char*>(
        ::nfs::memory::runtime::Allocate((width * height) << 2));
    if (packed == nullptr) {
        return;
    }

    for (unsigned row = 0; row < image.size.height; ++row) {
        const unsigned char* const source =
            At<const unsigned char*>(lock, 0x04u) +
            At<int>(lock, 0x00u) * static_cast<int>(row);
        unsigned char* destination =
            packed + image.size.width * row * 4u;

        for (unsigned column = 0; column < image.size.width;
             ++column) {
            destination[0] = source[column * 4u + 0u];
            destination[1] = source[column * 4u + 1u];
            destination[2] = source[column * 4u + 2u];
            destination[3] = 0xff;
            destination += 4;
        }
    }

    char folder[260];
    char generated[260];
    const char* name;

    if (supplied != nullptr) {
        name = supplied;
    } else {
        ShGetFolderPathFn* const shGetFolderPath =
            *reinterpret_cast<ShGetFolderPathFn**>(NFS_IMPORT_AT(SHGetFolderPathA));
        shGetFolderPath(nullptr, 0x8027, nullptr, 0, folder);

        ::nfs::Named<StrCatFn>(&::nfs::str::Concat)(
            folder, folder, reinterpret_cast<const char*>(NFS_AT(rdata_008AE914)));

        for (int index = 0;; ++index) {
            ::nfs::str::format::PrintfFormatter::PrintBuffer(generated, folder, index);
            void* const probe = ::nfs::file::StreamService::OpenDefaultSharing(
                generated, reinterpret_cast<const char*>(NFS_AT(binaryReadFileMode)));
            if (probe == nullptr) {
                break;
            }
            ::nfs::file::StreamService::Close(static_cast<::nfs::file::Stream*>(probe));
        }

        name = generated;
    }

    void* const file = ::nfs::file::StreamService::OpenDefaultSharing(
        name, TargaConstants().binaryWriteMode);
    if (file == nullptr) {
        return;
    }

    WriteTargaHeader(file, image.size.width,
                                       image.size.height);

    const unsigned pixels =
        image.size.width * image.size.height;
    const bool truncated =
        ::nfs::file::StreamService::Write(packed, 4, pixels, static_cast<::nfs::file::Stream*>(file)) != pixels;

    WriteTargaFooter(file);
    ::nfs::file::StreamService::Close(static_cast<::nfs::file::Stream*>(file));

    if (truncated) {
        auto const deleteFile = ::nfs::platform::files::CaptureRemove();
        deleteFile(name);
    }
}

void ScreenshotService::WriteTargaHeader(void* file, unsigned width, unsigned height) {
    unsigned char header[0x12];
    header[0x00] = 0u;
    header[0x01] = 0u;
    header[0x02] = 2u;
    header[0x03] = 0u;
    header[0x04] = 0u;
    header[0x05] = 0u;
    header[0x06] = 0u;
    header[0x07] = 0u;
    header[0x08] = 0u;
    header[0x09] = 0u;
    header[0x0a] = 0u;
    header[0x0b] = 0u;
    header[0x0c] = static_cast<unsigned char>(width);
    header[0x0d] = static_cast<unsigned char>(width >> 8);
    header[0x0e] = static_cast<unsigned char>(height);
    header[0x0f] = static_cast<unsigned char>(height >> 8);
    header[0x10] = 0x20u;
    header[0x11] = 0x28u;
    if (file == nullptr) {
        return;
    }
    ::nfs::file::StreamService::Write(header, 1u, 0x12u, static_cast<::nfs::file::Stream*>(file));
}

void ScreenshotService::WriteTargaFooter(void* file) {
    unsigned footer[7];
    footer[0] = 0u;
    footer[1] = 0u;
    footer[2] = *OpaqueAt<const std::uint32_t>(NFS_ADDR(TargaConstants().signatureWords[0]));
    footer[3] = *OpaqueAt<const std::uint32_t>(NFS_ADDR(TargaConstants().signatureWords[1]));
    footer[4] = *OpaqueAt<const std::uint32_t>(NFS_ADDR(TargaConstants().signatureWords[2]));
    footer[5] = *OpaqueAt<const std::uint32_t>(NFS_ADDR(TargaConstants().signatureWords[3]));
    footer[6] = 0x2eu;
    if (file == nullptr) {
        return;
    }
    ::nfs::file::StreamService::Write(footer, 1u, 0x1au, static_cast<::nfs::file::Stream*>(file));
}

void WriteTargaHeader_6c0330(void* file, unsigned width, unsigned height) {
    ScreenshotService::WriteTargaHeader(file, width, height);
}
void WriteTargaFooter_6c03b0(void* file) {
    ScreenshotService::WriteTargaFooter(file);
}

}  // namespace nfs::render

namespace nfs::lua {
void SaveScreenshotTarga_6c0450(const void* surface, const void* lock, char* supplied) {
    ::nfs::render::ScreenshotService::SaveTarga(surface, lock, supplied);
}
}

NFS_BIND_CODE(0x006c0450, nfs::lua::SaveScreenshotTarga_6c0450);
NFS_DIAGNOSTIC_CODE(0x006c0450, nfs::lua::SaveScreenshotTarga_6c0450);
NFS_BIND_CODE(0x006c0330, nfs::render::WriteTargaHeader_6c0330);
NFS_DIAGNOSTIC_CODE(0x006c0330, nfs::render::WriteTargaHeader_6c0330);
NFS_BIND_CODE(0x006c03b0, nfs::render::WriteTargaFooter_6c03b0);
NFS_DIAGNOSTIC_CODE(0x006c03b0, nfs::render::WriteTargaFooter_6c03b0);
