/*
 * Copyright (C) 2016-2025 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "config.h"
#include "NativeImage.h"

#if USE(CG)

#include "CGSubimageCacheWithTimer.h"
#include "GeometryUtilities.h"
#include "GraphicsContextCG.h"
#include "ImageBuffer.h"
#include "Logging.h"
#include <limits>
#include <pal/spi/cg/CoreGraphicsSPI.h>
#include <pal/spi/cg/ImageIOSPI.h>

#include "VideoToolboxSoftLink.h"

namespace WebCore {


RefPtr<NativeImage> NativeImage::create(PlatformImagePtr&& image, PlatformPixelBufferPtr&& platformHDRGainMap)
{
    if (!image)
        return nullptr;
    if (CGImageGetWidth(image.get()) > std::numeric_limits<int>::max() || CGImageGetHeight(image.get()) > std::numeric_limits<int>::max())
        return nullptr;
    return adoptRef(*new NativeImage(WTFMove(image), WTFMove(platformHDRGainMap)));
}

RefPtr<NativeImage> NativeImage::createTransient(PlatformImagePtr&& image)
{
    if (!image)
        return nullptr;
    // FIXME: GraphicsContextCG caching should be made better and this should be the default mode
    // for NativeImage, as we cannot guarantee all the places that draw images to not cache unwanted
    // images.
    RetainPtr<CGImage> transientImage = adoptCF(CGImageCreateCopy(image.get())); // Make a shallow copy so the metadata change doesn't affect the caller.
    if (!transientImage)
        return nullptr;
    image = nullptr;
    CGImageSetCachingFlags(transientImage.get(), kCGImageCachingTransient);
    return create(WTFMove(transientImage));
}

static PlatformImagePtr applyHDRGainMap(const PlatformImagePtr& platformImage, const PlatformPixelBufferPtr& platformHDRGainMap)
{
    if (!platformHDRGainMap)
        return WTFMove(platformImage);

    auto [inputSurface, inputPixelBuffer] = [&platformImage]() -> std::tuple<std::unique_ptr<IOSurface>, RetainPtr<CVPixelBufferRef>> {
        auto inputSurface = IOSurface::createFromImage(nullptr, platformImage.get());
        if (!inputSurface) {
            RELEASE_LOG_ERROR(Images, "applyHDRGainMap() failed with inputSurface=%p", inputSurface.get());
            return { nullptr, nullptr };
        }

        CVPixelBufferRef pixelBuffer;
        CFDictionaryRef pixelBufferAttributes = nullptr;

        auto status = CVPixelBufferCreateWithIOSurface(kCFAllocatorDefault, inputSurface->surface(), pixelBufferAttributes, &pixelBuffer);
        if (status != kCVReturnSuccess || !pixelBuffer) {
            RELEASE_LOG_ERROR(Images, "applyHDRGainMap() failed with status=%d and inputPixelBuffer=%p", static_cast<int>(status), pixelBuffer);
            return { nullptr, nullptr };
        }

        return { WTFMove(inputSurface), adoptCF(pixelBuffer) };
    }();

    if (!inputPixelBuffer)
        return nullptr;

    auto outputPixelBufferAttributes = [&inputSurface]() -> RetainPtr<CFDictionaryRef> {
        RetainPtr sdrAttributes = adoptCF(CFDictionaryCreateMutable(nullptr, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks));

        int witdh = IOSurfaceGetWidth(inputSurface->surface());
        auto widthNumber = adoptCF(CFNumberCreate(nullptr, kCFNumberIntType, &witdh));
        CFDictionarySetValue(sdrAttributes.get(), kCVPixelBufferWidthKey, widthNumber.get());

        int height = IOSurfaceGetHeight(inputSurface->surface());
        auto heightNumber = adoptCF(CFNumberCreate(nullptr, kCFNumberIntType, &height));
        CFDictionarySetValue(sdrAttributes.get(), kCVPixelBufferHeightKey, heightNumber.get());

        unsigned pixelFormat = IOSurfaceGetPixelFormat(inputSurface->surface());
        auto pixelFormatNumber = adoptCF(CFNumberCreate(nullptr, kCFNumberIntType, &pixelFormat));
        CFDictionarySetValue(sdrAttributes.get(), kCVPixelBufferPixelFormatTypeKey, pixelFormatNumber.get());

        auto colorSpace = inputSurface->colorSpace();
        CFDictionarySetValue(sdrAttributes.get(), kCVImageBufferCGColorSpaceKey, colorSpace.platformColorSpace());

        RetainPtr options = adoptCF(CFDictionaryCreateMutable(nullptr, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks));

        unsigned targetPixelFormat = kCVPixelFormatType_64RGBAHalf;
        auto targetPixelFormatNumber = adoptCF(CFNumberCreate(nullptr, kCFNumberIntType, &targetPixelFormat));
        CFDictionarySetValue(options.get(), kCGTargetPixelFormat, targetPixelFormatNumber.get());

        float targetHeadRoom = 4.5;
        auto targetHeadRoomNumber = adoptCF(CFNumberCreate(nullptr, kCFNumberFloatType, &targetHeadRoom));
        CFDictionarySetValue(options.get(), kCGTargetHeadroom, targetHeadRoomNumber.get());

        CFDictionarySetValue(options.get(), kCGTargetColorSpace, kCGColorSpaceITUR_2100_PQ);

        CFDictionaryRef pixelBufferAttributes = nullptr;
        auto status = CGImageCreatePixelBufferAttributesForHDRTarget(kCGImageHDRTargetHDR, sdrAttributes.get(), options.get(), &pixelBufferAttributes);

        if (status != kCVReturnSuccess || !pixelBufferAttributes) {
            RELEASE_LOG_ERROR(Images, "applyHDRGainMap() failed with status=%d, outputPixelBufferAttributes=%p", static_cast<int>(status), pixelBufferAttributes);
            return nullptr;
        }

        return adoptCF(pixelBufferAttributes);
    }();

    if (!outputPixelBufferAttributes)
        return nullptr;

    RetainPtr extendedOutputPixelBufferAttributes = adoptCF(CFDictionaryCreateMutableCopy(nullptr, 0, outputPixelBufferAttributes.get()));
    RetainPtr emptyOptions = adoptCF(CFDictionaryCreateMutable(nullptr, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks));
    CFDictionarySetValue(extendedOutputPixelBufferAttributes.get(), kCVPixelBufferIOSurfacePropertiesKey, emptyOptions.get());
    CFDictionarySetValue(extendedOutputPixelBufferAttributes.get(), kCVPixelBufferMetalCompatibilityKey, kCFBooleanTrue);

    auto outputPlatformImage = [&platformImage, &platformHDRGainMap, &inputPixelBuffer, &extendedOutputPixelBufferAttributes]() -> PlatformImagePtr {
        size_t width = CGImageGetWidth(platformImage.get());
        size_t height = CGImageGetHeight(platformImage.get());

        CVPixelBufferRef pixelBuffer;
        auto status = CVPixelBufferCreate(kCFAllocatorDefault, width, height, kCVPixelFormatType_64RGBAHalf, extendedOutputPixelBufferAttributes.get(), &pixelBuffer);
        if (status != kCVReturnSuccess || !pixelBuffer) {
            RELEASE_LOG_ERROR(Images, "CVPixelBufferCreate() failed with status=%d, pixelBuffer=%p", static_cast<int>(status), pixelBuffer);
            return nullptr;
        }

        RetainPtr outputPixelBuffer = adoptCF(pixelBuffer);

        RetainPtr options = adoptCF(CFDictionaryCreateMutable(nullptr, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks));
        CFDictionarySetValue(options.get(), kCGImageAuxiliaryDataRepresentation, kCGImageAuxiliaryDataRepresentationPixelBuffer);
        CFDictionarySetValue(options.get(), kCGImageAuxiliaryDataIncludeMeteorPlusMetadata, kCFBooleanTrue);

        status = CGImageApplyHDRGainMap(inputPixelBuffer.get(), platformHDRGainMap.get(), outputPixelBuffer.get(), options.get());
        if (status != kCVReturnSuccess) {
            RELEASE_LOG_ERROR(Images, "CGImageApplyHDRGainMap() failed with status=%d", static_cast<int>(status));
            return nullptr;
        }

        if (!canLoad_VideoToolbox_VTCreateCGImageFromCVPixelBuffer())
            return nullptr;

        CGImageRef outputPlatformImage = nullptr;
        status = VTCreateCGImageFromCVPixelBuffer(outputPixelBuffer.get(), nullptr, &outputPlatformImage);
        if (status != kCVReturnSuccess || !outputPlatformImage) {
            RELEASE_LOG_ERROR(Images, "VTCreateCGImageFromCVPixelBuffer() failed with status=%d, outputPlatformImage=%p", static_cast<int>(status), outputPlatformImage);
            return nullptr;
        }

        return adoptCF(outputPlatformImage);
    }();

    return outputPlatformImage;
}

const PlatformImagePtr& NativeImage::platformImageForDrawing() const
{
    if (!m_platformHDRGainMap)
        return m_platformImage;

    PlatformImagePtr platformImage = applyHDRGainMap(m_platformImage, m_platformHDRGainMap);
    m_platformHDRGainMap = nullptr;

    if (platformImage)
        const_cast<NativeImage&>(*this).replacePlatformImage(WTFMove(platformImage));

    return m_platformImage;
}

const PlatformPixelBufferPtr& NativeImage::platformHDRGainMap() const
{
    return m_platformHDRGainMap;
}

IntSize NativeImage::size() const
{
    return IntSize(CGImageGetWidth(m_platformImage.get()), CGImageGetHeight(m_platformImage.get()));
}

bool NativeImage::hasAlpha() const
{
    CGImageAlphaInfo info = CGImageGetAlphaInfo(m_platformImage.get());
    return (info >= kCGImageAlphaPremultipliedLast) && (info <= kCGImageAlphaFirst);
}

DestinationColorSpace NativeImage::colorSpace() const
{
    return DestinationColorSpace(CGImageGetColorSpace(m_platformImage.get()));
}

void NativeImage::computeHeadroom()
{
#if HAVE(SUPPORT_HDR_DISPLAY)
    float headroom = CGImageGetContentHeadroom(m_platformImage.get());
    m_headroom = Headroom(std::max<float>(headroom, Headroom::None));
#endif
}

Headroom NativeImage::headroom() const
{
    return m_headroom;
}

std::optional<Color> NativeImage::singlePixelSolidColor() const
{
    if (size() != IntSize(1, 1))
        return std::nullopt;

    std::array<uint8_t, 4> pixel; // RGBA
    auto bitmapContext = adoptCF(CGBitmapContextCreate(pixel.data(), 1, 1, 8, pixel.size(), sRGBColorSpaceSingleton(), static_cast<uint32_t>(kCGImageAlphaPremultipliedLast) | static_cast<uint32_t>(kCGBitmapByteOrder32Big)));

    if (!bitmapContext)
        return std::nullopt;

    CGContextSetBlendMode(bitmapContext.get(), kCGBlendModeCopy);
    CGContextDrawImage(bitmapContext.get(), CGRectMake(0, 0, 1, 1), platformImage().get());

    if (!pixel[3])
        return Color::transparentBlack;

    return makeFromComponentsClampingExceptAlpha<SRGBA<uint8_t>>(pixel[0] * 255 / pixel[3], pixel[1] * 255 / pixel[3], pixel[2] * 255 / pixel[3], pixel[3]);
}

void NativeImage::clearSubimages()
{
#if CACHE_SUBIMAGES
    CGSubimageCacheWithTimer::clearImage(platformImage().get());
#endif
}

} // namespace WebCore

#endif // USE(CG)
