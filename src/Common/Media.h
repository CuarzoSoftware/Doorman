#ifndef DOORMAN_MEDIA_H
#define DOORMAN_MEDIA_H

#include <CZ/Core/CZObject.h>
#include <CZ/Core/CZBusWorker.h>
#include <memory>
#include <vector>
#include <mutex>

/**
 * @brief Silences the session while it's locked.
 *
 * silence() pauses the media players that are playing (MPRIS: browsers' videos, music and video
 * players...), then mutes the audio streams still playing (apps without MPRIS, games...).
 * restore() unmutes those streams (the paused players stay paused, like macOS). Done off the main
 * thread (a player may be slow to answer).
 */
class Media final : public CZ::CZObject
{
public:
    Media() noexcept;
    ~Media() noexcept;

    void silence() noexcept;

    /// Unmutes the streams silence() muted (waits for it if it's still running). Also on destruction.
    void restore() noexcept;

private:
    struct Shared
    {
        std::mutex mutex;
        std::vector<CZ::UInt32> muted; // pactl sink input indexes
    };

    std::shared_ptr<Shared> m_shared;
    std::unique_ptr<CZ::CZBusWorker> m_worker; // While silenced
};

#endif // DOORMAN_MEDIA_H
