#pragma once

#include <cstddef>
#include <cstdint>

class ITape {
public:
    virtual ~ITape() = default;
    virtual bool read(std::int32_t& value) = 0;
    virtual bool write(std::int32_t value) = 0;
    virtual void rewind() = 0;
    virtual bool shift_forward() = 0;
    virtual bool shift_backward() = 0;
    virtual std::size_t position() const = 0;
    virtual std::size_t element_count() const = 0;
};
