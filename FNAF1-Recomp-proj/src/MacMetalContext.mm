#import "MacMetalContext.h"

#import <CoreGraphics/CoreGraphics.h>
#import <ImageIO/ImageIO.h>

#include <cstring>
#include <new>

MacMetalContext* MacMetalCreateContext(SDL_Window* window)
{
    if (!window) return 0;

    MacMetalContext* context = new (std::nothrow) MacMetalContext();
    if (!context) return 0;
    context->window = window;
    context->metalView = SDL_Metal_CreateView(window);
    if (!context->metalView) {
        delete context;
        return 0;
    }

    context->device = MTLCreateSystemDefaultDevice();
    context->commandQueue = [context->device newCommandQueue];
    context->layer = (__bridge CAMetalLayer*)SDL_Metal_GetLayer(context->metalView);
    if (!context->device || !context->commandQueue || !context->layer) {
        MacMetalDestroyContext(context);
        return 0;
    }

    context->layer.device = context->device;
    context->layer.pixelFormat = MTLPixelFormatBGRA8Unorm;
    context->layer.framebufferOnly = NO;
    int width = 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(window, &width, &height);
    context->layer.drawableSize = CGSizeMake(width, height);
    return context;
}

void MacMetalDestroyContext(MacMetalContext* context)
{
    if (!context) return;
    context->encoder = nil;
    context->commandBuffer = nil;
    context->drawable = nil;
    if (context->metalView) SDL_Metal_DestroyView(context->metalView);
    context->metalView = 0;
    delete context;
}

static void ConvertDxtPakBlockToMetal(unsigned char* block, bool dxt5)
{
    unsigned char tmp;
    if (dxt5) {
        for (int i = 0; i < 3; ++i) {
            tmp = block[2 + i];
            block[2 + i] = block[7 - i];
            block[7 - i] = tmp;
        }
        tmp = block[8]; block[8] = block[9]; block[9] = tmp;
        tmp = block[10]; block[10] = block[11]; block[11] = tmp;
        for (int i = 0; i < 2; ++i) {
            tmp = block[12 + i];
            block[12 + i] = block[15 - i];
            block[15 - i] = tmp;
        }
    } else {
        tmp = block[0]; block[0] = block[1]; block[1] = tmp;
        tmp = block[2]; block[2] = block[3]; block[3] = tmp;
        for (int i = 0; i < 2; ++i) {
            tmp = block[4 + i];
            block[4 + i] = block[7 - i];
            block[7 - i] = tmp;
        }
    }
}

void* MacMetalCreateTexture(MacMetalContext* context, unsigned int width,
                            unsigned int height, unsigned int format,
                            const unsigned char* bytes, unsigned int dataSize)
{
    if (!context || !context->device || !bytes || !width || !height)
        return 0;

    MTLPixelFormat pixelFormat;
    unsigned int bytesPerRow;
    unsigned int expectedSize;
    unsigned int blockSize = 0;
    if (format == 0) {
        pixelFormat = MTLPixelFormatBC1_RGBA;
        blockSize = 8;
    } else if (format == 2) {
        pixelFormat = MTLPixelFormatBC3_RGBA;
        blockSize = 16;
    } else if (format == 3) {
        pixelFormat = MTLPixelFormatRGBA8Unorm;
    } else {
        return 0;
    }

    if (blockSize) {
        if (width % 4 || height % 4) return 0;
        const unsigned int blocksWide = width / 4;
        const unsigned int blocksHigh = height / 4;
        if (blocksWide > 0xFFFFFFFFu / blockSize) return 0;
        bytesPerRow = blocksWide * blockSize;
        if (blocksHigh > 0xFFFFFFFFu / bytesPerRow) return 0;
        expectedSize = bytesPerRow * blocksHigh;
    } else {
        if (width > 0xFFFFFFFFu / 4u) return 0;
        bytesPerRow = width * 4;
        if (height > 0xFFFFFFFFu / bytesPerRow) return 0;
        expectedSize = bytesPerRow * height;
    }
    if (dataSize != expectedSize) return 0;

    unsigned char* converted = new (std::nothrow) unsigned char[dataSize];
    if (!converted) return 0;
    memcpy(converted, bytes, dataSize);
    if (blockSize) {
        const unsigned int blockCount = dataSize / blockSize;
        for (unsigned int i = 0; i < blockCount; ++i)
            ConvertDxtPakBlockToMetal(converted + i * blockSize, format == 2);
    }

    MTLTextureDescriptor* descriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:pixelFormat
                                                           width:width
                                                          height:height
                                                       mipmapped:NO];
    descriptor.usage = MTLTextureUsageShaderRead;
    descriptor.storageMode = MTLStorageModeShared;
    id<MTLTexture> texture = [context->device newTextureWithDescriptor:descriptor];
    if (texture) {
        [texture replaceRegion:MTLRegionMake2D(0, 0, width, height)
                   mipmapLevel:0
                     withBytes:converted
                   bytesPerRow:bytesPerRow];
    }
    delete[] converted;
    return texture ? (__bridge_retained void*)texture : 0;
}

