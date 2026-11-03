#include "ScreenCapture.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <cstdlib>
#include <string>
#include <fstream>
#include <iostream>
#include <condition_variable>
#include <mutex>
#include <memory>
#include <QObject>
#include <queue>

#ifndef CAPTURE
#define CAPTURE

typedef std::shared_ptr<SL::Screen_Capture::IScreenCaptureManager> grabber;

extern "C"
{
#include <libavcodec/avcodec.h>
#include <libavutil/opt.h>
#include <libavutil/imgutils.h>
#include <libswscale/swscale.h>
#include <libavformat/avformat.h>
}

namespace ScreenCapture
{

    class Buffer
    {
        unsigned int write_ptr;
        unsigned int read_ptr;
        std::unique_ptr<unsigned char[]> data;
        unsigned int capacity;

    public:
        Buffer();
        Buffer(unsigned int _size);
        bool write(unsigned char *src, unsigned int _size);
        unsigned int read(unsigned char *dst, unsigned int _size);
        unsigned int get_size();
        unsigned int get_capacity();
    };

    struct Packet
    {
        Buffer *buffer;
        unsigned int start;
        unsigned int size;
    };

    class Queue
    {
        std::mutex mtx;
        std::condition_variable cond;
        std::queue<Packet> bounds;

    public:
        void push(const Packet &value);
        void pop_or_wait(Packet &value);
    };

    class Encoder
    {
    public:
        unsigned int HEIGHT = 1080;
        unsigned int WIDTH = 1920;
        int ret;
        AVCodecContext *c;
        const AVCodec *codec;
        AVFrame *frame;
        AVPacket *pkt;
        std::uint8_t endcode[4] = {0, 0, 1, 0xb7};

        // Преобразование colorspace
        SwsContext *sws_ctx;
        unsigned int pts;

        // Общий буфер и очередь готовых кадров
        Buffer buffer;
        Queue frame_queue;
        Encoder();
        ~Encoder();
        void encode();
        // void encode(unsigned char *input, unsigned char *output, int RowStride, bool flash);
    };
    class ScreenCaptureApi : public QObject
    {
        Q_OBJECT

        Encoder enc;
        grabber framegrabber;

        void onNewFrameCallBack(const SL::Screen_Capture::Image &img, const SL::Screen_Capture::Monitor &monitor);
    signals:
        void frame_ready(unsigned int);

    public:
        ScreenCaptureApi();
        void start_capturing();
        Encoder &get_encoder();
        Buffer &get_buffer();
    };
};
#endif