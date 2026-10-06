#include "ScreenCapture.hpp"

ScreenCapture::ScreenCaptureApi::ScreenCaptureApi() : buff(1080 * 1920)
{
}

void ScreenCapture::ScreenCaptureApi::start_capturing()
{
    framegrabber = SL::Screen_Capture::CreateCaptureConfiguration([]()
                                                                  { return SL::Screen_Capture::GetMonitors(); })
                       ->onNewFrame([&](const SL::Screen_Capture::Image &img, const SL::Screen_Capture::Monitor &monitor)
                                    { onNewFrameCallBack(img, monitor); })
                       ->start_capturing(); // первый поток

    framegrabber->setFrameChangeInterval(std::chrono::milliseconds(40));
}

void ScreenCapture::ScreenCaptureApi::onNewFrameCallBack(const SL::Screen_Capture::Image &img, const SL::Screen_Capture::Monitor &monitor)
{

    const unsigned char *source = reinterpret_cast<const unsigned char *>(img.Data); // просто поток байт
    enc.encode(const_cast<unsigned char *>(source), img.RowStrideInBytes, false);
}

ScreenCapture::Encoder &ScreenCapture::ScreenCaptureApi::get_encoder()
{
    return enc;
};
ScreenCapture::Buffer &ScreenCapture::ScreenCaptureApi::get_buffer()
{
    return buff;
}