#include <Common/Images.h>
#include <CZ/AK/AKPicture.h>
#include <CZ/skia/core/SkBitmap.h>
#include <CZ/skia/core/SkCanvas.h>
#include <algorithm>

using namespace CZ;

std::shared_ptr<RImage> Images::Circle(int size) noexcept
{
    size = std::max(size, 1);

    // Drawn on the CPU (antialiased whatever the GPU context does), at the size it's shown at: a
    // larger one scaled down without mipmaps loses its antialiasing
    SkBitmap bitmap;

    if (!bitmap.tryAllocPixels(SkImageInfo::Make(size, size, kRGBA_8888_SkColorType, kPremul_SkAlphaType)))
        return {};

    {
        SkCanvas c { bitmap };
        c.clear(SK_ColorTRANSPARENT);
        SkPaint paint;
        paint.setAntiAlias(true);
        paint.setColor(SK_ColorWHITE);
        c.drawCircle(size / 2.f, size / 2.f, size / 2.f, paint);
    }

    return AKPicture::MakeImage(bitmap);
}
