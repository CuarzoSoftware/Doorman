#ifndef DOORMAN_SPINNER_H
#define DOORMAN_SPINNER_H

#include <Lock/Types.h>
#include <CZ/AK/Nodes/AKBakeable.h>
#include <CZ/Core/CZTimer.h>

/**
 * @brief A spinning activity indicator (like macOS's): spokes around a circle, fading from the
 *        leading one, stepping around while spinning.
 */
class Spinner final : public AKBakeable
{
public:
    enum Changes
    {
        CHStep = AKBakeable::CHLast,
        CHLast
    };

    Spinner(Int32 size, AKNode *parent = nullptr) noexcept;

    /// Spins (shown) or stops (hidden).
    void setSpinning(bool spinning) noexcept;
    bool spinning() const noexcept { return m_spinning; }

protected:
    void bakeEvent(const AKBakeEvent &event) override;

private:
    static constexpr int Spokes { 12 };
    CZTimer m_timer;
    int m_step { 0 };
    bool m_spinning { false };
};

#endif // DOORMAN_SPINNER_H
