#ifndef ERRORS_H
#define ERRORS_H

#include <stdexcept>
#include <string>

class AppError : public std::runtime_error {
public:
    AppError(int exitCode, const std::string &message)
        : std::runtime_error(message), m_exitCode(exitCode) {}

    int exitCode() const noexcept { return m_exitCode; }

private:
    int m_exitCode;
};

class UsageError : public AppError {
public:
    explicit UsageError(const std::string &message)
        : AppError(1, message) {}
};

class IoError : public AppError {
public:
    explicit IoError(const std::string &message)
        : AppError(2, message) {}
};

class CryptoError : public AppError {
public:
    explicit CryptoError(const std::string &message)
        : AppError(3, message) {}
};

#endif // ERRORS_H
