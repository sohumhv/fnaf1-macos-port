#import "MacMetalContext.h"

#include "SpriteBatch.h"
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <new>

namespace fnaf {

static const char* kMetalShaderSource =
    "#include <metal_stdlib>\n"
    "using namespace metal;\n"
    "struct SpriteIn { float4 position [[attribute(0)]]; float4 color [[attribute(1)]]; float2 uv [[attribute(2)]]; };\n"
    "struct SpriteOut { float4 position [[position]]; float4 color; float2 uv; };\n"
    "struct PerspectiveParams { float4 params; float4 geometry; float4 window; };\n"
    "vertex SpriteOut sprite_vertex(SpriteIn in [[stage_in]]) {\n"
    "  SpriteOut out; out.position=float4(in.position.x/640.0-1.0,1.0-in.position.y/360.0,0.0,1.0);\n"
    "  out.color=in.color.bgra; out.uv=in.uv; return out;\n"
    "}\n"
    "fragment float4 sprite_fragment(SpriteOut in [[stage_in]], texture2d<float> tex [[texture(0)]], sampler s [[sampler(0)]]) {\n"
    "  return tex.sample(s,in.uv)*in.color;\n"
    "}\n"
    "fragment float4 perspective_fragment(SpriteOut in [[stage_in]], texture2d<float> tex [[texture(0)]], sampler s [[sampler(0)]], constant PerspectiveParams& p [[buffer(0)]]) {\n"
    "  float zoom=p.params.x, pivot=p.params.y, curve=p.params.z;\n"
    "  float edge=1.0-zoom/p.geometry.y, a=in.uv.x-0.5;\n"
    "  float scale=max(0.02,1.0+(edge-1.0)*curve*a*a);\n"
    "  float2 src=float2(in.uv.x,(in.uv.y-pivot)*scale+pivot);\n"
    "  float2 uv=float2((src.x*p.geometry.x+p.geometry.z)/p.window.x,(src.y*p.geometry.y+p.geometry.w)/p.window.y);\n"
    "  return tex.sample(s,uv)*in.color;\n"
    "}\n"
    "fragment float4 deuteranomaly_fragment(SpriteOut in [[stage_in]], texture2d<float> tex [[texture(0)]], sampler s [[sampler(0)]], constant float& strength [[buffer(0)]]) {\n"
    "  float4 src=tex.sample(s,in.uv)*in.color;\n"
    "  float3 filtered=float3(dot(src.rgb,float3(0.367322,0.860646,-0.227968)),dot(src.rgb,float3(0.280085,0.672501,0.047413)),dot(src.rgb,float3(-0.011820,0.042940,0.968881)));\n"
    "  return float4(mix(src.rgb,filtered,strength),src.a);\n"
    "}\n";

static void SetInitError(char* dst, size_t size, const char* message)
{
    if (!dst || size == 0) return;
    std::snprintf(dst, size, "%s", message ? message : "Metal initialization failed");
    dst[size - 1] = '\0';
}

static id<MTLRenderPipelineState> CreatePipeline(
    MacMetalContext* context, id<MTLLibrary> library,
    NSString* fragmentName, NSError** error, BOOL additive = NO)
{
    id<MTLFunction> vertex = [library newFunctionWithName:@"sprite_vertex"];
    id<MTLFunction> fragment = [library newFunctionWithName:fragmentName];
    if (!vertex || !fragment) return nil;

    MTLVertexDescriptor* vertexDescriptor = [[MTLVertexDescriptor alloc] init];
    vertexDescriptor.attributes[0].format = MTLVertexFormatFloat4;
    vertexDescriptor.attributes[0].offset = offsetof(SpriteVertex, x);
    vertexDescriptor.attributes[0].bufferIndex = 0;
    vertexDescriptor.attributes[1].format = MTLVertexFormatUChar4Normalized;
    vertexDescriptor.attributes[1].offset = offsetof(SpriteVertex, color);
    vertexDescriptor.attributes[1].bufferIndex = 0;
    vertexDescriptor.attributes[2].format = MTLVertexFormatFloat2;
    vertexDescriptor.attributes[2].offset = offsetof(SpriteVertex, u);
    vertexDescriptor.attributes[2].bufferIndex = 0;
    vertexDescriptor.layouts[0].stride = sizeof(SpriteVertex);
    vertexDescriptor.layouts[0].stepFunction = MTLVertexStepFunctionPerVertex;

    MTLRenderPipelineDescriptor* descriptor = [[MTLRenderPipelineDescriptor alloc] init];
    descriptor.vertexFunction = vertex;
    descriptor.fragmentFunction = fragment;
    descriptor.vertexDescriptor = vertexDescriptor;
    descriptor.colorAttachments[0].pixelFormat = context->layer.pixelFormat;
    descriptor.colorAttachments[0].blendingEnabled = YES;
    descriptor.colorAttachments[0].sourceRGBBlendFactor = MTLBlendFactorSourceAlpha;
    descriptor.colorAttachments[0].destinationRGBBlendFactor =
        additive ? MTLBlendFactorOne : MTLBlendFactorOneMinusSourceAlpha;
    descriptor.colorAttachments[0].sourceAlphaBlendFactor = MTLBlendFactorOne;
    descriptor.colorAttachments[0].destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
    return [context->device newRenderPipelineStateWithDescriptor:descriptor error:error];
}

static MTLClearColor ClearColorFromARGB(u32 argb)
{
    return MTLClearColorMake(
        (double)((argb >> 16) & 0xFF) / 255.0,
        (double)((argb >> 8) & 0xFF) / 255.0,
        (double)(argb & 0xFF) / 255.0,
        (double)((argb >> 24) & 0xFF) / 255.0);
}

static void BeginRenderPass(MacMetalContext* context, id<MTLTexture> texture,
                            MTLLoadAction loadAction, u32 clearColor)
{
    if (!context || !context->commandBuffer || !texture) return;
    MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor renderPassDescriptor];
    pass.colorAttachments[0].texture = texture;
    pass.colorAttachments[0].loadAction = loadAction;
    pass.colorAttachments[0].storeAction = MTLStoreActionStore;
    pass.colorAttachments[0].clearColor = ClearColorFromARGB(clearColor);
    context->encoder = [context->commandBuffer renderCommandEncoderWithDescriptor:pass];
    if (context->encoder) {
        MTLViewport viewport = { 0.0, 0.0, (double)texture.width,
                                 (double)texture.height, 0.0, 1.0 };
        [context->encoder setViewport:viewport];
    }
}

