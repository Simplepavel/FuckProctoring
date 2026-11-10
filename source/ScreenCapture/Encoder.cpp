#include "ScreenCapture.hpp"

ScreenCapture::Encoder::Encoder(Buffer &buff, Queue<Packet> &quq) : buffer(buff), queue(quq), pts(0)
{
    codec = avcodec_find_encoder(AV_CODEC_ID_H264);
    pkt = av_packet_alloc();
    // SetUpSettings
    init();
    // Инициализация преобразователя коориднат
    sws_ctx = sws_getContext(
        WIDTH, HEIGHT, AV_PIX_FMT_BGRA,
        WIDTH, HEIGHT, AV_PIX_FMT_YUV420P,
        SWS_BILINEAR, nullptr, nullptr, nullptr);
}

void ScreenCapture::Encoder::init()
{
    c = avcodec_alloc_context3(codec);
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
    // Инициализация буффера для кадра
    frame = av_frame_alloc();
    frame->format = c->pix_fmt;
    frame->width = c->width;
    frame->height = c->height;
    ret = av_frame_get_buffer(frame, 0);
}

void ScreenCapture::Encoder::finit()
{
    av_frame_free(&frame);
    frame = nullptr;
    encode();
    avcodec_free_context(&c);
}

void ScreenCapture::Encoder::encode()
{
    int ret = avcodec_send_frame(c, frame);
    if (ret < 0)
    {
        std::cout << "Error sending frame to codec " << ret << '\n';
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
        unsigned int offset = buffer.get_write();
        unsigned int bytes = buffer.write(pkt->data, pkt->size);
        if (bytes > 0)
        {
            Packet new_packet;
            new_packet.buffer = &buffer;
            new_packet.size = pkt->size;
            new_packet.offset = offset;
            std::cout << "Write frame # " << pkt->pts << '\n';
            queue.push(new_packet);
        }
        av_packet_unref(pkt);
        // // new_packet.start = buffer.get_size();
        // new_packet.size = pkt->size;
        // buffer.write(pkt->data, pkt->size);
        // frame_queue.push(new_packet);
    }
}

void ScreenCapture::Encoder::flush()
{
    finit();
    init();
    pts = 0;
}

ScreenCapture::Encoder::~Encoder()
{
    av_packet_free(&pkt);
    sws_free_context(&sws_ctx);
}
