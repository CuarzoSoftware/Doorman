#include <Common/Media.h>
#include <Common/Log.h>
#include <systemd/sd-bus.h>
#include <cstring>
#include <cstdlib>
#include <fcntl.h>
#include <spawn.h>
#include <sstream>
#include <string>
#include <sys/wait.h>
#include <unistd.h>

using namespace CZ;

extern char **environ;

static constexpr const char *MprisPrefix { "org.mpris.MediaPlayer2." };
static constexpr const char *MprisPath { "/org/mpris/MediaPlayer2" };
static constexpr const char *MprisPlayer { "org.mpris.MediaPlayer2.Player" };

// Runs a command (C locale) and waits for it. Its stdout, empty if it failed.
static std::string Run(const std::vector<std::string> &args) noexcept
{
    std::vector<char*> argv;

    for (const auto &a : args)
        argv.push_back(const_cast<char*>(a.c_str()));

    argv.push_back(nullptr);

    std::vector<char*> env;

    for (char **e = environ; *e; e++)
        if (strncmp(*e, "LC_ALL=", 7) != 0)
            env.push_back(*e);

    env.push_back(const_cast<char*>("LC_ALL=C"));
    env.push_back(nullptr);

    int fds[2];

    if (pipe2(fds, O_CLOEXEC) != 0)
        return {};

    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_addopen(&actions, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
    posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0);
    posix_spawn_file_actions_adddup2(&actions, fds[1], STDOUT_FILENO);
    pid_t pid;
    const int ret { posix_spawnp(&pid, argv[0], &actions, nullptr, argv.data(), env.data()) };
    posix_spawn_file_actions_destroy(&actions);
    close(fds[1]);

    if (ret != 0)
    {
        close(fds[0]);
        return {};
    }

    std::string out;
    char buf[4096];
    ssize_t n;

    while ((n = read(fds[0], buf, sizeof(buf))) > 0)
        out.append(buf, size_t(n));

    close(fds[0]);
    int status;
    waitpid(pid, &status, 0);
    return out;
}

// Pauses the MPRIS players that are playing. The number paused.
static int PausePlayers(sd_bus *bus) noexcept
{
    char **names {};
    int paused { 0 };

    if (!bus || sd_bus_list_names(bus, &names, nullptr) < 0 || !names)
        return 0;

    for (char **name = names; *name; name++)
    {
        if (strncmp(*name, MprisPrefix, strlen(MprisPrefix)) == 0)
        {
            char *status {};

            if (sd_bus_get_property_string(bus, *name, MprisPath, MprisPlayer, "PlaybackStatus", nullptr, &status) >= 0 &&
                status && strcmp(status, "Playing") == 0 &&
                sd_bus_call_method(bus, *name, MprisPath, MprisPlayer, "Pause", nullptr, nullptr, "") >= 0)
            {
                Log(CZInfo, CZLN, "Paused {}", *name);
                paused++;
            }

            free(status);
        }

        free(*name);
    }

    free(names);
    return paused;
}

// Mutes the sink inputs (app streams) that are playing: not paused (corked) nor muted by the user.
// Their indexes.
static std::vector<UInt32> MuteStreams() noexcept
{
    // Sink Input #437 / Corked: no / Mute: no
    std::istringstream in { Run({ "pactl", "list", "sink-inputs" }) };
    std::string line;
    std::vector<UInt32> muted;
    Int64 index { -1 };
    bool corked { false };

    while (std::getline(in, line))
    {
        if (line.rfind("Sink Input #", 0) == 0)
        {
            index = std::atoll(line.c_str() + 12);
            corked = false;
            continue;
        }

        const auto key { line.find_first_not_of(" \t") };

        if (key == std::string::npos || index < 0)
            continue;

        if (line.compare(key, 8, "Corked: ") == 0)
            corked = line.compare(key + 8, 3, "yes") == 0;
        else if (line.compare(key, 6, "Mute: ") == 0)
        {
            if (!corked && line.compare(key + 6, 2, "no") == 0)
            {
                Run({ "pactl", "set-sink-input-mute", std::to_string(index), "1" });
                muted.push_back(UInt32(index));
            }

            index = -1; // Its other properties don't matter
        }
    }

    return muted;
}

Media::Media() noexcept : m_shared(std::make_shared<Shared>()) {}

Media::~Media() noexcept
{
    restore();
}

void Media::silence() noexcept
{
    if (m_worker)
        return;

    m_worker = std::make_unique<CZBusWorker>(CZBusWorker::User, 500);

    // Off the main thread: what it mutes goes to m_shared (the worker may be destroyed before its
    // completion runs, see restore())
    m_worker->run([shared = m_shared](sd_bus *bus) -> std::function<void()> {
        // The players stop their streams: nothing left to mute for them
        if (PausePlayers(bus) > 0)
            usleep(300 * 1000);

        auto muted { MuteStreams() };

        if (!muted.empty())
            Log(CZInfo, CZLN, "Muted {} audio stream(s) while locked", muted.size());

        std::lock_guard lock { shared->mutex };
        shared->muted.insert(shared->muted.end(), muted.begin(), muted.end());
        return {};
    });
}

void Media::restore() noexcept
{
    // Waits for silence() if it's still running
    m_worker.reset();

    std::vector<UInt32> muted;

    {
        std::lock_guard lock { m_shared->mutex };
        muted.swap(m_shared->muted);
    }

    // Unmuted even if they're gone (pactl just fails): stream restore may remember the mute per app
    for (UInt32 index : muted)
        Run({ "pactl", "set-sink-input-mute", std::to_string(index), "0" });
}