static void DrawImmediate(MacMetalContext* context,
                          id<MTLRenderPipelineState> pipeline,
                          id<MTLTexture> texture,
                          const SpriteVertex* vertices,
                          int vertexCount,
                          const void* fragmentBytes,
                          NSUInteger fragmentLength)
{
    if (!context || !context->encoder || !pipeline || !vertices ||
        vertexCount < 3 || !texture) return;
    id<MTLBuffer> buffer = [context->device
        newBufferWithBytes:vertices
                    length:(NSUInteger)vertexCount * sizeof(SpriteVertex)
                   options:MTLResourceStorageModeShared];
    if (!buffer) return;
    [context->encoder setRenderPipelineState:pipeline];
    [context->encoder setVertexBuffer:buffer offset:0 atIndex:0];
    [context->encoder setFragmentTexture:texture atIndex:0];
    [context->encoder setFragmentSamplerState:context->linearSampler atIndex:0];
    if (fragmentBytes && fragmentLength)
        [context->encoder setFragmentBytes:fragmentBytes
                                    length:fragmentLength
                                   atIndex:0];
    [context->encoder drawPrimitives:MTLPrimitiveTypeTriangle
                         vertexStart:0
                         vertexCount:(NSUInteger)vertexCount];
}

SpriteBatch::SpriteBatch()
    : m_device(0)
    , m_vertices(0)
    , m_vertexCount(0)
    , m_currentTexture(0)
    , m_vertexShader(0)
    , m_pixelShader(0)
    , m_vertexDecl(0)
    , m_panRT(0)
    , m_panTex(0)
    , m_panPS(0)
    , m_deuteranomalyPS(0)
    , m_backRT(0)
    , m_whiteTex(0)
    , m_panReady(false)
    , m_perspGeom()
    , m_ready(false)
    , m_capturing(false)
    , m_pointSampling(false)
    , m_additive(false)
{
    m_initError[0] = '\0';
    m_perspGeom.objW = 1324.0f;
    m_perspGeom.objH = 754.0f;
    m_perspGeom.orgX = -22.0f;
    m_perspGeom.orgY = -22.0f;
    m_perspGeom.winW = 1280.0f;
    m_perspGeom.winH = 720.0f;
}

