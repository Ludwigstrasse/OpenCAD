#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace opencad::base {

enum class StatusCode : std::uint32_t {
    Ok = 0,

    InvalidArgument,
    NotFound,
    AlreadyExists,
    IoError,
    ParseError,
    CorruptData,

    Unsupported,
    InternalError,
};

class Status final {
public:
    static Status Ok() { return Status(StatusCode::Ok, {}); }

    Status() = default;
    Status(StatusCode c, std::string msg);

    [[nodiscard]] bool ok() const { return _code == StatusCode::Ok; }
    [[nodiscard]] StatusCode code() const { return _code; }
    [[nodiscard]] const std::string& message() const { return _message; }

    [[nodiscard]] std::string toString() const;

private:
    StatusCode _code{StatusCode::Ok};
    std::string _message;
};

template <class T>
class Result final {
public:
    Result(T v) : _value(std::move(v)), _status(Status::Ok()), _hasValue(true) {}
    Result(Status s) : _status(std::move(s)), _hasValue(false) {}

    [[nodiscard]] bool ok() const { return _status.ok(); }
    [[nodiscard]] const Status& status() const { return _status; }

    [[nodiscard]] T& value() & { return _value; }
    [[nodiscard]] const T& value() const & { return _value; }
    [[nodiscard]] T&& value() && { return std::move(_value); }

private:
    T _value{};
    Status _status{};
    bool _hasValue{false};
};

} // namespace opencad::base
