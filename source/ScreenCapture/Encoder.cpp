#include "ScreenCapture.hpp"

ScreenCapture::Encoder::Encoder() : buffer(1920 * 1080)
{
    pts = 0;
    codec = avcodec_find_encoder(AV_CODEC_ID_H264);
    if (!codec)
    {
        std::cout << "Codec doesn't allocate\n";
        exit(1);
    }
    c = avcodec_alloc_context3(codec);

    if (!c)
    {
        std::cout << "CodecContext doesn't allocate\n";
        exit(1);
    }

    pkt = av_packet_alloc();

    if (!pkt)
    {
        exit(1);
    }

    // SetUpSettings
    c->bit_rate = 400000;
    c->width = WIDTH;
    c->height = HEIGHT;
    c->time_base = (AVRational){1, 25};
    c->framerate = (AVRational){25, 1};

    c->gop_size = 12;
    c->max_b_frames = 1;
    c->pix_fmt = AV_PIX_FMT_YUV420P;

    if (codec->id == AV_CODEC_ID_H264)
        av_opt_set(c->priv_data, "preset", "slow", 0);

    // Инициализация полей кодека через AVCodecContext
    ret = avcodec_open2(c, codec, nullptr);

    if (ret < 0)
    {
        std::cout << "Could not open codec\n";
        exit(1);
    }

    // Инициализация буффера для кадра
    frame = av_frame_alloc();

    if (!frame)
    {
        std::cout << "Could not open video frame\n";
        exit(1);
    }

    frame->format = c->pix_fmt;
    frame->width = c->width;
    frame->height = c->height;

    ret = av_frame_get_buffer(frame, 0);

    if (ret < 0)
    {
        std::cout << "Could not allocate the video frame\n";
        exit(1);
    }

    // Инициализация преобразователя коориднат
    sws_ctx = sws_getContext(
        WIDTH, HEIGHT, AV_PIX_FMT_BGRA,
        WIDTH, HEIGHT, AV_PIX_FMT_YUV420P,
        SWS_BILINEAR, nullptr, nullptr, nullptr);

    if (!sws_ctx)
    {
        std::cout << "Can not allocate sws context\n";
        exit(1);
    }
}

// void ScreenCapture::Encoder::start_encoding(Buffer *dst)
// {
//     buffer = dst;
//     pts = 0;
// }

// void ScreenCapture::Encoder::end_encoding()
// {
//     if (buffer != nullptr)
//     {
//         buffer->stop();
//         // buffer = nullptr;
//     }
// }

void ScreenCapture::Encoder::encode()
{
    int ret = avcodec_send_frame(c, frame);
    if (ret < 0)
    {
        std::cout << "Error sending frame to codec\n";
        return;
    }

    while (ret >= 0)
    {
        ret = avcodec_receive_packet(c, pkt);
        if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF)
        {
            return;
        }
        else if (ret < 0)
        {
            return;
        }
        Packet new_packet;
        new_packet.buffer = &buffer;
        // // new_packet.start = buffer.get_size();
        // new_packet.size = pkt->size;
        // buffer.write(pkt->data, pkt->size);
        // frame_queue.push(new_packet);
    }
}

ScreenCapture::Encoder::~Encoder()
{
    avcodec_free_context(&c);
    av_frame_free(&frame);
    av_packet_free(&pkt);
    sws_free_context(&sws_ctx);
}