SpriteBatch::~SpriteBatch()
{
    Shutdown();
}

bool SpriteBatch::Init(void* device)
{
    Shutdown();
    MacMetalContext* context = (MacMetalContext*)device;
    if (!context || !context->device || !context->commandQueue || !context->layer) {
        SetInitError(m_initError, sizeof(m_initError), "Invalid SDL Metal context");
        return false;
    }

    m_device = context;
    m_vertices = new (std::nothrow) SpriteVertex[MAX_SPRITES_PER_BATCH * 4];
    if (!m_vertices) {
        SetInitError(m_initError, sizeof(m_initError), "Sprite vertex allocation failed");
        return false;
    }

    NSError* error = nil;
    NSString* source = [NSString stringWithUTF8String:kMetalShaderSource];
    id<MTLLibrary> library = [context->device newLibraryWithSource:source
                                                           options:nil
                                                             error:&error];
    if (!library) {
        const char* message = error ? [[error localizedDescription] UTF8String] : 0;
        SetInitError(m_initError, sizeof(m_initError), message);
        Shutdown();
        return false;
    }

    context->spritePipeline = CreatePipeline(context, library,
                                               @"sprite_fragment", &error);
    if (!context->spritePipeline) {
        const char* message = error ? [[error localizedDescription] UTF8String] : 0;
        SetInitError(m_initError, sizeof(m_initError), message);
        Shutdown();
        return false;
    }
    context->additivePipeline = CreatePipeline(context, library,
                                                 @"sprite_fragment", &error, YES);
    if (!context->additivePipeline) {
        const char* message = error ? [[error localizedDescription] UTF8String] : 0;
        SetInitError(m_initError, sizeof(m_initError), message);
        Shutdown();
        return false;
    }
    context->perspectivePipeline = CreatePipeline(context, library,
                                                    @"perspective_fragment", &error);
    if (!context->perspectivePipeline) {
        const char* message = error ? [[error localizedDescription] UTF8String] : 0;
        SetInitError(m_initError, sizeof(m_initError), message);
        Shutdown();
        return false;
    }
    context->deuteranomalyPipeline = CreatePipeline(context, library,
                                                     @"deuteranomaly_fragment", &error);
    if (!context->deuteranomalyPipeline) {
        const char* message = error ? [[error localizedDescription] UTF8String] : 0;
        SetInitError(m_initError, sizeof(m_initError), message);
        Shutdown();
        return false;
    }

    unsigned short indices[MAX_SPRITES_PER_BATCH * 6];
    for (unsigned int i = 0; i < MAX_SPRITES_PER_BATCH; ++i) {
        const unsigned int v = i * 4;
        const unsigned int j = i * 6;
        indices[j + 0] = (unsigned short)(v + 0);
        indices[j + 1] = (unsigned short)(v + 1);
        indices[j + 2] = (unsigned short)(v + 2);
        indices[j + 3] = (unsigned short)(v + 2);
        indices[j + 4] = (unsigned short)(v + 1);
        indices[j + 5] = (unsigned short)(v + 3);
    }
    context->quadIndices = [context->device
        newBufferWithBytes:indices
                    length:sizeof(indices)
                   options:MTLResourceStorageModeShared];
    if (!context->quadIndices) {
        SetInitError(m_initError, sizeof(m_initError), "Metal index-buffer allocation failed");
        Shutdown();
        return false;
    }

    MTLSamplerDescriptor* sampler = [[MTLSamplerDescriptor alloc] init];
    sampler.minFilter = MTLSamplerMinMagFilterLinear;
    sampler.magFilter = MTLSamplerMinMagFilterLinear;
    sampler.sAddressMode = MTLSamplerAddressModeClampToEdge;
    sampler.tAddressMode = MTLSamplerAddressModeClampToEdge;
    context->linearSampler = [context->device newSamplerStateWithDescriptor:sampler];
    sampler.minFilter = MTLSamplerMinMagFilterNearest;
    sampler.magFilter = MTLSamplerMinMagFilterNearest;
    context->pointSampler = [context->device newSamplerStateWithDescriptor:sampler];
    if (!context->linearSampler || !context->pointSampler) {
        SetInitError(m_initError, sizeof(m_initError), "Metal sampler initialization failed");
        Shutdown();
        return false;
    }

    MTLTextureDescriptor* captureDescriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:context->layer.pixelFormat
                                                           width:1280
                                                          height:720
                                                       mipmapped:NO];
    captureDescriptor.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
    captureDescriptor.storageMode = MTLStorageModePrivate;
    context->captureTexture = [context->device newTextureWithDescriptor:captureDescriptor];
    if (!context->captureTexture) {
        SetInitError(m_initError, sizeof(m_initError), "Metal capture texture allocation failed");
        Shutdown();
        return false;
    }

    MTLTextureDescriptor* whiteDescriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:context->layer.pixelFormat
                                                           width:1
                                                          height:1
                                                       mipmapped:NO];
    whiteDescriptor.usage = MTLTextureUsageShaderRead;
    whiteDescriptor.storageMode = MTLStorageModeShared;
    context->whiteTexture = [context->device newTextureWithDescriptor:whiteDescriptor];
    if (!context->whiteTexture) {
        SetInitError(m_initError, sizeof(m_initError), "Metal solid-color texture allocation failed");
        Shutdown();
        return false;
    }
    const unsigned char white[4] = { 255, 255, 255, 255 };
    [context->whiteTexture replaceRegion:MTLRegionMake2D(0, 0, 1, 1)
                             mipmapLevel:0
                               withBytes:white
                             bytesPerRow:sizeof(white)];

    m_panRT = (__bridge void*)context->captureTexture;
    m_panTex = (__bridge void*)context->captureTexture;
    m_whiteTex = (__bridge void*)context->whiteTexture;
    m_vertexCount = 0;
    m_currentTexture = 0;
    m_panReady = true;
    m_ready = true;
    m_initError[0] = '\0';
    return true;
}

