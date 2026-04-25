#include <anybody/render/video_encoder.hpp>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/opt.h>
#include <libavutil/imgutils.h>
#include <libswscale/swscale.h>
}

#include <iostream>

namespace anybody {

VideoEncoder::VideoEncoder() = default;

VideoEncoder::~VideoEncoder() {
    if (opened_) close();
}

bool VideoEncoder::open(const std::string& filename, int width, int height,
                         int fps, const std::string& codec, const std::string& bitrate) {
    width_ = width;
    height_ = height;

    auto*& fmt_ctx = *reinterpret_cast<AVFormatContext**>(&fmt_ctx_);
    auto*& codec_ctx = *reinterpret_cast<AVCodecContext**>(&codec_ctx_);
    auto*& stream = *reinterpret_cast<AVStream**>(&stream_);
    auto*& frame = *reinterpret_cast<AVFrame**>(&frame_);
    auto*& pkt = *reinterpret_cast<AVPacket**>(&pkt_);
    auto*& sws_ctx = *reinterpret_cast<SwsContext**>(&sws_ctx_);

    // Find output format
    const AVOutputFormat* fmt = av_guess_format(nullptr, filename.c_str(), nullptr);
    if (!fmt) {
        std::cerr << "Could not find output format for " << filename << "\n";
        return false;
    }

    // Allocate format context
    int ret = avformat_alloc_output_context2(&fmt_ctx, fmt, nullptr, filename.c_str());
    if (ret < 0 || !fmt_ctx) {
        std::cerr << "Could not allocate output context\n";
        return false;
    }

    // Find encoder
    const AVCodec* avcodec = avcodec_find_encoder_by_name(codec.c_str());
    if (!avcodec) {
        avcodec = avcodec_find_encoder(AV_CODEC_ID_MPEG4);
    }
    if (!avcodec) {
        std::cerr << "Could not find encoder '" << codec << "'\n";
        return false;
    }

    // Create stream
    stream = avformat_new_stream(fmt_ctx, nullptr);
    if (!stream) {
        std::cerr << "Could not create stream\n";
        return false;
    }

    // Allocate codec context
    codec_ctx = avcodec_alloc_context3(avcodec);
    if (!codec_ctx) {
        std::cerr << "Could not allocate codec context\n";
        return false;
    }

    codec_ctx->width = width;
    codec_ctx->height = height;
    codec_ctx->time_base = {1, fps};
    codec_ctx->framerate = {fps, 1};
    codec_ctx->pix_fmt = AV_PIX_FMT_YUV420P;

    // Set bitrate
    if (!bitrate.empty()) {
        long br = 0;
        char unit = '\0';
        if (sscanf(bitrate.c_str(), "%ld%c", &br, &unit) >= 1) {
            if (unit == 'M' || unit == 'm') br *= 1000000;
            else if (unit == 'K' || unit == 'k') br *= 1000;
            codec_ctx->bit_rate = br;
        }
    }

    // H.264 specific options
    if (avcodec->id == AV_CODEC_ID_H264) {
        av_opt_set(codec_ctx->priv_data, "preset", "medium", 0);
        av_opt_set(codec_ctx->priv_data, "crf", "23", 0);
    }

    if (fmt_ctx->oformat->flags & AVFMT_GLOBALHEADER) {
        codec_ctx->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    }

    // Open codec
    ret = avcodec_open2(codec_ctx, avcodec, nullptr);
    if (ret < 0) {
        char errbuf[128];
        av_strerror(ret, errbuf, sizeof(errbuf));
        std::cerr << "Could not open codec: " << errbuf << "\n";
        return false;
    }

    // Copy codec parameters to stream
    ret = avcodec_parameters_from_context(stream->codecpar, codec_ctx);
    if (ret < 0) {
        std::cerr << "Could not copy codec parameters\n";
        return false;
    }

    // Open output file
    if (!(fmt_ctx->oformat->flags & AVFMT_NOFILE)) {
        ret = avio_open(&fmt_ctx->pb, filename.c_str(), AVIO_FLAG_WRITE);
        if (ret < 0) {
            std::cerr << "Could not open output file: " << filename << "\n";
            return false;
        }
    }

    // Write header
    ret = avformat_write_header(fmt_ctx, nullptr);
    if (ret < 0) {
        std::cerr << "Could not write header\n";
        return false;
    }

    // Allocate frame
    frame = av_frame_alloc();
    if (!frame) {
        std::cerr << "Could not allocate frame\n";
        return false;
    }
    frame->format = AV_PIX_FMT_YUV420P;
    frame->width = width;
    frame->height = height;
    ret = av_frame_get_buffer(frame, 0);
    if (ret < 0) {
        std::cerr << "Could not allocate frame buffer\n";
        return false;
    }

    // Allocate packet
    pkt = av_packet_alloc();
    if (!pkt) {
        std::cerr << "Could not allocate packet\n";
        return false;
    }

    // Initialize colorspace converter
    sws_ctx = sws_getContext(width, height, AV_PIX_FMT_RGBA,
                              width, height, AV_PIX_FMT_YUV420P,
                              SWS_BILINEAR, nullptr, nullptr, nullptr);
    if (!sws_ctx) {
        std::cerr << "Could not initialize SWS context\n";
        return false;
    }

    opened_ = true;
    return true;
}

bool VideoEncoder::write_frame(const uint8_t* rgba_data) {
    if (!opened_) return false;

    auto* fmt_ctx = *reinterpret_cast<AVFormatContext* const*>(&fmt_ctx_);
    auto* codec_ctx = *reinterpret_cast<AVCodecContext* const*>(&codec_ctx_);
    auto* stream = *reinterpret_cast<AVStream* const*>(&stream_);
    auto* frame = *reinterpret_cast<AVFrame* const*>(&frame_);
    auto* pkt = *reinterpret_cast<AVPacket* const*>(&pkt_);
    auto* sws_ctx = *reinterpret_cast<SwsContext* const*>(&sws_ctx_);

    const uint8_t* src_data[1] = { rgba_data };
    int src_stride[1] = { width_ * 4 };

    int ret = av_frame_make_writable(frame);
    if (ret < 0) return false;

    sws_scale(sws_ctx, src_data, src_stride, 0, height_,
              frame->data, frame->linesize);

    frame->pts = pts_++;

    ret = avcodec_send_frame(codec_ctx, frame);
    if (ret < 0) return false;

    while (ret >= 0) {
        ret = avcodec_receive_packet(codec_ctx, pkt);
        if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) break;
        if (ret < 0) return false;

        av_packet_rescale_ts(pkt, codec_ctx->time_base, stream->time_base);
        pkt->stream_index = stream->index;
        av_interleaved_write_frame(fmt_ctx, pkt);
        av_packet_unref(pkt);
    }

