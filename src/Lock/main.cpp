#include <Lock/Lock.h>
#include <Common/Log.h>

int main()
{
    // First: Lock's members (animations, event sources) need its CZCore
    auto marco { MApp::Make() };

    if (!marco)
    {
        Log(CZFatal, CZLN, "Can't connect to the compositor");
        return 1;
    }

    Lock lock(marco);
    return lock.run();
}
