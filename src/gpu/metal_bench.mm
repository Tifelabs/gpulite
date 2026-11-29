#import "metal_bench.hpp"
#import <Metal/Metal.h>
#import <Foundation/Foundation.h>
#include <algorithm>
#include <chrono>
#include <cstdint>

namespace {

constexpr uint32_t kMatrixN   = 1024;
constexpr uint32_t kMemFloats = 64u * 1024u * 1024u;   // 256 MB per buffer (multiple of 4)
constexpr int      kRuns      = 3;                     // best-of-N after one warm-up

NSString* const kShaderSource = @R"MSL(
#include <metal_stdlib>
using namespace metal;

kernel void matmul(
  device const float* A [[ buffer(0) ]],
  device const float* B [[ buffer(1) ]],
  device       float* C [[ buffer(2) ]],
  constant     uint&  N [[ buffer(3) ]],
  uint2 gid [[ thread_position_in_grid ]]
) {
  if (gid.x >= N || gid.y >= N) return;
  float sum = 0.0f;
  for (uint k = 0; k < N; k++)
    sum += A[gid.y * N + k] * B[k * N + gid.x];
  C[gid.y * N + gid.x] = sum;
}

// float4 loads/stores: scalar copies cannot saturate memory bandwidth.
kernel void membench(
  device const float4* src [[ buffer(0) ]],
  device       float4* dst [[ buffer(1) ]],
  uint gid [[ thread_position_in_grid ]]
) {
  dst[gid] = src[gid];
}
)MSL";

// Runs one dispatch and returns its GPU execution time in seconds, or a
// negative value if the command buffer failed. Uses the GPU's own timestamps
// (falls back to wall-clock only if the driver reports none), so command
// buffer creation / scheduling overhead is not counted.
double timeDispatch(id<MTLCommandQueue> queue, void (^encode)(id<MTLComputeCommandEncoder>)) {
  auto w0 = std::chrono::steady_clock::now();
  id<MTLCommandBuffer> cb = [queue commandBuffer];
  id<MTLComputeCommandEncoder> enc = [cb computeCommandEncoder];
  encode(enc);
  [enc endEncoding];
  [cb commit];
  [cb waitUntilCompleted];
  auto w1 = std::chrono::steady_clock::now();

  if (cb.status != MTLCommandBufferStatusCompleted) return -1.0;
  double gpu = cb.GPUEndTime - cb.GPUStartTime;
  if (gpu > 0) return gpu;
  return std::chrono::duration<double>(w1 - w0).count();
}

// Warm-up run, then the best (fastest) of kRuns. Negative on failure.
double bestTime(id<MTLCommandQueue> queue, void (^encode)(id<MTLComputeCommandEncoder>)) {
  if (timeDispatch(queue, encode) < 0) return -1.0;
  double best = 1e30;
  for (int i = 0; i < kRuns; i++) {
    double t = timeDispatch(queue, encode);
    if (t < 0) return -1.0;
    best = std::min(best, t);
  }
  return best;
}

MetalBenchResult fail(MetalBenchResult r, const std::string& why) {
  r.supported = false;
  r.error = why;
  return r;
}

} // namespace

