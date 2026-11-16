#include <Common/Log.h>

using namespace CZ;

const CZLogger &DoormanLogger() noexcept
{
    static CZLogger logger { "Doorman", "CZ_DOORMAN_LOG_LEVEL" };
    return logger;
}
