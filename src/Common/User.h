#ifndef DOORMAN_USER_H
#define DOORMAN_USER_H

#include <filesystem>
#include <string>
#include <sys/types.h>

/// The user running the process.
struct User
{
    static User Current() noexcept;

    uid_t uid { 0 };
    std::string name;     ///< Login name
    std::string realName; ///< Full name (GECOS), the login name if unset
    std::filesystem::path home;

    /**
     * @brief The user's picture: AccountsService's (/var/lib/AccountsService/icons/<name>), else
     *        ~/.face. Empty if none.
     */
    std::filesystem::path avatarPath() const noexcept;
};

#endif // DOORMAN_USER_H
