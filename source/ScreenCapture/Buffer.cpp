#include "ScreenCapture.hpp"

ScreenCapture::Buffer::Buffer() : size(0), capacity(1024), count(0)
{
    data = std::make_unique<unsigned char[]>(capacity);
}

ScreenCapture::Buffer::Buffer(unsigned int _size) : size(0), capacity(_size), count(0)
{
    data = std::make_unique<unsigned char[]>(capacity);
}

void ScreenCapture::Buffer::write(unsigned char *src, unsigned int _size)
{
    std::cout << "write " << count << '\n';
    if (size + _size >= capacity) // записывать некуда
    {
        return;
    }
    if (_size > 0)
    {
        memcpy(data.get() + size, src, _size);
        ++count;
        size += _size;
    }
}

unsigned int ScreenCapture::Buffer::read(unsigned char *dst)
{
    if (size == 0) // читать нечего
    {
        return 0;
    }
    if (count == 128)
    {
        memcpy(dst, data.get(), size);
        count = 0;
        unsigned int result = size;
        size = 0;
        return result;
    }
    return 0;
}

unsigned int ScreenCapture::Buffer::get_capacity()
{
    return capacity;
}
