#include "ScreenCapture.hpp"

void ScreenCapture::Queue::push(const Bound &value)
{
    std::lock_guard<std::mutex> lock(mtx);
    bounds.push(value);
    cond.notify_one();
}

void ScreenCapture::Queue::pop_or_wait(Bound &value)
{
    std::unique_lock<std::mutex> lock(mtx);
    cond.wait(lock, [this]()
              { return !bounds.empty(); });
    value = bounds.front();
    bounds.pop();
}
