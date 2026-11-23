#include <Lock/LoginForm.h>
#include <Lock/Lock.h>
#include <Common/Images.h>
#include <CZ/Ream/RImage.h>
#include <algorithm>

LoginForm::LoginForm(Lock &lock, AKNode *parent) noexcept :
    AKContainer(YGFlexDirectionColumn, false, parent),
    m_lock(lock),
    m_frame(SK_ColorWHITE, CZBorderRadius::Make(LOCK_AVATAR_SIZE / 2 + LOCK_AVATAR_BORDER), this),
    m_avatarIcon("person", UInt32(LOCK_AVATAR_SIZE * 0.6f), &m_frame)
{
    const SkRegion empty;
    setInputRegion(&empty);
    layout().setAlignItems(YGAlignCenter);
    layout().setGap(YGGutterRow, 18.f);

    // The picture inside the ring
    const Int32 frameSize { LOCK_AVATAR_SIZE + 2 * LOCK_AVATAR_BORDER };
    m_frame.setInputRegion(&empty);
    m_frame.layout().setWidth(frameSize);
    m_frame.layout().setHeight(frameSize);
    m_frame.layout().setJustifyContent(YGJustifyCenter);
    m_frame.layout().setAlignItems(YGAlignCenter);
    m_frameShadow.setBorderRadius(CZBorderRadius::Make(frameSize / 2));

    m_avatar.setInputRegion(&empty);
    m_avatar.layout().setWidth(LOCK_AVATAR_SIZE);
    m_avatar.layout().setHeight(LOCK_AVATAR_SIZE);

    if (auto image { lock.avatar() })
    {
        // The centered square of it
        const SkISize s { image->size() };
        const Int32 side { std::min(s.width(), s.height()) };
        m_avatar.setImage(image);
        m_avatar.setSrcRectMode(AKImage::SrcRectMode::Custom);
        m_avatar.setCustomSrcRect(SkRect::MakeXYWH((s.width() - side) / 2.f, (s.height() - side) / 2.f, side, side));
        m_avatarIcon.setVisible(false);
    }
    else
    {
        // A generic person over gray
        m_frame.setBackgroundColor(0xFFB8B8BD);
        m_avatar.setVisible(false);
        m_avatarIcon.setInputRegion(&empty);
        m_avatarIcon.setColor(SK_ColorWHITE);
    }

    m_name.setInputRegion(&empty);
    m_name.setText(lock.user().realName);
    m_name.setFontSize(LOCK_NAME_FONT_SIZE);
    m_name.setFontStyle(SkFontStyle(SkFontStyle::kSemiBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant));
    m_name.setTextColor(CZAdaptiveColor(SK_ColorWHITE));

    field.setParent(this);
    field.setLength(lock.passwordLength());
    field.setBusy(lock.busy());

    lock.onPasswordChanged.subscribe(this, [this]{ field.setLength(m_lock.passwordLength()); });
    lock.onBusyChanged.subscribe(this, [this]{ field.setBusy(m_lock.busy()); });
    lock.onWrongPassword.subscribe(this, [this]{ field.shake(); });
}

void LoginForm::onSceneBegin()
{
    AKContainer::onSceneBegin();
    const Int32 pixels { LOCK_AVATAR_SIZE * std::max(1, scale()) };

    if (pixels != m_maskSize && m_avatar.visible())
    {
        m_maskSize = pixels;
        m_avatar.setMask(Images::Circle(pixels));
    }
}

void LoginForm::setFormOpacity(SkScalar opacity) noexcept
{
    m_frame.setOpacity(opacity);
    m_frameShadow.setOpacity(opacity);
    m_avatar.setOpacity(opacity);
    m_avatarIcon.setOpacity(opacity);
    m_name.setOpacity(opacity);
    field.setFieldOpacity(opacity);
}
