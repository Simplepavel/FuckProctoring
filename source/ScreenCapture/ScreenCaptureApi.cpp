#include "ScreenCapture.hpp"

ScreenCapture::ScreenCaptureApi::ScreenCaptureApi() : buff(1080 * 1920), read_flag(true)
{
}

void ScreenCapture::ScreenCaptureApi::start_capturing(unsigned char *output)
{
    framegrabber = SL::Screen_Capture::CreateCaptureConfiguration([]()
                                                                  { return SL::Screen_Capture::GetMonitors(); })
                       ->onNewFrame([this, output](const SL::Screen_Capture::Image &img, const SL::Screen_Capture::Monitor &monitor)
                                    { onNewFrameCallBack(img, monitor, output); })
                       ->start_capturing(); // первый поток
    framegrabber->setFrameChangeInterval(std::chrono::milliseconds(40));
}

void ScreenCapture::ScreenCaptureApi::onNewFrameCallBack(const SL::Screen_Capture::Image &img, const SL::Screen_Capture::Monitor &monitor, unsigned char *output)
{
    const unsigned char *source = reinterpret_cast<const unsigned char *>(img.Data); // просто поток байт
    enc.encode(const_cast<unsigned char *>(source), img.RowStrideInBytes, false);
    
    // if (read_flag.load())
    // {
    //     unsigned int outsize = buff.read(output);
    //     if (outsize > 0)
    //     {
    //         emit frame_ready(outsize);
    //     }
    // }
}

ScreenCapture::Encoder &ScreenCapture::ScreenCaptureApi::get_encoder()
{
    return enc;
};
ScreenCapture::Buffer &ScreenCapture::ScreenCaptureApi::get_buffer()
{
    return buff;
}

std::atomic<bool> &ScreenCapture::ScreenCaptureApi::get_atomic()
{
    return read_flag;
}