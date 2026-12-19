# Doorman

> This project is part of the [Cuarzo Framework](https://cuarzosoftware.github.io/CuarzoSoftware/). Follow the instructions there to build and install it.

Cuarzo's login greeter and lock screen. Only the lock screen is implemented for now.

## cz-doorman-lock

Locks the session until the user's password is typed, using the `ext-session-lock-v1` protocol
(through Marco's `MSessionLockManager`). The compositor must support it and expose it to the client.

- Every screen shows the desktop background chosen in Desk (`~/.config/cz-desk/desk.conf`), and
  the primary screen (the one at 0,0) also shows the user's picture in a round frame, their name
  and the password field. Typing on any screen types the password.
- Once locked, the background blurs in and fades in. When the password is right, it blurs out and
  fades out, and then the session is unlocked.
- The user's picture comes from AccountsService (`/var/lib/AccountsService/icons/<user>`) or
  `~/.face`.
- Keys: Enter checks the password, Backspace deletes the last character, Escape, Ctrl+U or
  Ctrl+Backspace clear it.

The password is checked with PAM using the `cz-doorman` service (`data/pam.d/cz-doorman`, installed
in `sysconfdir/pam.d`). If that service isn't installed, the `login` service is used.

Exit status: 0 once unlocked, 1 if the session couldn't be locked (no compositor, the protocol is
unsupported, or the compositor refused or ended the lock).

## Building

It's built as part of the Cuarzo meta project (`with_doorman` option). It needs PAM headers
(`pam-devel` on Fedora); without them, `cz-doorman-lock` isn't built.

Logs: `CZ_DOORMAN_LOG_LEVEL`.
