#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "fnv_native_movie.h"

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/avutil.h>
#include <libavutil/channel_layout.h>
#include <libavutil/error.h>
#include <libavutil/imgutils.h>
#include <libavutil/mem.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>
}

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstdio>
#include <utility>

namespace FnvMovie {
namespace {
constexpr int BufferSize = 64 * 1024;
constexpr unsigned MaxDimension = 4096;
constexpr int MaxAudioSamples = 65536;

std::string Error(const char* label, int code)
{
    std::array<char, AV_ERROR_MAX_STRING_SIZE> text{};
    av_strerror(code, text.data(), text.size());
    return std::string(label) + ": " + text.data();
}

int ReadFileData(void* opaque, unsigned char* bytes, int requested)
{
    DWORD actual = 0;
    if (!ReadFile(static_cast<HANDLE>(opaque), bytes, static_cast<DWORD>(requested), &actual, nullptr))
        return AVERROR(EIO);
    return actual ? static_cast<int>(actual) : AVERROR_EOF;
}

std::int64_t SeekFile(void* opaque, std::int64_t offset, int origin)
{
    const auto file = static_cast<HANDLE>(opaque);
    LARGE_INTEGER position{};
    if (origin & AVSEEK_SIZE)
        return GetFileSizeEx(file, &position) ? position.QuadPart : AVERROR(EIO);
    origin &= ~AVSEEK_FORCE;
    if (origin != SEEK_SET && origin != SEEK_CUR && origin != SEEK_END)
        return AVERROR(EINVAL);
    LARGE_INTEGER move{};
    move.QuadPart = offset;
    return SetFilePointerEx(file, move, &position,
          origin == SEEK_SET ? FILE_BEGIN : origin == SEEK_CUR ? FILE_CURRENT : FILE_END)
        ? position.QuadPart : AVERROR(EIO);
}
}

struct Decoder::Impl {
    HANDLE file = INVALID_HANDLE_VALUE;
    AVIOContext* io = nullptr;
    AVFormatContext* format = nullptr;
    AVCodecContext* codec[2]{};
    AVPacket* packet = nullptr;
    AVFrame* frame = nullptr;
    SwsContext* scale = nullptr;
    SwrContext* resample = nullptr;
    // slot 0 is video; slot 1 is the selected/default audio track.
    int streams[2]{-1, -1};
    int receiving = -1;
    int nextDrain = 0;
    bool inputEnd = false;
    bool hasPacket = false;
    std::int64_t videoIndex = 0;
    AVRational frameRate{30, 1};
#ifdef AV_CHANNEL_LAYOUT_MONO
    AVChannelLayout inputLayout{};
#else
    // Older shared SDKs (including FFmpeg 4) expose a bitmask, on either CPU.
    std::uint64_t inputLayout = 0;
#endif
    int inputRate = 0;
    int outputChannels = 0;
    AVSampleFormat inputFormat = AV_SAMPLE_FMT_NONE;

    ~Impl()
    {
#ifdef AV_CHANNEL_LAYOUT_MONO
        av_channel_layout_uninit(&inputLayout);
#endif
        swr_free(&resample);
        sws_freeContext(scale);
        av_frame_free(&frame);
        av_packet_free(&packet);
        avcodec_free_context(&codec[1]);
        avcodec_free_context(&codec[0]);
        avformat_close_input(&format);
        if (io) {
            av_freep(&io->buffer);
            avio_context_free(&io);
        }
        if (file != INVALID_HANDLE_VALUE)
            CloseHandle(file);
    }

    int OpenStream(int slot, AVMediaType type)
    {
#if LIBAVFORMAT_VERSION_MAJOR < 59
        AVCodec* decoder = nullptr;
#else
        const AVCodec* decoder = nullptr;
#endif
        const int index = av_find_best_stream(format, type, -1, -1, &decoder, 0);
        if (index < 0)
            return index;
        const auto* parameters = format->streams[index]->codecpar;
        if ((slot == 0 && parameters->codec_id != AV_CODEC_ID_BINKVIDEO) ||
            (slot == 1 && parameters->codec_id != AV_CODEC_ID_BINKAUDIO_DCT &&
             parameters->codec_id != AV_CODEC_ID_BINKAUDIO_RDFT))
            return AVERROR_INVALIDDATA;
        auto*& context = codec[slot];
        context = avcodec_alloc_context3(decoder);
        if (!context)
            return AVERROR(ENOMEM);
        int status = avcodec_parameters_to_context(context, parameters);
        if (status < 0)
            return status;
        context->thread_count = 1;
        context->max_pixels = static_cast<std::int64_t>(MaxDimension) * MaxDimension;
        status = avcodec_open2(context, decoder, nullptr);
        if (status < 0)
            return status;
        streams[slot] = index;
        return 0;
    }

