#ifndef USAGEERROR_H
#define USAGEERROR_H

#include <string>
#include "errors.h"

class UsageError : public AppError {
public:
    explicit UsageError(const std::string &m) : AppError(ExitCode::Usage, m) {}
};

#endif // USAGEERROR_H
