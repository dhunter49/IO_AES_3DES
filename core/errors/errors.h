#ifndef ERRORS_H
#define ERRORS_H

#include <stdexcept>
#include <string>

enum class ExitCode : int {
    Ok     = 0,
    Usage  = 1,
    Io     = 2,
    Crypto = 3,
    Unexpected = 70   // uncaught std::exception
};

class AppError : public std::runtime_error {
public:
    AppError(ExitCode code, const std::string &message)
        : std::runtime_error(message), m_code(code) {}

    ExitCode code() const noexcept { return m_code; }
    int exitCode() const noexcept { return static_cast<int>(m_code); }

private:
    ExitCode m_code;
};

class IoError : public AppError {
public:
    explicit IoError(const std::string &m) : AppError(ExitCode::Io, m) {}
};

class CryptoError : public AppError {
public:
    explicit CryptoError(const std::string &m) : AppError(ExitCode::Crypto, m) {}
};

#endif // ERRORS_H