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
        unsigned int pts;
        std::mutex mtx;
        bool end;
        std::condition_variable cnd_read;
        std::condition_variable cnd_write;

    public:
        Buffer();
        Buffer(unsigned int _size);
        void write(unsigned char *src, unsigned int _size, unsigned int _pts);
        void read(unsigned char *dst, unsigned int &);
        void stop();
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
        void end_encoding();
        // SwsContext* get_sws_ctx();
        // unsigned int get_HEIGTH();
        // unsigned int get_WIDTH();
        // AVFrame* get_frame();
    };
    class ScreenCaptureApi
    {
        Encoder enc;
        grabber framegrabber;
        Buffer buff;
        void onNewFrameCallBack(const SL::Screen_Capture::Image &img, const SL::Screen_Capture::Monitor &monitor);

    public:
        ScreenCaptureApi();
        void start_capturing();
        Encoder &get_encoder();
        Buffer &get_buffer();
    };
};