#ifndef DOORMAN_LOCK_TYPES_H
#define DOORMAN_LOCK_TYPES_H

#include <CZ/Core/Cuarzo.h>
#include <CZ/skia/core/SkColor.h>

using namespace CZ;

class Lock;
class LockSurface;
class LoginForm;
class PasswordField;

// Blur of the background while locked (Gaussian standard deviation, logical units)
constexpr SkScalar LOCK_BLUR_RADIUS     { 48.f };

// Darkening over the blurred background (legibility), alpha while locked
constexpr SkScalar LOCK_DIM_OPACITY     { 0.22f };

// Showing (blurring in) and hiding (blurring out, once unlocked)
constexpr UInt32   LOCK_SHOW_MS         { 850 };
constexpr UInt32   LOCK_HIDE_MS         { 700 };

// Login form
constexpr Int32    LOCK_AVATAR_SIZE     { 128 };
constexpr Int32    LOCK_AVATAR_BORDER   { 4 };
constexpr SkScalar LOCK_NAME_FONT_SIZE  { 22.f };
constexpr Int32    LOCK_FIELD_WIDTH     { 240 };
constexpr Int32    LOCK_FIELD_HEIGHT    { 34 };
constexpr SkScalar LOCK_FIELD_FONT_SIZE { 14.f };
constexpr SkColor  LOCK_FIELD_COLOR     { 0x40FFFFFF };
constexpr SkColor  LOCK_PLACEHOLDER     { 0xA6FFFFFF };
constexpr UInt32   LOCK_CARET_BLINK_MS  { 530 };
constexpr Int32    LOCK_SPINNER_SIZE    { 18 };  // Checking the password, at the right of the field

// Top bar of the primary screen: the date and time (centered), the battery (right)
constexpr Int32    LOCK_TOPBAR_HEIGHT     { 34 };
constexpr Int32    LOCK_TOPBAR_PADDING    { 16 };
constexpr SkScalar LOCK_TOPBAR_FONT_SIZE  { 14.f };
constexpr Int32    LOCK_TOPBAR_ICON_SIZE  { 18 };
constexpr UInt32   LOCK_BATTERY_POLL_MS   { 30000 };
constexpr UInt32   LOCK_SHAKE_MS        { 450 }; // Wrong password
constexpr SkScalar LOCK_SHAKE_AMPLITUDE { 14.f };

#endif // DOORMAN_LOCK_TYPES_H
