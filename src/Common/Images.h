#ifndef DOORMAN_IMAGES_H
#define DOORMAN_IMAGES_H

#include <CZ/Ream/Ream.h>
#include <memory>

/// Images made here (main thread, once Ream is initialized: e.g. after MApp::Make()).
namespace Images
{
    /// A circle (white, antialiased, on transparent) of @p size pixels: e.g. an AKImage mask, made at
    /// the size it's drawn at.
    std::shared_ptr<CZ::RImage> Circle(int size) noexcept;
}

#endif // DOORMAN_IMAGES_H