void SpriteBatch::Shutdown()
{
    MacMetalContext* context = (MacMetalContext*)m_device;
    if (context && context->encoder) {
        [context->encoder endEncoding];
        context->encoder = nil;
    }
    if (m_vertices) {
        delete[] (SpriteVertex*)m_vertices;
        m_vertices = 0;
    }
    m_device = 0;
    m_vertexCount = 0;
    m_currentTexture = 0;
    m_vertexShader = 0;
    m_pixelShader = 0;
    m_vertexDecl = 0;
    m_panRT = 0;
    m_panTex = 0;
    m_panPS = 0;
    m_deuteranomalyPS = 0;
    m_backRT = 0;
    m_whiteTex = 0;
    m_panReady = false;
    m_capturing = false;
    m_pointSampling = false;
    m_ready = false;
}

void SpriteBatch::Begin()
{
    Begin(0xFF000000u);
}

void SpriteBatch::Begin(u32 clearColor)
{
    if (!m_ready) return;
    MacMetalContext* context = (MacMetalContext*)m_device;
    if (context->encoder) {
        [context->encoder endEncoding];
        context->encoder = nil;
    }
    int width = 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(context->window, &width, &height);
    context->layer.drawableSize = CGSizeMake(width, height);
    context->drawable = [context->layer nextDrawable];
    if (!context->drawable) return;
    context->commandBuffer = [context->commandQueue commandBuffer];
    if (!context->commandBuffer) {
        context->drawable = nil;
        return;
    }
    BeginRenderPass(context, context->drawable.texture,
                    MTLLoadActionClear, clearColor);
    m_vertexCount = 0;
    m_currentTexture = 0;
    m_capturing = false;
}

void SpriteBatch::Draw(void* tex, float x, float y, float w, float h,
                       float u0, float v0, float u1, float v1, u32 color)
{
    if (!m_ready || !m_vertices) return;
    if (m_vertexCount + 4 > MAX_SPRITES_PER_BATCH * 4) Flush();
    if (tex != m_currentTexture && m_vertexCount > 0) Flush();
    m_currentTexture = tex;

    SpriteVertex* v = (SpriteVertex*)m_vertices + m_vertexCount;
    v[0].x = x;     v[0].y = y;     v[0].z = 0.0f; v[0].w = 1.0f; v[0].u = u0; v[0].v = v0; v[0].color = color;
    v[1].x = x+w;   v[1].y = y;     v[1].z = 0.0f; v[1].w = 1.0f; v[1].u = u1; v[1].v = v0; v[1].color = color;
    v[2].x = x;     v[2].y = y+h;   v[2].z = 0.0f; v[2].w = 1.0f; v[2].u = u0; v[2].v = v1; v[2].color = color;
    v[3].x = x+w;   v[3].y = y+h;   v[3].z = 0.0f; v[3].w = 1.0f; v[3].u = u1; v[3].v = v1; v[3].color = color;
    m_vertexCount += 4;
}

