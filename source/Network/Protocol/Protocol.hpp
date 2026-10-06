
#ifndef PROTOCOL
#define PROTOCOL

#include <cstdint>
#include <winsock2.h>
#include <iostream>
enum DataType : uint8_t // что передали какой тип данный содержится в данных
{
    NONE,
    ACCEPT,
    TEXT,

    STREAM_START,  // клиент принимает сигнал stream_start
    STREAM_ACCEPT, // сервер принимает сигнал stream_accept

    FRAME_CHUNK, // CHUNK пока равен 128
};

struct Mark1
{
    DataType type;   // тип данных
    char *data;      // данные
    uint32_t length; // длина полезных данных
    bool own;

    char *serialize() const;
    uint32_t capacity() const;
    uint32_t fullsize() const;
    static Mark1 deserialize(char *buffer);

    Mark1();
    Mark1(const Mark1 &);
    Mark1 &operator=(const Mark1 &);
    Mark1(Mark1 &&);
    Mark1 &operator=(Mark1 &&);
    ~Mark1();
};

#endif