    return true;
}

void VideoEncoder::close() {
    if (!opened_) return;

    auto*& fmt_ctx = *reinterpret_cast<AVFormatContext**>(&fmt_ctx_);
    auto*& codec_ctx = *reinterpret_cast<AVCodecContext**>(&codec_ctx_);
    auto*& stream = *reinterpret_cast<AVStream**>(&stream_);
    auto*& frame = *reinterpret_cast<AVFrame**>(&frame_);
    auto*& pkt = *reinterpret_cast<AVPacket**>(&pkt_);
    auto*& sws_ctx = *reinterpret_cast<SwsContext**>(&sws_ctx_);

    // Flush encoder
    if (codec_ctx) {
        avcodec_send_frame(codec_ctx, nullptr);
        while (true) {
            int ret = avcodec_receive_packet(codec_ctx, pkt);
            if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) break;
            if (ret < 0) break;
            av_packet_rescale_ts(pkt, codec_ctx->time_base, stream->time_base);
            pkt->stream_index = stream->index;
            av_interleaved_write_frame(fmt_ctx, pkt);
            av_packet_unref(pkt);
        }
    }

    if (fmt_ctx) {
        av_write_trailer(fmt_ctx);
    }

    if (sws_ctx) { sws_freeContext(sws_ctx); sws_ctx = nullptr; }
    if (frame) { av_frame_free(&frame); }
    if (pkt) { av_packet_free(&pkt); }
    if (codec_ctx) { avcodec_free_context(&codec_ctx); }
    if (fmt_ctx) {
        if (!(fmt_ctx->oformat->flags & AVFMT_NOFILE) && fmt_ctx->pb) {
            avio_closep(&fmt_ctx->pb);
        }
        avformat_free_context(fmt_ctx);
        fmt_ctx = nullptr;
    }

    opened_ = false;
}

} // namespace anybody