void SpriteBatch::Draw(void* tex, float x, float y, float w, float h, u32 color)
{
    Draw(tex, x, y, w, h, 0.0f, 0.0f, 1.0f, 1.0f, color);
}

void SpriteBatch::DrawPoint(void* tex, float x, float y, float w, float h,
                            float u0, float v0, float u1, float v1, u32 color)
{
    if (!m_ready) return;
    Flush();
    m_pointSampling = true;
    Draw(tex, x, y, w, h, u0, v0, u1, v1, color);
    Flush();
    m_pointSampling = false;
}

void SpriteBatch::SetAdditive(bool on)
{
    if (on == m_additive) return;
    Flush();
    m_additive = on;
}

void SpriteBatch::DrawSolid(float x, float y, float w, float h, u32 argb)
{
    Draw(m_whiteTex, x, y, w, h, 0.0f, 0.0f, 1.0f, 1.0f, argb);
}

void SpriteBatch::DrawTriangles(void* tex, const SpriteVertex* verts, int vertexCount)
{
    if (!m_ready || !verts || vertexCount < 3) return;
    Flush();
    MacMetalContext* context = (MacMetalContext*)m_device;
    id<MTLTexture> texture = tex
        ? (__bridge id<MTLTexture>)tex : context->whiteTexture;
    DrawImmediate(context, context->spritePipeline, texture, verts,
                  vertexCount - (vertexCount % 3), 0, 0);
}

void SpriteBatch::BeginSceneCapture(u32 clearColor)
{
    if (!m_ready || !m_panReady || m_capturing) return;
    Flush();
    MacMetalContext* context = (MacMetalContext*)m_device;
    if (context->encoder) {
        [context->encoder endEncoding];
        context->encoder = nil;
    }
    BeginRenderPass(context, context->captureTexture,
                    MTLLoadActionClear, clearColor);
    m_capturing = context->encoder != nil;
}

void SpriteBatch::EndSceneCapture()
{
    if (!m_ready || !m_capturing) return;
    Flush();
    MacMetalContext* context = (MacMetalContext*)m_device;
    if (context->encoder) {
        [context->encoder endEncoding];
        context->encoder = nil;
    }
    BeginRenderPass(context, context->drawable.texture,
                    MTLLoadActionLoad, 0xFF000000u);
    m_capturing = false;
}

void SpriteBatch::DrawPerspective(float zoom, float centerY, float curve)
{
    if (!m_ready || !m_panReady || !m_panTex) return;
    Flush();
    MacMetalContext* context = (MacMetalContext*)m_device;
    const float u0 = -m_perspGeom.orgX / m_perspGeom.objW;
    const float v0 = -m_perspGeom.orgY / m_perspGeom.objH;
    const float u1 = (m_perspGeom.winW - m_perspGeom.orgX) / m_perspGeom.objW;
    const float v1 = (m_perspGeom.winH - m_perspGeom.orgY) / m_perspGeom.objH;
    SpriteVertex quad[6];
    const u32 white = 0xFFFFFFFFu;
    const float xs[6] = { 0, 1280, 0, 0, 1280, 1280 };
    const float ys[6] = { 0, 0, 720, 720, 0, 720 };
    const float us[6] = { u0, u1, u0, u0, u1, u1 };
    const float vs[6] = { v0, v0, v1, v1, v0, v1 };
    for (int i = 0; i < 6; ++i) {
        quad[i].x = xs[i]; quad[i].y = ys[i]; quad[i].z = 0.0f; quad[i].w = 1.0f;
        quad[i].u = us[i]; quad[i].v = vs[i]; quad[i].color = white;
    }
    float params[12] = {
        zoom, (centerY - m_perspGeom.orgY) / m_perspGeom.objH, curve, 0.0f,
        m_perspGeom.objW, m_perspGeom.objH, m_perspGeom.orgX, m_perspGeom.orgY,
        m_perspGeom.winW, m_perspGeom.winH, 0.0f, 0.0f
    };
    DrawImmediate(context, context->perspectivePipeline, context->captureTexture,
                  quad, 6, params, sizeof(params));
}

