#include "ScreenCapture.hpp"
#include <thread>
#include <chrono>
ScreenCapture::Buffer::Buffer() : write_ptr(0), read_ptr(0), capacity(1024)
{
    data = std::make_unique<unsigned char[]>(capacity);
}

ScreenCapture::Buffer::Buffer(unsigned int _cap) : write_ptr(0), read_ptr(0), capacity(_cap)
{
    data = std::make_unique<unsigned char[]>(capacity);
}

unsigned int ScreenCapture::Buffer::write(unsigned char *src, unsigned int _size) // записали или нет результат
{
    if (write_ptr + _size <= capacity)
    {
        memcpy(data.get() + write_ptr, src, _size);
        write_ptr += _size;
        return _size;
    }
    if (read_ptr == write_ptr)
    {
        write_ptr = 0;
        read_ptr = capacity + 1;
    }
    return 0;
}

unsigned int ScreenCapture::Buffer::read(unsigned char *dst, unsigned int offset, unsigned int _size)
{
    read_ptr = offset;
    memcpy(dst, data.get() + offset, _size);
    read_ptr += _size;
    return _size;
}

unsigned int ScreenCapture::Buffer::get_write()
{
    return write_ptr;
}

unsigned int ScreenCapture::Buffer::get_capacity()
{
    return capacity;
}

void ScreenCapture::Buffer::reset()
{
    read_ptr = 0;
    write_ptr = 0;
}
