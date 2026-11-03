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
#include <QObject>
#include <queue>

#include <memory>
#include <atomic>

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
        std::atomic<unsigned int> read_ptr;
        std::unique_ptr<unsigned char[]> data;
        unsigned int capacity;

    public:
        Buffer();
        Buffer(unsigned int _size);
        unsigned int write(unsigned char *src, unsigned int _size);
        unsigned int read(unsigned char *dst, unsigned int offset, unsigned int _size);
        unsigned int get_write();
        unsigned int get_capacity();
    };
    struct Packet
    {
        Buffer *buffer;
        unsigned int offset; // начало участка чтения
        unsigned int size;   // длина участнка
    };
    template <typename T>
    class Queue
    {
        std::mutex mtx;
        std::condition_variable cond;
        std::queue<T> data;

    public:
        void push(const T &value)
        {
            std::lock_guard<std::mutex> lock(mtx);
            data.push(value);
            cond.notify_one();
        }
        void pop_or_wait(T &value)
        {
            std::unique_lock<std::mutex> lock(mtx);
            cond.wait(lock, [this]()
                      { return !data.empty(); });
            value = data.front();
            data.pop();
        }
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
        Queue<Packet> frame_queue;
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