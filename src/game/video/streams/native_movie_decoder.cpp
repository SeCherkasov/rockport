#include "game/video/streams/native_movie_decoder.h"
#include "game/video/streams/native_ea_movie_stream.h"

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavutil/error.h>
#include <libavutil/imgutils.h>
#include <libswscale/swscale.h>
}

#include <cstring>
#include <limits>
#include <span>

namespace nfs::video {
namespace {
bool CodecError(std::string& error, const char* operation, int result) {
    char detail[AV_ERROR_MAX_STRING_SIZE];
    av_strerror(result, detail, sizeof(detail));
    error = std::string(operation) + ": " + detail;
    return false;
}
struct AudioHeader { unsigned revision = 0, channels = 1, rate = 0; };
bool ReadAudioHeader(std::span<const std::uint8_t> bytes, AudioHeader& result) {
    if (bytes.size() < 8 || std::memcmp(bytes.data(), "GSTR", 4) != 0) return false;
    std::size_t cursor = 8;
    bool subheader = false;
    while (cursor < bytes.size()) {
        const unsigned tag = bytes[cursor++];
        if (tag == 0xff) break;
        if (tag == 0xfd) { subheader = true; continue; }
        if (cursor == bytes.size()) return false;
        const unsigned length = bytes[cursor++];
        if (length > 4 || length > bytes.size() - cursor) return false;
        unsigned value = 0;
        for (unsigned i = 0; i < length; ++i) value = (value << 8) | bytes[cursor++];
        if (subheader) {
            if (tag == 0x80) result.revision = value;
            if (tag == 0x82) result.channels = value;
            if (tag == 0x84) result.rate = value;
            if (tag == 0x83 || tag == 0xa0) return false; // Another EA audio codec.
            if (tag == 0x8a) subheader = false;
        }
    }
    // EA revision 3's implicit rate is 48 kHz (SCHl header contract).
    if (result.rate == 0 && result.revision == 3) result.rate = 48000;
    return result.revision == 3 && (result.channels == 1 || result.channels == 2 || result.channels == 4) && result.rate > 0;
}
}

struct NativeMovieDecoder::State {
    EaMovieStream stream;
    AVCodecContext* video = nullptr;
    AVCodecContext* audio = nullptr;
    AVPacket* packet = nullptr;
    AVFrame* frame = nullptr;
    SwsContext* conversion = nullptr;
    std::uint64_t videoFrames = 0, audioSamples = 0;
    unsigned audioPacketSamples = 0;
    double frameDuration = 0;
    bool inputEnded = false, videoEnded = false, audioEnded = false;