void SpriteBatch::ApplyDeuteranomaly(int percent)
{
    if (!m_ready || percent <= 0 || !m_device) return;
    if (percent > 100) percent = 100;
    Flush();
    MacMetalContext* context = (MacMetalContext*)m_device;
    if (!context->encoder || !context->drawable || !context->captureTexture) return;
    [context->encoder endEncoding];
    context->encoder = nil;

    id<MTLBlitCommandEncoder> blit = [context->commandBuffer blitCommandEncoder];
    [blit copyFromTexture:context->drawable.texture
              sourceSlice:0
              sourceLevel:0
             sourceOrigin:MTLOriginMake(0, 0, 0)
               sourceSize:MTLSizeMake(context->drawable.texture.width,
                                      context->drawable.texture.height, 1)
                 toTexture:context->captureTexture
          destinationSlice:0
          destinationLevel:0
         destinationOrigin:MTLOriginMake(0, 0, 0)];
    [blit endEncoding];

    BeginRenderPass(context, context->drawable.texture,
                    MTLLoadActionLoad, 0xFF000000u);
    SpriteVertex quad[6];
    const float xs[6] = { 0, 1280, 0, 0, 1280, 1280 };
    const float ys[6] = { 0, 0, 720, 720, 0, 720 };
    const float us[6] = { 0, 1, 0, 0, 1, 1 };
    const float vs[6] = { 0, 0, 1, 1, 0, 1 };
    for (int i = 0; i < 6; ++i) {
        quad[i].x = xs[i]; quad[i].y = ys[i]; quad[i].z = 0.0f; quad[i].w = 1.0f;
        quad[i].u = us[i]; quad[i].v = vs[i]; quad[i].color = 0xFFFFFFFFu;
    }
    const float strength = (float)percent * 0.01f;
    DrawImmediate(context, context->deuteranomalyPipeline,
                  context->captureTexture, quad, 6, &strength, sizeof(strength));
}

void SpriteBatch::SetPerspectiveGeometry(const PerspGeom& geometry)
{
    m_perspGeom = geometry;
}

void SpriteBatch::End()
{
    Flush();
}

void SpriteBatch::Present()
{
    if (!m_device) return;
    Flush();
    MacMetalContext* context = (MacMetalContext*)m_device;
    if (context->encoder) {
        [context->encoder endEncoding];
        context->encoder = nil;
    }
    if (context->commandBuffer && context->drawable) {
        const bool capture = MacMetalEncodeCapture(context);
        [context->commandBuffer presentDrawable:context->drawable];
        [context->commandBuffer commit];
        if (capture) MacMetalFinishCapture(context);
    }
    context->commandBuffer = nil;
    context->drawable = nil;
}

void SpriteBatch::SetupRenderState()
{
}

void SpriteBatch::Flush()
{
    if (!m_ready || m_vertexCount == 0) return;
    MacMetalContext* context = (MacMetalContext*)m_device;
    if (!context || !context->encoder || !context->spritePipeline ||
        !context->quadIndices) {
        m_vertexCount = 0;
        return;
    }
    id<MTLBuffer> vertices = [context->device
        newBufferWithBytes:m_vertices
                    length:(NSUInteger)m_vertexCount * sizeof(SpriteVertex)
                   options:MTLResourceStorageModeShared];
    if (!vertices) {
        m_vertexCount = 0;
        return;
    }
    id<MTLTexture> texture = m_currentTexture
        ? (__bridge id<MTLTexture>)m_currentTexture : context->whiteTexture;
    [context->encoder setRenderPipelineState:m_additive
        ? context->additivePipeline : context->spritePipeline];
    [context->encoder setVertexBuffer:vertices offset:0 atIndex:0];
    [context->encoder setFragmentTexture:texture atIndex:0];
    [context->encoder setFragmentSamplerState:m_pointSampling
        ? context->pointSampler : context->linearSampler atIndex:0];
    [context->encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                                  indexCount:(NSUInteger)(m_vertexCount / 4) * 6
                                   indexType:MTLIndexTypeUInt16
                                 indexBuffer:context->quadIndices
                           indexBufferOffset:0];
    m_vertexCount = 0;
}

} // namespace fnaf
