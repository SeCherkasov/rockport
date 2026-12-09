#pragma once

#include <cstdint>
#include <filesystem>
#include <limits>
#include <span>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace nfs::platform {

// Borrow pages of an immutable asset until its parser has copied the selected records.
class ReadOnlyFileView {
public:
    ReadOnlyFileView() = default;
    ReadOnlyFileView(const ReadOnlyFileView&) = delete;
    ReadOnlyFileView& operator=(const ReadOnlyFileView&) = delete;
    ~ReadOnlyFileView() {
        if (!data_) return;
#ifdef _WIN32
        UnmapViewOfFile(data_);
#else
        munmap(data_, size_);
#endif
    }

    bool Open(const std::filesystem::path& path) {
        if (data_) return false;
#ifdef _WIN32
        const HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ,
            nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) return false;
        LARGE_INTEGER length{};
        HANDLE mapping = nullptr;
        if (GetFileSizeEx(file, &length) && SetSize(length.QuadPart))
            mapping = CreateFileMappingW(file, nullptr, PAGE_READONLY, 0, 0, nullptr);
        CloseHandle(file);
        if (!mapping) return false;
        data_ = MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, size_);
        CloseHandle(mapping);
#else
        const int file = open(path.c_str(), O_RDONLY | O_CLOEXEC);
        if (file < 0) return false;
        struct stat info{};
        if (fstat(file, &info) == 0 && S_ISREG(info.st_mode) && SetSize(info.st_size)) {
            data_ = mmap(nullptr, size_, PROT_READ, MAP_PRIVATE, file, 0);
            if (data_ == MAP_FAILED) data_ = nullptr;
        }
        close(file);
#endif
        return data_ != nullptr;
    }
    std::span<const std::uint8_t> Bytes() const {
        return {static_cast<const std::uint8_t*>(data_), data_ ? size_ : 0};
    }

private:
    bool SetSize(std::int64_t length) {
        if (length <= 0 || length > std::numeric_limits<std::uint32_t>::max()) return false;
        size_ = static_cast<std::size_t>(length);
        return true;
    }
    void* data_ = nullptr;
    std::size_t size_ = 0;
};
} // namespace nfs::platform