    ~State() {
        sws_freeContext(conversion);
        av_frame_free(&frame);
        av_packet_free(&packet);
        avcodec_free_context(&audio);
        avcodec_free_context(&video);
    }
    bool InitializeAudio(std::span<const std::uint8_t> payload, std::string& error) {
        AudioHeader header;
        if (!ReadAudioHeader(payload, header)) { error = "Unsupported EA movie audio header"; return false; }
        const AVCodec* codec = avcodec_find_decoder(AV_CODEC_ID_ADPCM_EA_R3);
        if (codec == nullptr) { error = "EA ADPCM R3 decoder is unavailable"; return false; }
        audio = avcodec_alloc_context3(codec);
        if (audio == nullptr) { error = "Cannot allocate EA audio decoder"; return false; }
        audio->sample_rate = header.rate;
        av_channel_layout_default(&audio->ch_layout, header.channels);
        audio->thread_count = 1;
        const int result = avcodec_open2(audio, codec, nullptr);
        return result >= 0 || CodecError(error, "Open EA ADPCM R3 decoder", result);
    }
    bool Send(AVCodecContext* decoder, std::span<const std::uint8_t> payload, std::string& error) {
        if (decoder == nullptr || payload.size() > std::numeric_limits<int>::max()) {
            error = "Invalid EA movie decoder packet"; return false;
        }
        av_packet_unref(packet);
        int result = av_new_packet(packet, static_cast<int>(payload.size()));
        if (result < 0) return CodecError(error, "Allocate EA decoder packet", result);
        std::memcpy(packet->data, payload.data(), payload.size());
        unsigned authoredSamples = 0;
        if (decoder->codec_id == AV_CODEC_ID_ADPCM_EA_R3 && payload.size() >= 4) {
            authoredSamples = (unsigned(payload[0]) << 24) | (unsigned(payload[1]) << 16) |
                (unsigned(payload[2]) << 8) | payload[3];
            // Retail .mus segments end with a complete ADPCM/PCM block but
            // may retain only 1..27 of its samples. FFmpeg rounds the R3
            // count down to a multiple of 28, rejecting a short last packet.
            // Decode that block, then retain the authored PCM extent below.
            if (authoredSamples != 0 && authoredSamples <= unsigned(std::numeric_limits<int>::max()) - 27) {
                const unsigned decodedSamples = ((authoredSamples + 27) / 28) * 28;
                for (unsigned i = 0; i < 4; ++i)
                    packet->data[i] = static_cast<std::uint8_t>(decodedSamples >> (24 - i * 8));
            }
        }
        result = avcodec_send_packet(decoder, packet);
        if (result >= 0 && decoder->codec_id == AV_CODEC_ID_ADPCM_EA_R3)
            audioPacketSamples = authoredSamples;
        return result >= 0 || CodecError(error,
            decoder->codec_id == AV_CODEC_ID_ADPCM_EA_R3 ? "Decode EA ADPCM R3 packet" : "Decode VP6 packet", result);
    }
    int ReceiveVideo(DecodedMovieVideo& output, std::string& error) {
        const int result = avcodec_receive_frame(video, frame);
        if (result < 0) return result;
        if (frame->width <= 0 || frame->height <= 0 || frame->width > 16384 || frame->height > 16384) {
            error = "Invalid decoded movie dimensions"; return AVERROR_INVALIDDATA;
        }
        output.width = frame->width; output.height = frame->height; output.stride = output.width * 4;
        output.bgra.resize(std::size_t(output.stride) * output.height);
        conversion = sws_getCachedContext(conversion, frame->width, frame->height,
            static_cast<AVPixelFormat>(frame->format), frame->width, frame->height,
            AV_PIX_FMT_BGRA, SWS_BILINEAR, nullptr, nullptr, nullptr);
        if (conversion == nullptr) { error = "Cannot create movie pixel conversion"; return AVERROR(ENOMEM); }
        std::uint8_t* destination[] = {output.bgra.data()};
        const int strides[] = {static_cast<int>(output.stride)};
        if (sws_scale(conversion, frame->data, frame->linesize, 0, frame->height, destination, strides) != frame->height) {
            error = "Incomplete movie pixel conversion"; return AVERROR_INVALIDDATA;
        }
        output.ptsSeconds = videoFrames++ * frameDuration;
        output.durationSeconds = frameDuration;
        av_frame_unref(frame);
        return 0;
    }
    int ReceiveAudio(DecodedMovieAudio& output, std::string& error) {
        const int result = avcodec_receive_frame(audio, frame);
        if (result < 0) return result;
        const auto channels = frame->ch_layout.nb_channels;
        if (frame->format != AV_SAMPLE_FMT_S16P || (channels != 1 && channels != 2 && channels != 4) || frame->sample_rate <= 0) {
            error = "Unexpected decoded EA audio format"; return AVERROR_INVALIDDATA;
        }
        output.channels = channels; output.sampleRate = frame->sample_rate;
        output.ptsSeconds = static_cast<double>(audioSamples) / output.sampleRate;
        const unsigned samples = audioPacketSamples ? audioPacketSamples : frame->nb_samples;
        if (samples > unsigned(frame->nb_samples)) {
            error = "Incomplete decoded EA audio packet"; return AVERROR_INVALIDDATA;
        }
        output.pcm.resize(std::size_t(samples) * channels);
        for (int channel = 0; channel < channels; ++channel) {
            const auto* source = reinterpret_cast<const std::int16_t*>(frame->extended_data[channel]);
            for (unsigned sample = 0; sample < samples; ++sample)
                output.pcm[std::size_t(sample) * channels + channel] = source[sample];
        }
        audioSamples += samples;
        audioPacketSamples = 0;
        av_frame_unref(frame);
        return 0;
    }
};

NativeMovieDecoder::NativeMovieDecoder() = default;
NativeMovieDecoder::~NativeMovieDecoder() = default;
void NativeMovieDecoder::Close() { state_.reset(); }
bool NativeMovieDecoder::Open(const std::filesystem::path& path, std::string& error) {
    Close(); error.clear();
    auto state = std::make_unique<State>();
    if (!state->stream.Open(path, error)) return false;
    const AVCodec* codec = avcodec_find_decoder(AV_CODEC_ID_VP6);
    if (codec == nullptr) { error = "VP6 decoder is unavailable"; return false; }
    state->video = avcodec_alloc_context3(codec);
    state->packet = av_packet_alloc(); state->frame = av_frame_alloc();
    if (state->video == nullptr || state->packet == nullptr || state->frame == nullptr) {
        error = "Cannot allocate movie decoder"; return false;
    }
    state->video->width = state->stream.Header().width;
    state->video->height = state->stream.Header().height;
    state->video->thread_count = 1;
    const int result = avcodec_open2(state->video, codec, nullptr);
    if (result < 0) return CodecError(error, "Open VP6 decoder", result);
    state->frameDuration = static_cast<double>(state->stream.Header().scale) / state->stream.Header().rate;
    state_ = std::move(state);
    return true;
}

MovieDecodeResult NativeMovieDecoder::Next(DecodedMovieEvent& event, std::string& error) {
    error.clear(); event = {};
    if (!state_) { error = "Movie decoder is not open"; return MovieDecodeResult::Error; }
    auto& state = *state_;
    for (;;) {
        if (!state.videoEnded) {
            const int result = state.ReceiveVideo(event.video, error);
            if (result == 0) { event.kind = MovieEventKind::Video; return MovieDecodeResult::Event; }
            if (result == AVERROR_EOF) state.videoEnded = true;
            else if (result != AVERROR(EAGAIN)) {
                if (error.empty()) CodecError(error, "Receive VP6 frame", result);
                return MovieDecodeResult::Error;
            }
        }
        if (state.audio != nullptr && !state.audioEnded) {
            const int result = state.ReceiveAudio(event.audio, error);
            if (result == 0) { event.kind = MovieEventKind::Audio; return MovieDecodeResult::Event; }
            if (result == AVERROR_EOF) state.audioEnded = true;
            else if (result != AVERROR(EAGAIN)) {
                if (error.empty()) CodecError(error, "Receive EA audio frame", result);
                return MovieDecodeResult::Error;
            }
        }
        if (state.inputEnded) {
            if (state.videoEnded && (state.audio == nullptr || state.audioEnded)) return MovieDecodeResult::EndOfStream;
            error = "Movie codec did not finish draining"; return MovieDecodeResult::Error;
        }
        EaMoviePacket packet;
        const auto result = state.stream.Next(packet, error);
        if (result == EaMovieReadResult::Error) return MovieDecodeResult::Error;
        if (result == EaMovieReadResult::EndOfStream) {
            state.inputEnded = true;
            int status = avcodec_send_packet(state.video, nullptr);
            if (status < 0 && status != AVERROR_EOF) { CodecError(error, "Drain VP6", status); return MovieDecodeResult::Error; }
            if (state.audio != nullptr) {
                status = avcodec_send_packet(state.audio, nullptr);
                if (status < 0 && status != AVERROR_EOF) { CodecError(error, "Drain EA audio", status); return MovieDecodeResult::Error; }
            }
            continue;
        }
        if (packet.IsVideo()) {
            if (!state.Send(state.video, packet.payload, error)) return MovieDecodeResult::Error;
        } else if (packet.kind == EaMoviePacketKind::AudioHeader) {
            if (state.audio != nullptr) { error = "Duplicate EA movie audio header"; return MovieDecodeResult::Error; }
            if (!state.InitializeAudio(packet.payload, error)) return MovieDecodeResult::Error;
        } else if (packet.kind == EaMoviePacketKind::AudioData) {
            if (!state.Send(state.audio, packet.payload, error)) return MovieDecodeResult::Error;
        }
    }
}

NativeEaAudioDecoder::NativeEaAudioDecoder() = default;
NativeEaAudioDecoder::~NativeEaAudioDecoder() = default;
void NativeEaAudioDecoder::Close() { state_.reset(); }
bool NativeEaAudioDecoder::Open(std::span<const std::uint8_t> header, std::string& error) {
    Close(); error.clear();
    auto state = std::make_unique<NativeMovieDecoder::State>();
    state->packet = av_packet_alloc(); state->frame = av_frame_alloc();
    if (state->packet == nullptr || state->frame == nullptr) {
        error = "Cannot allocate EA audio decoder"; return false;
    }
    if (!state->InitializeAudio(header, error)) return false;
    state_ = std::move(state);
    return true;
}
bool NativeEaAudioDecoder::Decode(std::span<const std::uint8_t> packet,
    DecodedMovieAudio& output, std::string& error) {
    error.clear(); output = {};
    if (!state_ || state_->inputEnded) { error = "EA audio decoder is not accepting packets"; return false; }
    if (!state_->Send(state_->audio, packet, error)) return false;
    const int result = state_->ReceiveAudio(output, error);
    if (result < 0) {
        if (error.empty()) CodecError(error, "Receive EA audio frame", result);
        return false;
    }
    return true;
}
MovieDecodeResult NativeEaAudioDecoder::Drain(DecodedMovieAudio& output, std::string& error) {
    error.clear(); output = {};
    if (!state_) { error = "EA audio decoder is not open"; return MovieDecodeResult::Error; }
    if (!state_->inputEnded) {
        const int result = avcodec_send_packet(state_->audio, nullptr);
        if (result < 0 && result != AVERROR_EOF) {
            CodecError(error, "Drain EA audio decoder", result); return MovieDecodeResult::Error;
        }
        state_->inputEnded = true;
    }
    const int result = state_->ReceiveAudio(output, error);
    if (result == 0) return MovieDecodeResult::Event;
    if (result == AVERROR_EOF) return MovieDecodeResult::EndOfStream;
    if (error.empty()) CodecError(error, "Receive draining EA audio", result);
    return MovieDecodeResult::Error;
}
} // namespace nfs::video
