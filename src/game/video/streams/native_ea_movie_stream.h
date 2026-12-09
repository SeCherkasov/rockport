#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace nfs::video {

struct EaMovieHeader {
    std::uint32_t codec = 0;
    std::uint16_t width = 0;
    std::uint16_t height = 0;
    std::uint32_t frameCount = 0;
    std::uint32_t rate = 0;
    std::uint16_t scale = 0;
};

enum class EaMoviePacketKind {
    VideoKeyFrame, VideoFrame, AudioHeader, AudioData, AudioEnd, Other
};

struct EaMoviePacket {
    EaMoviePacketKind kind = EaMoviePacketKind::Other;
    std::uint32_t tag = 0;
    std::uint64_t fileOffset = 0;
    // Exactly the bytes passed as packet+8, length-8 by DecodeInto_7f9fc2.
    // The packet owns these bytes until it is reused or destroyed.
    std::vector<std::uint8_t> payload;
    bool IsVideo() const {
        return kind == EaMoviePacketKind::VideoKeyFrame ||
               kind == EaMoviePacketKind::VideoFrame;
    }
};

enum class EaMovieReadResult { Packet, EndOfStream, Error };

// Native host I/O for the EA MVhd/MV0K/MV0F container used by retail movies.
// Encoded EOF is not decoder/audio drain and never means playback completed.
class EaMovieStream {
public:
    bool Open(const std::filesystem::path& path, std::string& error);
    void Close();
    bool IsOpen() const { return file_.is_open(); }
    const EaMovieHeader& Header() const { return header_; }
    EaMovieReadResult Next(EaMoviePacket& packet, std::string& error);

private:
    EaMovieReadResult ReadChunk(EaMoviePacket& packet, std::string& error);
    std::ifstream file_;
    EaMovieHeader header_{};
    std::uint64_t fileBytes_ = 0;
    std::uint64_t cursor_ = 0;
    bool failed_ = false;
};

// MovieScreen::Notify_57dda0 (0x0057DDA0) accepts these actual input messages
// only with the original screen's +0x2c movieFlag set. The caller supplies
// that metadata; opening a file or parsing a frame cannot enable skipping.
bool IsMovieSkipInput(std::uint32_t message, bool movieFlag);

enum class StartupMovieKind { EaLogo, PublicServiceAnnouncement, Attract };
// The movieRecords consumed by MovieScreen::Initialize (0x0058ECA0):
// EA logo has movieFlag=0; PSA and attract have movieFlag=1. Subtitles are
// enabled for PSA only. These are screen semantics, not decoder readiness.
struct StartupMovieMetadata {
    bool skippable;
    bool subtitles;
};
StartupMovieMetadata MetadataForStartupMovie(StartupMovieKind movie);

} // namespace nfs::video
