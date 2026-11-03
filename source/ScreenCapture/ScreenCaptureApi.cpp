#include "ScreenCapture.hpp"

ScreenCapture::ScreenCaptureApi::ScreenCaptureApi()
{
}

void ScreenCapture::ScreenCaptureApi::start_capturing()
{
    framegrabber = SL::Screen_Capture::CreateCaptureConfiguration([]()
                                                                  { return SL::Screen_Capture::GetMonitors(); })
                       ->onNewFrame([this](const SL::Screen_Capture::Image &img, const SL::Screen_Capture::Monitor &monitor)
                                    { onNewFrameCallBack(img, monitor); })
                       ->start_capturing(); // первый поток
    framegrabber->setFrameChangeInterval(std::chrono::milliseconds(40));
}
void ScreenCapture::ScreenCaptureApi::onNewFrameCallBack(const SL::Screen_Capture::Image &img, const SL::Screen_Capture::Monitor &monitor)
{
    const unsigned char *input = reinterpret_cast<const unsigned char *>(img.Data); // просто поток байт
    int srclinesize[] = {img.RowStrideInBytes};
    int ret = sws_scale(enc.sws_ctx, (const std::uint8_t *const *)&input, srclinesize, 0, enc.HEIGHT, enc.frame->data, enc.frame->linesize);
    enc.encode();
    // // if (count > 0) // если хоть что то записали
    // // {
    // // }
}
ScreenCapture::Encoder &ScreenCapture::ScreenCaptureApi::get_encoder()
{
    return enc;
};

// ScreenCapture::Buffer &ScreenCapture::ScreenCaptureApi::get_buffer()
// {
//     return buff;
// }
