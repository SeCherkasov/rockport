#include "game/video/streams/native_ea_movie_stream.h"

#include <array>

namespace nfs::video {
namespace {

std::uint32_t Tag(const std::uint8_t* bytes) {
    return (std::uint32_t(bytes[0]) << 24) | (std::uint32_t(bytes[1]) << 16) |
           (std::uint32_t(bytes[2]) << 8) | bytes[3];
}
std::uint16_t Little16(const std::uint8_t* bytes) {
    return std::uint16_t(bytes[0]) | (std::uint16_t(bytes[1]) << 8);
}
std::uint32_t Little32(const std::uint8_t* bytes) {
    return std::uint32_t(bytes[0]) | (std::uint32_t(bytes[1]) << 8) |
           (std::uint32_t(bytes[2]) << 16) | (std::uint32_t(bytes[3]) << 24);
}

EaMoviePacketKind PacketKind(std::uint32_t tag) {
    switch (tag) {
    case 0x4d56304bu: return EaMoviePacketKind::VideoKeyFrame; // MV0K
    case 0x4d563046u: return EaMoviePacketKind::VideoFrame;    // MV0F
    case 0x5343486cu: return EaMoviePacketKind::AudioHeader;   // SCHl
    case 0x5343446cu: return EaMoviePacketKind::AudioData;     // SCDl
    case 0x5343456cu: return EaMoviePacketKind::AudioEnd;      // SCEl
    default: return EaMoviePacketKind::Other;
    }
}

} // namespace

void EaMovieStream::Close() {
    file_.close();
    file_.clear();
    header_ = {};
    fileBytes_ = cursor_ = 0;
    failed_ = false;
}

bool EaMovieStream::Open(const std::filesystem::path& path, std::string& error) {
    Close();
    error.clear();
    file_.open(path, std::ios::binary | std::ios::ate);
    if (!file_) {
        error = "cannot open EA movie";
        return false;
    }
    const auto end = file_.tellg();
    if (end < 0) {
        error = "cannot read EA movie size";
        Close();
        return false;
    }
    fileBytes_ = static_cast<std::uint64_t>(end);
    file_.seekg(0);
    EaMoviePacket packet;
    if (ReadChunk(packet, error) != EaMovieReadResult::Packet ||
        packet.tag != 0x4d566864u || packet.payload.size() < 24) {
        if (error.empty()) error = "EA movie has no complete MVhd header";
        Close();
        return false;
    }
    // Advance_7fa092 (0x007FA092) loads these fields from the complete chunk:
    // width +0xc, height +0xe, rate +0x18, and scale +0x1c.
    const auto* bytes = packet.payload.data();
    header_.codec = Little32(bytes);
    header_.width = Little16(bytes + 4);
    header_.height = Little16(bytes + 6);
    header_.frameCount = Little32(bytes + 8);
    header_.rate = Little32(bytes + 16);
    header_.scale = Little16(bytes + 20);
    if (header_.codec != 0x56503630u || header_.width == 0 ||
        header_.height == 0 || header_.rate == 0 || header_.scale == 0) {
        error = "unsupported or invalid EA VP6 header";
        Close();
        return false;
    }
    return true;
}

EaMovieReadResult EaMovieStream::ReadChunk(EaMoviePacket& packet, std::string& error) {
    error.clear();
    packet = {};
    if (failed_ || !file_.is_open()) {
        error = "EA movie stream is not readable";
        return EaMovieReadResult::Error;
    }
    if (cursor_ == fileBytes_) return EaMovieReadResult::EndOfStream;
    auto fail = [&](const char* reason) {
        failed_ = true;
        error = reason;
        return EaMovieReadResult::Error;
    };
    if (fileBytes_ - cursor_ < 8) return fail("truncated EA movie chunk header");
    std::array<std::uint8_t, 8> bytes;
    if (!file_.read(reinterpret_cast<char*>(bytes.data()), bytes.size()))
        return fail("cannot read EA movie chunk header");
    const std::uint32_t size = Little32(bytes.data() + 4);
    if (size < 8 || size > fileBytes_ - cursor_)
        return fail("invalid EA movie chunk extent");
    packet.tag = Tag(bytes.data());
    packet.kind = PacketKind(packet.tag);
    packet.fileOffset = cursor_;
    packet.payload.resize(size - 8);
    if (!packet.payload.empty() &&
        !file_.read(reinterpret_cast<char*>(packet.payload.data()), packet.payload.size()))
        return fail("cannot read EA movie chunk payload");
    cursor_ += size;
    return EaMovieReadResult::Packet;
}

EaMovieReadResult EaMovieStream::Next(EaMoviePacket& packet, std::string& error) {
    return ReadChunk(packet, error);
}

bool IsMovieSkipInput(std::uint32_t message, bool movieFlag) {
    return movieFlag && (message == 0x406415e3u || message == 0xb5af2461u);
}

StartupMovieMetadata MetadataForStartupMovie(StartupMovieKind movie) {
    switch (movie) {
    case StartupMovieKind::EaLogo: return {false, false};
    case StartupMovieKind::PublicServiceAnnouncement: return {true, true};
    case StartupMovieKind::Attract: return {true, false};
    }
    return {false, false};
}

} // namespace nfs::video
