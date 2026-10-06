#include "ScreenCapture.hpp"

ScreenCapture::Buffer::Buffer() : size(0), data(nullptr), end(false)
{
}

ScreenCapture::Buffer::Buffer(unsigned int _size) : size(0), data(std::make_unique<unsigned char[]>(_size)), end(false)
{
}

void ScreenCapture::Buffer::write(unsigned char *src, unsigned int _size, unsigned int _pts)
{
    std::unique_lock<std::mutex> lock(mtx);
    cnd_read.wait(lock, [this]()
                  { return size == 0 || end; });
    if (end)
    {
        return;
    }
    pts = _pts; // запоминаем номер текущего frame
    std::cout << "Frame number " << pts << " has been written\n";
    memcpy(data.get() + size, src, _size);
    size += _size;
    cnd_write.notify_one();
}

void ScreenCapture::Buffer::read(unsigned char *dst, unsigned int &_pts)
{
    std::unique_lock<std::mutex> lock(mtx);
    cnd_write.wait(lock, [this]()
                   { return size > 0; });
    _pts = pts;
    memcpy(dst, data.get(), size);
    size = 0;
    cnd_read.notify_one();
}

void ScreenCapture::Buffer::stop()
{
    std::lock_guard<std::mutex> lock(mtx);
    end = true;
}