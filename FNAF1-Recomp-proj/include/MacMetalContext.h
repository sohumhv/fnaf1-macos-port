#ifndef FNAF_MAC_METAL_CONTEXT_H
#define FNAF_MAC_METAL_CONTEXT_H

typedef struct SDL_Window SDL_Window;

#ifdef __OBJC__
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <SDL3/SDL_metal.h>

struct MacMetalContext {
    SDL_Window* window;
    SDL_MetalView metalView;
    __strong id<MTLDevice> device;
    __strong id<MTLCommandQueue> commandQueue;
    __strong CAMetalLayer* layer;
    __strong id<CAMetalDrawable> drawable;
    __strong id<MTLCommandBuffer> commandBuffer;
    __strong id<MTLRenderCommandEncoder> encoder;
    __strong id<MTLTexture> captureTexture;
    __strong id<MTLTexture> whiteTexture;
    __strong id<MTLBuffer> quadIndices;
    __strong id<MTLSamplerState> linearSampler;
    __strong id<MTLSamplerState> pointSampler;
    __strong id<MTLRenderPipelineState> spritePipeline;
    __strong id<MTLRenderPipelineState> additivePipeline;
    __strong id<MTLRenderPipelineState> perspectivePipeline;
    __strong id<MTLRenderPipelineState> deuteranomalyPipeline;
};
#else
struct MacMetalContext;
#endif

MacMetalContext* MacMetalCreateContext(SDL_Window* window);
void MacMetalDestroyContext(MacMetalContext* context);
void* MacMetalCreateTexture(MacMetalContext* context, unsigned int width,
                            unsigned int height, unsigned int format,
                            const unsigned char* bytes, unsigned int dataSize);
void* MacMetalCreateTextureFromPng(MacMetalContext* context,
                                   unsigned int width, unsigned int height,
                                   const unsigned char* pngBytes,
                                   unsigned int pngSize);
void MacMetalReleaseTexture(void* texture);
// Writes the next presented frame to a PNG (playtest evidence).
void MacMetalRequestCapture(const char* path);
// Called by Present() before commit; returns true if it queued a readback.
#ifdef __OBJC__
bool MacMetalEncodeCapture(MacMetalContext* context);
void MacMetalFinishCapture(MacMetalContext* context);
#endif

#endif
