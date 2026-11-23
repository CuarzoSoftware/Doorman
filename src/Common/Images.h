#ifndef DOORMAN_IMAGES_H
#define DOORMAN_IMAGES_H

#include <CZ/Ream/Ream.h>
#include <CZ/skia/core/SkSize.h>
#include <filesystem>
#include <functional>
#include <memory>

/// Image loading (main thread, once Ream is initialized: e.g. after MApp::Make()).
namespace Images
{
    /// How a picture is fitted to an area (like Desk's background).
    enum class Fit { Cover, Contain, Fill };

    /**
     * @brief Decodes a picture to be shown over @p area pixels with @p fit (oriented as its EXIF
     *        says), never upscaled: drawing it scales it up if needed.
     *
     * Raster formats (Skia's codecs), else SVG (rendered at @p area). nullptr if it can't be loaded.
     */
    std::shared_ptr<CZ::RImage> Load(const std::filesystem::path &path, SkISize area, Fit fit) noexcept;

    /// A circle (white, antialiased, on transparent) of @p size pixels: e.g. an AKImage mask, made at
    /// the size it's drawn at.
    std::shared_ptr<CZ::RImage> Circle(int size) noexcept;
}

#endif // DOORMAN_IMAGES_H
