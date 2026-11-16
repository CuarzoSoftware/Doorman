#ifndef DOORMAN_LOG_H
#define DOORMAN_LOG_H

#include <CZ/Core/CZLogger.h>

#define Log DoormanLogger()

const CZ::CZLogger &DoormanLogger() noexcept;

#endif // DOORMAN_LOG_H
