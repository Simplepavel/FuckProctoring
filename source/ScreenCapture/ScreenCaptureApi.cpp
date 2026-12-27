#include "ScreenCapture.hpp"

ScreenCapture::ScreenCaptureApi::ScreenCaptureApi() : is_capting(false), buffer(1920 * 1080), enc(buffer, queue)
{
}
void ScreenCapture::ScreenCaptureApi::start_capturing()
{
    if (is_capting) // уже записываем
    {
        return;
    }
    is_capting = true;
    queue.reset_flag(false);
    framegrabber = SL::Screen_Capture::CreateCaptureConfiguration([]()
                                                                  { return SL::Screen_Capture::GetMonitors(); })
                       ->onNewFrame([this](const SL::Screen_Capture::Image &img, const SL::Screen_Capture::Monitor &monitor)
                                    { onNewFrameCallBack(img, monitor); })
                       ->start_capturing(); // первый поток
    framegrabber->setFrameChangeInterval(std::chrono::milliseconds(40));
}
void ScreenCapture::ScreenCaptureApi::stop_capturing()
{
    if (is_capting)
    {
        framegrabber = nullptr;
        queue.reset_flag(true); // остановка читающего потока
        buffer.reset();
        enc.flush();
        is_capting = false;
    }
}
void ScreenCapture::ScreenCaptureApi::onNewFrameCallBack(const SL::Screen_Capture::Image &img, const SL::Screen_Capture::Monitor &monitor)
{
    const unsigned char *input = reinterpret_cast<const unsigned char *>(img.Data); // просто поток байт
    int srclinesize[] = {img.RowStrideInBytes};
    sws_scale(enc.sws_ctx, (const std::uint8_t *const *)&input, srclinesize, 0, enc.HEIGHT, enc.frame->data, enc.frame->linesize);
    enc.frame->pts = enc.pts;
    enc.encode();
    ++enc.pts;
}

ScreenCapture::Encoder &ScreenCapture::ScreenCaptureApi::get_encoder()
{
    return enc;
};
ScreenCapture::Queue<ScreenCapture::Packet> &ScreenCapture::ScreenCaptureApi::get_queue() { return queue; }
ScreenCapture::Buffer &ScreenCapture::ScreenCaptureApi::get_buffer()
{
    return buffer;
}
bool ScreenCapture::ScreenCaptureApi::is_streaming() { return is_capting; }