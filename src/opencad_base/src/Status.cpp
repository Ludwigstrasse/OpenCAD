#include <opencad/base/Status.h>

namespace opencad::base {

Status::Status(StatusCode c, std::string msg) : _code(c), _message(std::move(msg)) {}

std::string Status::toString() const
{
    if (ok())
        return "Ok";
    return std::to_string(static_cast<std::uint32_t>(_code)) + ":" + _message;
}

} // namespace opencad::base
