#include "ScreenCapture.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <cstdlib>
#include <string>
#include <fstream>
#include <iostream>
// #include <condition_variable>
// #include <mutex>
#include <QObject>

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
        unsigned int size;
        std::unique_ptr<unsigned char[]> data;
        unsigned int capacity;
        unsigned int count; // число frame'ов переменного размера

    public:
        Buffer();
        Buffer(unsigned int _size);
        void write(unsigned char *src, unsigned int _size);
        unsigned int read(unsigned char *dst);
        unsigned int get_capacity();
        // void stop();
    };
    class Encoder
    {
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

        Buffer *buffer;
        unsigned int pts;

    public:
        Encoder();
        ~Encoder();
        void start_encoding(Buffer *buff);
        void encode(unsigned char *input, int RowStride, bool flash);
    };
    class ScreenCaptureApi : public QObject
    {
        Q_OBJECT

        Encoder enc;
        grabber framegrabber;
        Buffer buff;
        


        void onNewFrameCallBack(const SL::Screen_Capture::Image &img, const SL::Screen_Capture::Monitor &monitor, unsigned char *output);
    signals:
        void frame_ready(unsigned int);

    public:
        ScreenCaptureApi();
        void start_capturing(unsigned char *);
        Encoder &get_encoder();
        Buffer &get_buffer();
    };
};
#endif