    bool Video(Frame& out)
    {
        const auto w = frame->width, h = frame->height;
        if (w <= 0 || h <= 0 || w > static_cast<int>(MaxDimension) || h > static_cast<int>(MaxDimension) ||
            av_image_check_size(static_cast<unsigned>(w), static_cast<unsigned>(h), 0, nullptr) < 0)
            return false;
        scale = sws_getCachedContext(scale, w, h, static_cast<AVPixelFormat>(frame->format),
                                     w, h, AV_PIX_FMT_BGRA, SWS_BILINEAR, nullptr, nullptr, nullptr);
        if (!scale)
            return false;
        out.width = static_cast<unsigned>(w);
        out.height = static_cast<unsigned>(h);
        const int rowSize = w * 4;
        out.bgra.resize(static_cast<std::size_t>(rowSize) * h);
        unsigned char* output[4]{out.bgra.data()};
        int stride[4]{rowSize};
        if (sws_scale(scale, frame->data, frame->linesize, 0, h, output, stride) != h)
            return false;
        const auto* stream = format->streams[streams[0]];
        const auto start = stream->start_time == AV_NOPTS_VALUE ? 0 : stream->start_time;
        const auto stamp = frame->best_effort_timestamp;
        constexpr AVRational microseconds{1, 1000000};
        out.ptsMicroseconds = stamp == AV_NOPTS_VALUE
            ? av_rescale_q(videoIndex, av_inv_q(frameRate), microseconds)
            : av_rescale_q(std::max<std::int64_t>(0, stamp - start), stream->time_base, microseconds);
        ++videoIndex;
        return true;
    }

