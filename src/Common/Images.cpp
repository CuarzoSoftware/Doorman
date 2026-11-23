#include <Common/Images.h>
#include <Common/Log.h>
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

    const float sx { float(area.width()) / src.width() }, sy { float(area.height()) / src.height() };
    const float s { std::min(1.f, fit == Images::Fit::Cover ? std::max(sx, sy) : std::min(sx, sy)) };
    return SkISize::Make(std::max(1, int(std::ceil(src.width() * s))), std::max(1, int(std::ceil(src.height() * s))));
}

std::shared_ptr<RImage> Images::Load(const fs::path &path, SkISize area, Fit fit) noexcept
{
    const RDRMFormat *format { TextureFormat() };

    if (path.empty() || area.isEmpty() || !format)
        return {};

    auto data { SkData::MakeFromFileName(path.c_str()) };
    auto codec { data ? SkCodec::MakeFromData(data) : nullptr };

    // SVG (or anything the codecs don't know): Ream renders it at the area's size
    if (!codec)
    {
        auto image { RImage::LoadFile(path, *format, area) };

        if (!image)
            Log(CZError, CZLN, "Can't load the picture {}", path.string());

        return image;
    }

    const SkEncodedOrigin origin { codec->getOrigin() };
    const bool swapped { SkEncodedOriginSwapsWidthHeight(origin) };
    const SkISize encoded { codec->dimensions() };
    const SkISize oriented { swapped ? SkISize::Make(encoded.height(), encoded.width()) : encoded };
    const SkISize target { SizeFor(oriented, area, fit) };

    // Let the codec downscale while decoding when it can (JPEG does 1/2, 1/4, 1/8), staying at
    // least as big as the target
    const float ratio { std::max(float(target.width()) / oriented.width(), float(target.height()) / oriented.height()) };
    SkISize decodeSize { encoded };

    if (ratio < 1.f)
    {
        const SkISize scaled { codec->getScaledDimensions(ratio) };
        const SkISize scaledOriented { swapped ? SkISize::Make(scaled.height(), scaled.width()) : scaled };

        if (scaledOriented.width() >= target.width() && scaledOriented.height() >= target.height())
            decodeSize = scaled;
    }

    SkBitmap decoded;

    if (!decoded.tryAllocPixels(codec->getInfo().makeDimensions(decodeSize).makeColorType(kRGBA_8888_SkColorType).makeAlphaType(kPremul_SkAlphaType)))
        return {};

    const auto result { codec->getPixels(decoded.pixmap()) };

    if (result != SkCodec::kSuccess && result != SkCodec::kIncompleteInput && result != SkCodec::kErrorInInput)
    {
        Log(CZError, CZLN, "Can't decode the picture {}", path.string());
        return {};
    }

    // Oriented and scaled with mipmapped linear filtering (smooth downscaling)
    SkBitmap final;

    if (!final.tryAllocPixels(SkImageInfo::Make(target, kRGBA_8888_SkColorType, kPremul_SkAlphaType)))
        return {};

    SkCanvas canvas { final };
    canvas.clear(SK_ColorTRANSPARENT);
    canvas.scale(float(target.width()) / oriented.width(), float(target.height()) / oriented.height());

    if (origin != kDefault_SkEncodedOrigin)
        canvas.concat(SkEncodedOriginToMatrix(origin, encoded.width(), encoded.height()));

    canvas.scale(float(encoded.width()) / decodeSize.width(), float(encoded.height()) / decodeSize.height());
    canvas.drawImage(decoded.asImage().get(), 0.f, 0.f, SkSamplingOptions(SkFilterMode::kLinear, SkMipmapMode::kLinear));

    RPixelBufferInfo info {};
    info.pixels = static_cast<UInt8*>(final.getPixels());
    info.stride = UInt32(final.rowBytes());
    info.format = format->format();
    info.size = target;
    return RImage::MakeFromPixels(info, *format);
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
