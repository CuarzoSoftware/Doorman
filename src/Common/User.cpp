#include <Common/User.h>
#include <pwd.h>
#include <unistd.h>

namespace fs = std::filesystem;

User User::Current() noexcept
{
    User user;
    user.uid = getuid();

    if (const passwd *pw { getpwuid(user.uid) })
    {
        user.name = pw->pw_name ? pw->pw_name : "";
        user.home = pw->pw_dir ? pw->pw_dir : "";

        // GECOS: "Full Name,room,phone,..."
        if (pw->pw_gecos)
        {
            user.realName = pw->pw_gecos;

            if (const auto comma { user.realName.find(',') }; comma != std::string::npos)
                user.realName.resize(comma);
        }
    }

    if (user.realName.empty())
        user.realName = user.name;

    return user;
}

fs::path User::avatarPath() const noexcept
{
    std::error_code ec;

    if (!name.empty())
        if (const fs::path p { fs::path("/var/lib/AccountsService/icons") / name }; fs::is_regular_file(p, ec))
            return p;

    if (!home.empty())
        if (const fs::path p { home / ".face" }; fs::is_regular_file(p, ec))
            return p;

    return {};
}