    bool Sound(Audio& out)
    {
        const int rate = frame->sample_rate;
#ifdef AV_CHANNEL_LAYOUT_MONO
        const auto& layout = frame->ch_layout;
        const int channels = layout.nb_channels;
#else
        const int channels = frame->channels;
#endif
        const auto sampleFormat = static_cast<AVSampleFormat>(frame->format);
        if (rate < 8000 || rate > 192000 || channels < 1 || channels > 8 ||
            frame->nb_samples < 0 || frame->nb_samples > MaxAudioSamples)
            return false;
#ifdef AV_CHANNEL_LAYOUT_MONO
        const bool layoutChanged = !resample || av_channel_layout_compare(&inputLayout, &layout) != 0;
#else
        const std::uint64_t layout = frame->channel_layout ? frame->channel_layout : av_get_default_channel_layout(channels);
        if (!layout || av_get_channel_layout_nb_channels(layout) != channels)
            return false;
        const bool layoutChanged = inputLayout != layout;
#endif
        if (!resample || inputRate != rate || inputFormat != sampleFormat || layoutChanged) {
            swr_free(&resample);
            outputChannels = channels == 1 ? 1 : 2;
            inputFormat = sampleFormat;
            inputRate = rate;
#ifdef AV_CHANNEL_LAYOUT_MONO
            av_channel_layout_uninit(&inputLayout);
            if (av_channel_layout_copy(&inputLayout, &layout) < 0)
                return false;
            AVChannelLayout outputLayout{};
            av_channel_layout_default(&outputLayout, outputChannels);
            const int status = swr_alloc_set_opts2(&resample, &outputLayout, AV_SAMPLE_FMT_S16, rate,
                &inputLayout, inputFormat, inputRate, 0, nullptr);
            av_channel_layout_uninit(&outputLayout);
            if (status < 0)
                return false;
#else
            inputLayout = layout;
            resample = swr_alloc_set_opts(nullptr, av_get_default_channel_layout(outputChannels), AV_SAMPLE_FMT_S16,
                rate, inputLayout, inputFormat, inputRate, 0, nullptr);
#endif
            if (!resample || swr_init(resample) < 0)
                return false;
        }
        const int estimate = swr_get_out_samples(resample, frame->nb_samples);
        if (estimate < 0 || estimate > MaxAudioSamples)
            return false;
        out.pcm.resize(static_cast<std::size_t>(estimate) * outputChannels);
        auto* dst = reinterpret_cast<unsigned char*>(out.pcm.data());
        const unsigned char* data[8]{};
        const int planes = av_sample_fmt_is_planar(inputFormat) ? channels : 1;
        for (int p = 0; p < planes; ++p)
            data[p] = frame->extended_data[p];
        const int actual = swr_convert(resample, &dst, estimate, data, frame->nb_samples);
        if (actual < 0)
            return false;
        out.pcm.resize(static_cast<std::size_t>(actual) * outputChannels);
        out.rate = static_cast<unsigned>(rate);
        out.channels = static_cast<unsigned>(outputChannels);
        return true;
    }
};

Decoder::Decoder() = default;
Decoder::~Decoder() = default;

bool Decoder::Open(const wchar_t* path, std::string& error)
{
    impl_.reset();
    error.clear();
    if (!path || !*path) {
        error = "no local Bink input path";
        return false;
    }
    auto state = std::make_unique<Impl>();
    state->file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                             FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (state->file == INVALID_HANDLE_VALUE) {
        error = "could not open Bink movie (Windows error " + std::to_string(GetLastError()) + ")";
        return false;
    }
    if (GetFileType(state->file) != FILE_TYPE_DISK) {
        error = "Bink playback needs a seekable disk file";
        return false;
    }
    std::array<unsigned char, 4> magic{};
    DWORD count = 0;
    if (!ReadFile(state->file, magic.data(), static_cast<DWORD>(magic.size()), &count, nullptr) ||
        count != magic.size() || magic[0] != 'B' || magic[1] != 'I' || magic[2] != 'K' ||
        SeekFile(state->file, 0, SEEK_SET) != 0) {
        error = "not a Bink 1 file";
        return false;
    }
    auto* buffer = static_cast<unsigned char*>(av_malloc(BufferSize));
    if (!buffer) {
        error = "could not allocate movie input buffer";
        return false;
    }
    state->io = avio_alloc_context(buffer, BufferSize, 0, state->file, ReadFileData, nullptr, SeekFile);
    if (!state->io) {
        av_free(buffer);
        error = "could not initialize Bink input stream";
        return false;
    }
    state->format = avformat_alloc_context();
    auto* demuxer = av_find_input_format("bink");
    if (!state->format || !demuxer) {
        error = "FFmpeg Bink demuxer unavailable";
        return false;
    }
    state->format->pb = state->io;
    state->format->flags |= AVFMT_FLAG_CUSTOM_IO;
    state->format->max_streams = 32;
    int status = avformat_open_input(&state->format, nullptr, demuxer, nullptr);
    if (status < 0 || (status = avformat_find_stream_info(state->format, nullptr)) < 0 ||
        (status = state->OpenStream(0, AVMEDIA_TYPE_VIDEO)) < 0) {
        error = Error("could not open Bink video", status);
        return false;
    }
    status = state->OpenStream(1, AVMEDIA_TYPE_AUDIO);
    if (status < 0 && status != AVERROR_STREAM_NOT_FOUND) {
        error = Error("could not open Bink audio", status);
        return false;
    }
    const auto rate = av_guess_frame_rate(state->format, state->format->streams[state->streams[0]], nullptr);
    if (rate.num > 0 && rate.den > 0)
        state->frameRate = rate;
    state->packet = av_packet_alloc();
    state->frame = av_frame_alloc();
    if (!state->packet || !state->frame) {
        error = "could not allocate Bink decode buffers";
        return false;
    }
    impl_ = std::move(state);
    return true;
}

Decoder::Result Decoder::Read(Frame& video, Audio& sound, std::string& error)
{
    if (!impl_) {
        error = "movie not open";
        return Result::Error;
    }
    auto& s = *impl_;
    for (;;) {
        if (s.receiving >= 0) {
            const int slot = s.receiving;
            const int received = avcodec_receive_frame(s.codec[slot], s.frame);
            if (received == 0) {
                const bool ok = slot == 0 ? s.Video(video) : s.Sound(sound);
                av_frame_unref(s.frame);
                if (ok)
                    return slot == 0 ? Result::Video : Result::Sound;
                error = slot == 0 ? "unsupported Bink video frame" : "unsupported Bink audio frame";
                return Result::Error;
            }
            s.receiving = -1;
            if (received != AVERROR(EAGAIN) && received != AVERROR_EOF) {
                error = Error("Bink decode", received);
                return Result::Error;
            }
        }
        if (s.inputEnd) {
            if (s.nextDrain == 2)
                return Result::End;
            const int slot = s.nextDrain++;
            if (!s.codec[slot])
                continue;
            const int sent = avcodec_send_packet(s.codec[slot], nullptr);
            if (sent == AVERROR_EOF)
                continue;
            if (sent < 0) {
                error = Error("Bink decoder flush", sent);
                return Result::Error;
            }
            s.receiving = slot;
            continue;
        }
        if (!s.hasPacket) {
            const int status = av_read_frame(s.format, s.packet);
            if (status == AVERROR_EOF) {
                s.inputEnd = true;
                continue;
            }
            if (status < 0) {
                error = Error("Bink demux", status);
                return Result::Error;
            }
            s.hasPacket = true;
        }
        const int slot = s.packet->stream_index == s.streams[0] ? 0 : s.packet->stream_index == s.streams[1] ? 1 : -1;
        if (slot >= 0) {
            const int sent = avcodec_send_packet(s.codec[slot], s.packet);
            if (sent == AVERROR(EAGAIN)) {
                s.receiving = slot;
                continue;
            }
            if (sent < 0) {
                error = Error("Bink packet", sent);
                return Result::Error;
            }
            s.receiving = slot;
        }
        av_packet_unref(s.packet);
        s.hasPacket = false;
    }
}
}