void* MacMetalCreateTextureFromPng(MacMetalContext* context,
                                   unsigned int width, unsigned int height,
                                   const unsigned char* pngBytes,
                                   unsigned int pngSize)
{
    if (!context || !pngBytes || !pngSize || !width || !height ||
        width > 0xFFFFFFFFu / 4u)
        return 0;

    const unsigned int rowBytes32 = width * 4u;
    if (height > 0xFFFFFFFFu / rowBytes32) return 0;

    CFDataRef data = CFDataCreate(kCFAllocatorDefault, pngBytes, pngSize);
    if (!data) return 0;
    CGImageSourceRef source = CGImageSourceCreateWithData(data, 0);
    CFRelease(data);
    if (!source) return 0;
    CGImageRef image = CGImageSourceCreateImageAtIndex(source, 0, 0);
    CFRelease(source);
    if (!image) return 0;

    if (CGImageGetWidth(image) != width || CGImageGetHeight(image) != height) {
        CGImageRelease(image);
        return 0;
    }

    const size_t rowBytes = rowBytes32;
    const unsigned int pixelBytes32 = rowBytes32 * height;
    const size_t pixelBytes = pixelBytes32;
    unsigned char* pixels = new (std::nothrow) unsigned char[pixelBytes];
    if (!pixels) {
        CGImageRelease(image);
        return 0;
    }

    CGColorSpaceRef colorSpace = CGColorSpaceCreateDeviceRGB();
    CGContextRef bitmap = colorSpace
        ? CGBitmapContextCreate(pixels, width, height, 8, rowBytes, colorSpace,
                                (CGBitmapInfo)(kCGBitmapByteOrder32Big |
                                               kCGImageAlphaPremultipliedLast))
        : 0;
    if (colorSpace) CGColorSpaceRelease(colorSpace);
    if (!bitmap) {
        CGImageRelease(image);
        delete[] pixels;
        return 0;
    }

    CGContextTranslateCTM(bitmap, 0, height);
    CGContextScaleCTM(bitmap, 1, -1);
    CGContextDrawImage(bitmap, CGRectMake(0, 0, width, height), image);
    CGContextRelease(bitmap);
    CGImageRelease(image);

    for (size_t i = 0; i < pixelBytes; i += 4) {
        const unsigned int alpha = pixels[i + 3];
        if (alpha == 0) {
            pixels[i] = pixels[i + 1] = pixels[i + 2] = 255;
        } else if (alpha < 255) {
            for (int channel = 0; channel < 3; ++channel) {
                const unsigned int value = pixels[i + channel];
                pixels[i + channel] = (unsigned char)((value * 255u + alpha / 2u) / alpha);
            }
        }
    }

    void* texture = MacMetalCreateTexture(context, width, height, 3,
                                          pixels, (unsigned int)pixelBytes);
    delete[] pixels;
    return texture;
}

void MacMetalReleaseTexture(void* texture)
{
    if (texture) {
        id<MTLTexture> released = (__bridge_transfer id<MTLTexture>)texture;
        (void)released;
    }
}
