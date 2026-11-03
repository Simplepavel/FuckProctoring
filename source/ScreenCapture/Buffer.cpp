#include "ScreenCapture.hpp"

ScreenCapture::Buffer::Buffer() : write_ptr(0), read_ptr(0), capacity(1024)
{
    data = std::make_unique<unsigned char[]>(capacity + 1);
    memset(data.get(), 0, capacity + 1);
}

ScreenCapture::Buffer::Buffer(unsigned int _cap) : write_ptr(0), read_ptr(0), capacity(_cap)
{
    data = std::make_unique<unsigned char[]>(capacity + 1);
    memset(data.get(), 0, capacity + 1);
}

bool ScreenCapture::Buffer::write(unsigned char *src, unsigned int _size) // записали или нет результат
{
    if (write_ptr + _size >= capacity) // записывать некуда
    {
        unsigned int num = capacity - write_ptr;
        memcpy(data.get() + write_ptr, src, num);
        _size -= num;
        write_ptr = 0;
        if (write_ptr + _size < read_ptr)
        {
            memcpy(data.get() + write_ptr, src + num, _size);
            write_ptr += _size;
            if (num > 0)
                data[capacity] = 1;
            return true;
        }
        else
        {
            return false;
        }
    }
    memcpy(data.get() + write_ptr, src, _size);
    write_ptr += _size;
    return true;
}

unsigned int ScreenCapture::Buffer::read(unsigned char *dst, unsigned int _size)
{
    if (read_ptr + _size >= capacity)
    {
        unsigned int num = capacity - read_ptr;
        memcpy(dst, data.get() + read_ptr, num);
        _size -= num;
        read_ptr = 0;
        memcpy(dst + num, data.get() + read_ptr, _size);
        data[capacity] = 0;
    }
    else
    {
        memcpy(dst, data.get() + read_ptr, _size);
        read_ptr += _size;
    }
    return _size;
}

// unsigned int ScreenCapture::Buffer::get_size()
// {
//     return size;
// }

// unsigned int ScreenCapture::Buffer::get_capacity()
// {
//     return capacity;
// }
