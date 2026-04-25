#pragma once

#include <string>
#include <cstdint>

namespace anybody {

/// Encodes RGBA frames into an MP4 video file using FFmpeg C API.
class VideoEncoder {
public:
    VideoEncoder();
    ~VideoEncoder();

    /// Open output file and initialize encoder.
    bool open(const std::string& filename, int width, int height,
              int fps, const std::string& codec, const std::string& bitrate);

    /// Write a single RGBA frame.
    bool write_frame(const uint8_t* rgba_data);

    /// Close the encoder and write file trailer.
    void close();

    bool is_open() const { return opened_; }

private:
    bool opened_ = false;

    // Opaque FFmpeg context pointers — actual types defined in .cpp
    void* fmt_ctx_ = nullptr;
    void* codec_ctx_ = nullptr;
    void* stream_ = nullptr;
    void* frame_ = nullptr;
    void* pkt_ = nullptr;
    void* sws_ctx_ = nullptr;

    int64_t pts_ = 0;
    int width_ = 0;
    int height_ = 0;
};

} // namespace anybody
