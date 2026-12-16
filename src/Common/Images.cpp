#include <Common/Images.h>
#include <Common/Log.h>
#include <CZ/AK/AKPicture.h>
#include <CZ/Ream/RCore.h>
#include <CZ/Ream/RDevice.h>
#include <CZ/Ream/RImage.h>
#include <CZ/Ream/RSurface.h>
#include <CZ/Ream/RPass.h>
#include <CZ/skia/core/SkBitmap.h>
#include <CZ/skia/core/SkCanvas.h>
#include <CZ/skia/core/SkData.h>
#include <CZ/skia/core/SkImage.h>
#include <CZ/skia/codec/SkCodec.h>
#include <CZ/skia/codec/SkEncodedOrigin.h>
#include <drm_fourcc.h>
#include <algorithm>
#include <cmath>

using namespace CZ;
namespace fs = std::filesystem;

static const RDRMFormat *TextureFormat() noexcept
{
    static RDRMFormat format { 0, {} };

    if (format.format() == 0)
    {
        auto ream { RCore::Get() };

        if (!ream || !ream->mainDevice())
            return nullptr;

        const auto &formats { ream->mainDevice()->textureFormats().formats() };

        if (auto it { formats.find(DRM_FORMAT_ABGR8888) }; it != formats.end())
            format = *it;
        else
        {
            Log(CZError, CZLN, "ABGR8888 isn't a texture format of the main device: images won't load");
            return nullptr;
        }
    }

    return &format;
}

// The size it covers/fits the area at, never upscaled
static SkISize SizeFor(SkISize src, SkISize area, Images::Fit fit) noexcept
{
    if (fit == Images::Fit::Fill)
        return SkISize::Make(std::min(src.width(), area.width()), std::min(src.height(), area.height()));

    return fit == Images::Fit::Cover ? AKPicture::Covering(src, area) : AKPicture::Fitting(src, area);
}

std::shared_ptr<RImage> Images::Load(const fs::path &path, SkISize area, Fit fit) noexcept
{
    const RDRMFormat *format { TextureFormat() };

    if (path.empty() || area.isEmpty() || !format)
        return {};

    const SkBitmap picture { AKPicture::DecodeFile(path, [area, fit](SkISize size){ return SizeFor(size, area, fit); }) };

    // SVG (or anything the codecs don't know): Ream renders it at the area's size
    if (picture.isNull())
    {
        auto image { RImage::LoadFile(path, *format, area) };

        if (!image)
            Log(CZError, CZLN, "Can't load the picture {}", path.string());

        return image;
    }

    return AKPicture::MakeImage(picture);
}

std::shared_ptr<RImage> Images::Circle(int size) noexcept
{
    const RDRMFormat *format { TextureFormat() };
    size = std::max(size, 1);

    if (!format)
        return {};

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

    RPixelBufferInfo info {};
    info.pixels = static_cast<UInt8*>(bitmap.getPixels());
    info.stride = UInt32(bitmap.rowBytes());
    info.format = format->format();
    info.size = SkISize::Make(size, size);
    return RImage::MakeFromPixels(info, *format);
}