MetalBenchResult runMetalBenchmark() {
  MetalBenchResult result;
  result.matrixDim = kMatrixN;
  result.bufferMB  = (uint32_t)((uint64_t)kMemFloats * sizeof(float) / (1024 * 1024));

  id<MTLDevice> device = MTLCreateSystemDefaultDevice();
  if (!device) return fail(result, "No Metal device found");

  NSError* error = nil;
  id<MTLLibrary> lib = [device newLibraryWithSource:kShaderSource
                                            options:[[MTLCompileOptions alloc] init]
                                              error:&error];
  if (!lib)
    return fail(result, std::string("Shader compile failed: ") +
                        (error ? error.localizedDescription.UTF8String : "unknown"));

  id<MTLFunction> matmulFn   = [lib newFunctionWithName:@"matmul"];
  id<MTLFunction> membenchFn = [lib newFunctionWithName:@"membench"];
  if (!matmulFn || !membenchFn) return fail(result, "Shader functions not found");

  id<MTLComputePipelineState> matmulPSO   = [device newComputePipelineStateWithFunction:matmulFn   error:&error];
  id<MTLComputePipelineState> membenchPSO = [device newComputePipelineStateWithFunction:membenchFn error:&error];
  if (!matmulPSO || !membenchPSO) return fail(result, "Could not create compute pipelines");

  id<MTLCommandQueue> queue = [device newCommandQueue];
  if (!queue) return fail(result, "Could not create command queue");

  // ── Matrix multiply: compute throughput ──
  const uint32_t N = kMatrixN;
  const size_t matBytes = (size_t)N * N * sizeof(float);
  id<MTLBuffer> bufA = [device newBufferWithLength:matBytes options:MTLResourceStorageModeShared];
  id<MTLBuffer> bufB = [device newBufferWithLength:matBytes options:MTLResourceStorageModeShared];
  id<MTLBuffer> bufC = [device newBufferWithLength:matBytes options:MTLResourceStorageModeShared];
  id<MTLBuffer> bufN = [device newBufferWithBytes:&N length:sizeof(N) options:MTLResourceStorageModeShared];
  if (!bufA || !bufB || !bufC || !bufN) return fail(result, "Buffer allocation failed");

  float* pA = (float*)bufA.contents;
  float* pB = (float*)bufB.contents;
  for (uint32_t i = 0; i < N * N; i++) {
    pA[i] = (float)(i % 7) * 0.1f;
    pB[i] = (float)(i % 5) * 0.1f;
  }

  // 2-D threadgroup (width = SIMD width) so neighbouring threads read neighbouring B elements.
  NSUInteger tw = matmulPSO.threadExecutionWidth;
  NSUInteger th = std::max<NSUInteger>(1, std::min<NSUInteger>(8, matmulPSO.maxTotalThreadsPerThreadgroup / tw));

  double matmulSecs = bestTime(queue, ^(id<MTLComputeCommandEncoder> enc) {
    [enc setComputePipelineState:matmulPSO];
    [enc setBuffer:bufA offset:0 atIndex:0];
    [enc setBuffer:bufB offset:0 atIndex:1];
    [enc setBuffer:bufC offset:0 atIndex:2];
    [enc setBuffer:bufN offset:0 atIndex:3];
    [enc dispatchThreads:MTLSizeMake(N, N, 1) threadsPerThreadgroup:MTLSizeMake(tw, th, 1)];
  });
  if (matmulSecs <= 0) return fail(result, "Matrix-multiply command buffer failed");

  // 2*N^3 floating point operations (one multiply + one add per inner step)
  result.gflops = (float)((2.0 * N * N * N) / matmulSecs / 1e9);

  // ── Buffer copy: memory bandwidth ──
  const size_t memBytes = (size_t)kMemFloats * sizeof(float);
  id<MTLBuffer> bufSrc = [device newBufferWithLength:memBytes options:MTLResourceStorageModeShared];
  id<MTLBuffer> bufDst = [device newBufferWithLength:memBytes options:MTLResourceStorageModeShared];
  if (!bufSrc || !bufDst) return fail(result, "Buffer allocation failed (not enough memory?)");

  float* pSrc = (float*)bufSrc.contents;
  for (uint32_t i = 0; i < kMemFloats; i++) pSrc[i] = (float)i;

  const NSUInteger vecCount = kMemFloats / 4;               // float4 elements
  NSUInteger tg = std::min<NSUInteger>(1024, membenchPSO.maxTotalThreadsPerThreadgroup);

  double memSecs = bestTime(queue, ^(id<MTLComputeCommandEncoder> enc) {
    [enc setComputePipelineState:membenchPSO];
    [enc setBuffer:bufSrc offset:0 atIndex:0];
    [enc setBuffer:bufDst offset:0 atIndex:1];
    [enc dispatchThreads:MTLSizeMake(vecCount, 1, 1) threadsPerThreadgroup:MTLSizeMake(tg, 1, 1)];
  });
  if (memSecs <= 0) return fail(result, "Bandwidth command buffer failed");

  result.bandwidth_gb = (float)((2.0 * memBytes) / memSecs / 1e9);   // read + write

  result.supported = true;
  return result;
}
