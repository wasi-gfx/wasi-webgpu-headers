#include "webgpu/webgpu.h"

#include <stdlib.h>
#include <stdnoreturn.h>
#include <string.h>

#include "imports.h"
#include "async_futures.h"

noreturn void todo() { abort(); }

noreturn void unreachable() { abort(); }

noreturn void oom() { abort(); }

typedef struct WGPUAdapterImpl {
    wasi_webgpu_webgpu_own_gpu_adapter_t adapter;
    uint32_t refCount;
} WGPUAdapterImpl;
typedef struct WGPUBindGroupImpl {
    wasi_webgpu_webgpu_own_gpu_bind_group_t bind_group;
    uint32_t refCount;
} WGPUBindGroupImpl;
typedef struct WGPUBindGroupLayoutImpl {
    wasi_webgpu_webgpu_own_gpu_bind_group_layout_t bind_group_layout;
    uint32_t refCount;
} WGPUBindGroupLayoutImpl;
// A range from getMappedRange(), live until unmap.
typedef struct MappedView {
    // [start, end) of the buffer
    uint64_t start;
    uint64_t end;
    // the copy handed out
    uint8_t* data;
    // from wgpuBufferGetMappedRange, copied back on unmap
    bool writable;
} MappedView;
typedef struct WGPUBufferImpl {
    wasi_webgpu_webgpu_own_gpu_buffer_t buffer;
    uint32_t refCount;
    MappedView* views;
    size_t views_len;
    size_t views_cap;
    wasi_webgpu_webgpu_gpu_map_mode_t map_mode;
} WGPUBufferImpl;
typedef struct WGPUCommandBufferImpl {
    wasi_webgpu_webgpu_own_gpu_command_buffer_t command_buffer;
    uint32_t refCount;
} WGPUCommandBufferImpl;
typedef struct WGPUCommandEncoderImpl {
    wasi_webgpu_webgpu_own_gpu_command_encoder_t command_encoder;
    uint32_t refCount;
} WGPUCommandEncoderImpl;
typedef struct WGPUComputePassEncoderImpl {
    wasi_webgpu_webgpu_own_gpu_compute_pass_encoder_t compute_pass_encoder;
    uint32_t refCount;
} WGPUComputePassEncoderImpl;
typedef struct WGPUComputePipelineImpl {
    wasi_webgpu_webgpu_own_gpu_compute_pipeline_t compute_pipeline;
    uint32_t refCount;
} WGPUComputePipelineImpl;
typedef struct WGPUDeviceImpl {
    wasi_webgpu_webgpu_own_gpu_device_t device;
    uint32_t refCount;
} WGPUDeviceImpl;
typedef struct WGPUInstanceImpl {
    wasi_webgpu_webgpu_own_gpu_t gpu;
    uint32_t refCount;
    wasi_webgpu_webgpu_own_wgsl_language_features_t wgslFeatures;
    bool hasWgslFeatures;
} WGPUInstanceImpl;
typedef struct WGPUPipelineLayoutImpl {
    wasi_webgpu_webgpu_own_gpu_pipeline_layout_t pipeline_layout;
    uint32_t refCount;
} WGPUPipelineLayoutImpl;
typedef struct WGPUQuerySetImpl {
    wasi_webgpu_webgpu_own_gpu_query_set_t query_set;
    uint32_t refCount;
} WGPUQuerySetImpl;
typedef struct WGPUQueueImpl {
    wasi_webgpu_webgpu_own_gpu_queue_t queue;
    uint32_t refCount;
} WGPUQueueImpl;
typedef struct WGPURenderBundleImpl {
    wasi_webgpu_webgpu_own_gpu_render_bundle_t render_bundle;
    uint32_t refCount;
} WGPURenderBundleImpl;
typedef struct WGPURenderBundleEncoderImpl {
    wasi_webgpu_webgpu_own_gpu_render_bundle_encoder_t render_bundle_encoder;
    uint32_t refCount;
} WGPURenderBundleEncoderImpl;
typedef struct WGPURenderPassEncoderImpl {
    wasi_webgpu_webgpu_own_gpu_render_pass_encoder_t render_pass_encoder;
    uint32_t refCount;
} WGPURenderPassEncoderImpl;
typedef struct WGPURenderPipelineImpl {
    wasi_webgpu_webgpu_own_gpu_render_pipeline_t render_pipeline;
    uint32_t refCount;
} WGPURenderPipelineImpl;
typedef struct WGPUSamplerImpl {
    wasi_webgpu_webgpu_own_gpu_sampler_t sampler;
    uint32_t refCount;
} WGPUSamplerImpl;
typedef struct WGPUShaderModuleImpl {
    wasi_webgpu_webgpu_own_gpu_shader_module_t module;
    uint32_t refCount;
} WGPUShaderModuleImpl;
// typedef struct WGPUSurfaceImpl {
// } WGPUSurfaceImpl;
typedef struct WGPUTextureImpl {
    wasi_webgpu_webgpu_own_gpu_texture_t texture;
    uint32_t refCount;
} WGPUTextureImpl;
typedef struct WGPUTextureViewImpl {
    wasi_webgpu_webgpu_own_gpu_texture_view_t texture_view;
    uint32_t refCount;
} WGPUTextureViewImpl;

static void adapterInfoWasiToNative(wasi_webgpu_webgpu_own_gpu_adapter_info_t info_wasi, WGPUAdapterInfo* info);
static imports_string_t stringNativeToWasi(WGPUStringView const* label);
static imports_option_string_t optionalStringNativeToWasi(WGPUStringView const* label);
static WGPUStringView stringWasiToNative(imports_string_t const* string_wasi);
static imports_option_string_t featureLevelNativeToWasi(WGPUFeatureLevel featureLevel);
static wasi_webgpu_webgpu_option_gpu_power_preference_t powerPreferenceNativeToWasi(WGPUPowerPreference powerPreference);
static wasi_webgpu_webgpu_gpu_feature_name_t featureNativeToWasi(WGPUFeatureName const feature);
static imports_string_t featureNativeToWasiString(WGPUFeatureName const feature);
static WGPUFeatureName featureWasiToNative(wasi_webgpu_webgpu_gpu_feature_name_t const feature);
static wasi_webgpu_webgpu_option_own_record_option_gpu_size64_t limitsNativeToWasi(WGPULimits const* limits_native);
static void limitsWasiToNative(wasi_webgpu_webgpu_own_gpu_supported_limits_t wasi_limits, WGPULimits* limits);
static WGPUBufferMapState bufferMapStateWasiToNative(wasi_webgpu_webgpu_gpu_buffer_map_state_t const buffer_map_state);
static wasi_webgpu_webgpu_gpu_buffer_usage_t bufferUsageNativeToWasi(WGPUBufferUsage usage);
static WGPUBufferUsage bufferUsageWasiToNative(wasi_webgpu_webgpu_gpu_buffer_usage_t wasi);
static wasi_webgpu_webgpu_gpu_map_mode_t mapModeNativeToWasi(WGPUMapMode mode);
static wasi_webgpu_webgpu_option_gpu_buffer_binding_layout_t bufferBindingLayoutNativeToWasi(WGPUBufferBindingLayout const* layout);
static wasi_webgpu_webgpu_option_gpu_sampler_binding_layout_t samplerBindingLayoutNativeToWasi(WGPUSamplerBindingLayout const* layout);
static wasi_webgpu_webgpu_option_gpu_texture_binding_layout_t textureBindingLayoutNativeToWasi(WGPUTextureBindingLayout const* layout);
static wasi_webgpu_webgpu_option_gpu_storage_texture_binding_layout_t storageTextureBindingLayoutNativeToWasi(WGPUStorageTextureBindingLayout const* layout);

// the zero a WGPU_*_CALLBACK_INFO_INIT leaves behind means the app never picked one.
static void validateCallbackMode(WGPUCallbackMode mode) {
    switch (mode) {
    case WGPUCallbackMode_WaitAnyOnly:
    case WGPUCallbackMode_AllowProcessEvents:
    case WGPUCallbackMode_AllowSpontaneous:
        return;
    default:
        // callback mode must be set explicitly
        abort();
    }
}

// TODO: scope the registry per instance to allow multiple instances.
static bool g_instanceLive = false;

WGPUInstance wgpuCreateInstance(WGPUInstanceDescriptor const* descriptor) {
    if (g_instanceLive) abort();
    WGPUInstanceImpl* instance = malloc(sizeof(WGPUInstanceImpl));
    if (!instance) oom();
    instance->refCount = 1;
    instance->gpu = wasi_webgpu_webgpu_get_gpu();
    instance->hasWgslFeatures = false;
    g_instanceLive = true;
    return instance;
}

// WGPUStatus wgpuGetInstanceCapabilities(WGPUInstanceCapabilities* capabilities)
// {
// }

// WGPUProc wgpuGetProcAddress(WGPUStringView procName)
// {
// }

// void wgpuAdapterGetFeatures(WGPUAdapter adapter, WGPUSupportedFeatures* features)
// {
// }

WGPUStatus wgpuAdapterGetInfo(WGPUAdapter adapter, WGPUAdapterInfo* info) {
    if (!adapter || !info) unreachable();
    adapterInfoWasiToNative(
        wasi_webgpu_webgpu_method_gpu_adapter_info(wasi_webgpu_webgpu_borrow_gpu_adapter(adapter->adapter)),
        info
    );
    return WGPUStatus_Success;
}

WGPUStatus wgpuAdapterGetLimits(WGPUAdapter adapter, WGPULimits* limits) {
    if (!adapter || !limits) unreachable();
    wasi_webgpu_webgpu_own_gpu_supported_limits_t wasi_limits =
        wasi_webgpu_webgpu_method_gpu_adapter_limits(wasi_webgpu_webgpu_borrow_gpu_adapter(adapter->adapter));
    limitsWasiToNative(wasi_limits, limits);
    wasi_webgpu_webgpu_gpu_supported_limits_drop_own(wasi_limits);
    return WGPUStatus_Success;
}

WGPUBool wgpuAdapterHasFeature(WGPUAdapter adapter, WGPUFeatureName feature) {
    if (!adapter) unreachable();
    imports_string_t feature_wasi_string = featureNativeToWasiString(feature);
    wasi_webgpu_webgpu_own_gpu_supported_features_t available_features =
        wasi_webgpu_webgpu_method_gpu_adapter_features(wasi_webgpu_webgpu_borrow_gpu_adapter(adapter->adapter));
    bool has_feature = wasi_webgpu_webgpu_method_gpu_supported_features_has(
        wasi_webgpu_webgpu_borrow_gpu_supported_features(available_features),
        &feature_wasi_string
    );
    // Free allocated resources
    imports_string_free(&feature_wasi_string);
    wasi_webgpu_webgpu_gpu_supported_features_drop_own(available_features);
    return has_feature;
}

static void onRequestDeviceDone(void* result_untyped, void* userdata) {
    wasi_webgpu_webgpu_result_own_gpu_device_request_device_error_t* result = result_untyped;
    WGPURequestDeviceCallbackInfo cb = *(WGPURequestDeviceCallbackInfo*)userdata;
    if (result->is_err) {
        wasi_webgpu_webgpu_request_device_error_t err = result->val.err;
        WGPUStringView message = stringWasiToNative(&err.message);
        cb.callback(WGPURequestDeviceStatus_Error, NULL, message, cb.userdata1, cb.userdata2);
        free((void*)message.data);
        wasi_webgpu_webgpu_request_device_error_free(&err);
        return;
    }

    WGPUDeviceImpl* device = malloc(sizeof(WGPUDeviceImpl));
    if (!device) oom();
    device->refCount = 1;
    device->device = result->val.ok;
    cb.callback(WGPURequestDeviceStatus_Success, device, WGPU_STRING_VIEW_INIT, cb.userdata1, cb.userdata2);
}

static uint32_t callRequestDevice(void* args, void* result) {
    return wasi_webgpu_webgpu_method_gpu_adapter_request_device(args, result);
}

static void freeRequestDeviceArgs(void* args_untyped) {
    wasi_webgpu_webgpu_method_gpu_adapter_request_device_args_t* args = args_untyped;
    if (args->descriptor.is_some) {
        wasi_webgpu_webgpu_gpu_device_descriptor_free(&args->descriptor.val);
    }
}

WGPUFuture wgpuAdapterRequestDevice(
    WGPUAdapter adapter,
    WGPUDeviceDescriptor const* descriptor,
    WGPURequestDeviceCallbackInfo callbackInfo
) {
    if (!adapter) unreachable();
    validateCallbackMode(callbackInfo.mode);

    wasi_webgpu_webgpu_gpu_device_descriptor_t descriptor_wasi = {};

    if (descriptor) {
        descriptor_wasi.required_limits = limitsNativeToWasi(descriptor->requiredLimits);

        descriptor_wasi.label = optionalStringNativeToWasi(&descriptor->label);

        if (descriptor->requiredFeatures) {
            descriptor_wasi.required_features.is_some = true;
            descriptor_wasi.required_features.val = (wasi_webgpu_webgpu_list_gpu_feature_name_t){
                .ptr = malloc(descriptor->requiredFeatureCount * sizeof(wasi_webgpu_webgpu_gpu_feature_name_t)),
                .len = descriptor->requiredFeatureCount,
            };
            if (!descriptor_wasi.required_features.val.ptr) oom();

            for (size_t i = 0; i < descriptor->requiredFeatureCount; i++) {
                descriptor_wasi.required_features.val.ptr[i] = featureNativeToWasi(descriptor->requiredFeatures[i]);
            }
        }
    }

    WGPURequestDeviceCallbackInfo* cb = malloc(sizeof *cb);
    if (!cb) oom();
    *cb = callbackInfo;

    wasi_webgpu_webgpu_method_gpu_adapter_request_device_args_t args = {
        .self = wasi_webgpu_webgpu_borrow_gpu_adapter(adapter->adapter),
        .descriptor = {.is_some = descriptor != NULL, .val = descriptor_wasi},
    };
    return (WGPUFuture){.id = async_call((async_call_desc){
        .call = &callRequestDevice,
        .args = &args,
        .args_size = sizeof args,
        .args_free = &freeRequestDeviceArgs,
        .result_size = sizeof(wasi_webgpu_webgpu_result_own_gpu_device_request_device_error_t),
        .on_done = &onRequestDeviceDone,
        .userdata = cb,
        .tag = (uint32_t)callbackInfo.mode,
    })};
}

void wgpuAdapterAddRef(WGPUAdapter adapter) {
    if (!adapter) unreachable();
    adapter->refCount++;
}

void wgpuAdapterRelease(WGPUAdapter adapter) {
    if (!adapter) unreachable();
    if (adapter->refCount == 0) unreachable();
    adapter->refCount--;
    if (adapter->refCount == 0) {
        wasi_webgpu_webgpu_gpu_adapter_drop_own(adapter->adapter);
        free(adapter);
    }
}

void wgpuAdapterInfoFreeMembers(WGPUAdapterInfo adapterInfo) {
    if (adapterInfo.vendor.data) free((void*)adapterInfo.vendor.data);
    if (adapterInfo.architecture.data) free((void*)adapterInfo.architecture.data);
    if (adapterInfo.device.data) free((void*)adapterInfo.device.data);
    if (adapterInfo.description.data) free((void*)adapterInfo.description.data);
}

// void wgpuBindGroupSetLabel(WGPUBindGroup bindGroup, WGPUStringView label)
// {
// }

void wgpuBindGroupAddRef(WGPUBindGroup bindGroup) {
    if (!bindGroup) unreachable();
    bindGroup->refCount++;
}

void wgpuBindGroupRelease(WGPUBindGroup bindGroup) {
    if (!bindGroup) unreachable();
    if (bindGroup->refCount == 0) unreachable();
    bindGroup->refCount--;
    if (bindGroup->refCount == 0) {
        wasi_webgpu_webgpu_gpu_bind_group_drop_own(bindGroup->bind_group);
        free(bindGroup);
    }
}

// void wgpuBindGroupLayoutSetLabel(WGPUBindGroupLayout bindGroupLayout, WGPUStringView label)
// {
// }

void wgpuBindGroupLayoutAddRef(WGPUBindGroupLayout bindGroupLayout) {
    if (!bindGroupLayout) unreachable();
    bindGroupLayout->refCount++;
}

void wgpuBindGroupLayoutRelease(WGPUBindGroupLayout bindGroupLayout) {
    if (!bindGroupLayout) unreachable();
    if (bindGroupLayout->refCount == 0) unreachable();
    bindGroupLayout->refCount--;
    if (bindGroupLayout->refCount == 0) {
        wasi_webgpu_webgpu_gpu_bind_group_layout_drop_own(bindGroupLayout->bind_group_layout);
        free(bindGroupLayout);
    }
}

static void freeBufferRanges(WGPUBuffer buffer) {
    for (size_t i = 0; i < buffer->views_len; i++) free(buffer->views[i].data);
    free(buffer->views);
    buffer->views = NULL;
    buffer->views_len = 0;
    buffer->views_cap = 0;
}

void wgpuBufferDestroy(WGPUBuffer buffer) {
    if (!buffer) return;
    freeBufferRanges(buffer);
    wasi_webgpu_webgpu_method_gpu_buffer_destroy(wasi_webgpu_webgpu_borrow_gpu_buffer(buffer->buffer));
}

WGPUBufferMapState wgpuBufferGetMapState(WGPUBuffer buffer) {
    if (!buffer) unreachable();
    wasi_webgpu_webgpu_borrow_gpu_buffer_t buffer_borrowed = wasi_webgpu_webgpu_borrow_gpu_buffer(buffer->buffer);
    wasi_webgpu_webgpu_gpu_buffer_map_state_t state_wasi =
        wasi_webgpu_webgpu_method_gpu_buffer_map_state(buffer_borrowed);
    return bufferMapStateWasiToNative(state_wasi);
}

// Checks whether [offset, offset + size) overlaps a live view.
// https://www.w3.org/TR/webgpu/#dom-gpubuffer-getmappedrange
// > - [offset, offset + rangeSize) does not overlap another range in this.[[mapping]].views.
static bool overlapsView(WGPUBuffer buffer, uint64_t offset, uint64_t size) {
    if (size == 0) return false;
    for (size_t i = 0; i < buffer->views_len; i++) {
        MappedView view = buffer->views[i];
        if (offset < view.end && view.start < offset + size) return true;
    }
    return false;
}

static void addView(WGPUBuffer buffer, MappedView view) {
    if (buffer->views_len == buffer->views_cap) {
        size_t cap = buffer->views_cap ? buffer->views_cap * 2 : 4;
        MappedView* views = realloc(buffer->views, cap * sizeof *views);
        if (!views) oom();
        buffer->views = views;
        buffer->views_cap = cap;
    }
    buffer->views[buffer->views_len++] = view;
}

// Non-NULL result for empty ranges, since NULL means failure.
// https://github.com/webgpu-native/webgpu-headers/blob/main/doc/articles/BufferMapping.md#mapped-range-behavior
// > Fail (return `NULL` or `WGPUStatus_Error`) [...]
static uint8_t empty_range;

void const* wgpuBufferGetConstMappedRange(WGPUBuffer buffer, size_t offset, size_t size) {
    if (!buffer) unreachable();

    // https://github.com/webgpu-native/webgpu-headers/blob/main/doc/articles/BufferMapping.md#mapped-range-behavior
    // > Fail (return `NULL` [...]) [...] if:
    // > - [...] (buffer is not mapped, [...])
    if (wgpuBufferGetMapState(buffer) != WGPUBufferMapState_Mapped) return NULL;
    // > - There is any content-timeline error, as defined in the WebGPU specification for `getMappedRange()`, given the same buffer, offset, and size (buffer is not mapped, alignment constraints, overlaps, etc.)
    // Overlaps are checked here, the host checks the rest.
    // Views are within the buffer, so this reaches to its end for WGPU_WHOLE_MAP_SIZE.
    uint64_t check_size = size == WGPU_WHOLE_MAP_SIZE ? UINT64_MAX - offset : size;
    if (overlapsView(buffer, offset, check_size)) return NULL;

    wasi_webgpu_webgpu_gpu_size64_t offset_wasi = (wasi_webgpu_webgpu_gpu_size64_t)offset;
    wasi_webgpu_webgpu_gpu_size64_t size_wasi = (wasi_webgpu_webgpu_gpu_size64_t)size;
    imports_list_u8_t range;
    wasi_webgpu_webgpu_get_mapped_range_error_t err;

    bool success = wasi_webgpu_webgpu_method_gpu_buffer_get_mapped_range_get_with_copy(
        wasi_webgpu_webgpu_borrow_gpu_buffer(buffer->buffer),
        &offset_wasi,
        // none means to the end of the buffer
        size == WGPU_WHOLE_MAP_SIZE ? NULL : &size_wasi,
        &range,
        &err
    );

    if (!success) {
        wasi_webgpu_webgpu_get_mapped_range_error_free(&err);
        todo();
    }

    if (range.len == 0) return &empty_range;

    addView(buffer, (MappedView){
        .start = offset,
        .end = (uint64_t)offset + range.len,
        .data = range.ptr,
        .writable = false,
    });
    return range.ptr;
}

void* wgpuBufferGetMappedRange(WGPUBuffer buffer, size_t offset, size_t size) {
    if (!buffer) unreachable();

    // https://github.com/webgpu-native/webgpu-headers/blob/main/doc/articles/BufferMapping.md#mapped-range-behavior
    // > Fail (return `NULL` [...]) [...] if:
    // > - [...] (buffer is not mapped, [...])
    if (wgpuBufferGetMapState(buffer) != WGPUBufferMapState_Mapped) return NULL;
    // > - wgpuBufferGetMappedRange [...] is called, but the buffer is not mapped with @ref WGPUMapMode_Write.
    if (!(buffer->map_mode & WASI_WEBGPU_WEBGPU_GPU_MAP_MODE_WRITE)) return NULL;

    uint64_t buffer_size = wgpuBufferGetSize(buffer);
    uint64_t len = size == WGPU_WHOLE_MAP_SIZE && offset <= buffer_size ? buffer_size - offset : size;
    // The host is not called for this range, so its checks have to be done here.
    // https://www.w3.org/TR/webgpu/#dom-gpubuffer-getmappedrange
    // > 2. If any of the following conditions are unsatisfied, throw an OperationError and return.
    // > - offset is a multiple of 8.
    // > - rangeSize is a multiple of 4.
    // > - offset ≥ this.[[mapping]].range[0].
    // > - offset + rangeSize ≤ this.[[mapping]].range[1].
    // TODO: check against the mapAsync range, not the whole buffer
    if (offset % 8 != 0 || len % 4 != 0 || offset > buffer_size || len > buffer_size - offset) return NULL;
    // > - [offset, offset + rangeSize) does not overlap another range in this.[[mapping]].views.
    if (overlapsView(buffer, offset, len)) return NULL;

    if (len > SIZE_MAX) return NULL;

    if (len == 0) return &empty_range;

    // Start from zeros instead of the buffer's contents, to avoid reading write-mapped memory, which can be slow.
    // This deviates from the spec, but follows Emscripten.
    // https://dawn.googlesource.com/dawn/+/f71aade802862921933aa26ed83c9e15aa249ced/third_party/emdawnwebgpu/pkg/webgpu/src/library_webgpu.js#1063
    uint8_t* data = calloc((size_t)len, 1);
    if (!data) oom();

    addView(buffer, (MappedView){
        .start = offset,
        .end = offset + len,
        .data = data,
        .writable = true,
    });
    return data;
}

uint64_t wgpuBufferGetSize(WGPUBuffer buffer) {
    if (!buffer) unreachable();
    return wasi_webgpu_webgpu_method_gpu_buffer_size(wasi_webgpu_webgpu_borrow_gpu_buffer(buffer->buffer));
}

WGPUBufferUsage wgpuBufferGetUsage(WGPUBuffer buffer) {
    if (!buffer) unreachable();
    wasi_webgpu_webgpu_gpu_buffer_usage_t usage =
        wasi_webgpu_webgpu_method_gpu_buffer_usage(wasi_webgpu_webgpu_borrow_gpu_buffer(buffer->buffer));
    return bufferUsageWasiToNative(usage);
}

typedef struct MapAsyncState {
    WGPUBufferMapCallbackInfo cb;
    WGPUBuffer buffer;
    wasi_webgpu_webgpu_gpu_map_mode_t mode;
} MapAsyncState;

static void onMapAsyncDone(void* result_untyped, void* userdata) {
    wasi_webgpu_webgpu_result_void_map_async_error_t* result = result_untyped;
    MapAsyncState* state = userdata;
    WGPUBufferMapCallbackInfo cb = state->cb;
    if (result->is_err) {
        wasi_webgpu_webgpu_map_async_error_t err = result->val.err;
        WGPUMapAsyncStatus status;
        switch (err.kind.tag) {
        case WASI_WEBGPU_WEBGPU_MAP_ASYNC_ERROR_KIND_ABORT_ERROR:
            status = WGPUMapAsyncStatus_Aborted;
            break;
        // webgpu.h has no operation/range error variants; map them to a generic error
        default:
            status = WGPUMapAsyncStatus_Error;
            break;
        }
        WGPUStringView message = stringWasiToNative(&err.message);
        cb.callback(status, message, cb.userdata1, cb.userdata2);
        free((void*)message.data);
        wasi_webgpu_webgpu_map_async_error_free(&err);
        wgpuBufferRelease(state->buffer);
        return;
    }

    state->buffer->map_mode = state->mode;
    cb.callback(WGPUMapAsyncStatus_Success, WGPU_STRING_VIEW_INIT, cb.userdata1, cb.userdata2);
    wgpuBufferRelease(state->buffer);
}

static uint32_t callMapAsync(void* args, void* result) {
    return wasi_webgpu_webgpu_method_gpu_buffer_map_async(args, result);
}

WGPUFuture wgpuBufferMapAsync(
    WGPUBuffer buffer,
    WGPUMapMode mode,
    size_t offset,
    size_t size,
    WGPUBufferMapCallbackInfo callbackInfo
) {
    if (!buffer) unreachable();
    validateCallbackMode(callbackInfo.mode);

    wasi_webgpu_webgpu_gpu_map_mode_t mode_wasi = mapModeNativeToWasi(mode);
    wasi_webgpu_webgpu_gpu_size64_t offset_wasi = (wasi_webgpu_webgpu_gpu_size64_t)offset;
    wasi_webgpu_webgpu_gpu_size64_t size_wasi = (wasi_webgpu_webgpu_gpu_size64_t)size;

    MapAsyncState* state = malloc(sizeof *state);
    if (!state) oom();
    *state = (MapAsyncState){
        .cb = callbackInfo,
        .buffer = buffer,
        .mode = mode_wasi
    };
    // keep alive while future is pending
    wgpuBufferAddRef(buffer);

    wasi_webgpu_webgpu_method_gpu_buffer_map_async_args_t args = {
        .self = wasi_webgpu_webgpu_borrow_gpu_buffer(buffer->buffer),
        .mode = mode_wasi,
        .offset = {.is_some = true, .val = offset_wasi},
        .size = {.is_some = size != WGPU_WHOLE_MAP_SIZE, .val = size_wasi},
    };
    return (WGPUFuture){.id = async_call((async_call_desc){
        .call = &callMapAsync,
        .args = &args,
        .args_size = sizeof args,
        .result_size = sizeof(wasi_webgpu_webgpu_result_void_map_async_error_t),
        .on_done = &onMapAsyncDone,
        .userdata = state,
        .tag = (uint32_t)callbackInfo.mode,
    })};
}

// WGPUStatus wgpuBufferReadMappedRange(WGPUBuffer buffer, size_t offset, void* data, size_t size)
// {
// }

// void wgpuBufferSetLabel(WGPUBuffer buffer, WGPUStringView label)
// {
// }

void wgpuBufferUnmap(WGPUBuffer buffer) {
    if (!buffer) unreachable();

    // since we don't have memory mapping yet, we need to copy the mapped ranges back to the buffer before unmapping
    for (size_t i = 0; i < buffer->views_len; i++) {
        MappedView view = buffer->views[i];
        if (!view.writable) continue;
        imports_list_u8_t data = {.ptr = view.data, .len = (size_t)(view.end - view.start)};
        wasi_webgpu_webgpu_gpu_size64_t range_offset = view.start;
        wasi_webgpu_webgpu_gpu_size64_t range_size = view.end - view.start;
        wasi_webgpu_webgpu_get_mapped_range_error_t err_set;
        bool success_set = wasi_webgpu_webgpu_method_gpu_buffer_get_mapped_range_set_with_copy(
            wasi_webgpu_webgpu_borrow_gpu_buffer(buffer->buffer),
            &data,
            &range_offset,
            &range_size,
            &err_set
        );

        if (!success_set) {
            wasi_webgpu_webgpu_get_mapped_range_error_free(&err_set);
            todo();
        }
    }
    freeBufferRanges(buffer);

    wasi_webgpu_webgpu_unmap_error_t err_unmap;
    bool success_unmap =
        wasi_webgpu_webgpu_method_gpu_buffer_unmap(wasi_webgpu_webgpu_borrow_gpu_buffer(buffer->buffer), &err_unmap);

    if (!success_unmap) {
        wasi_webgpu_webgpu_unmap_error_free(&err_unmap);
        todo();
    }
    buffer->map_mode = 0;
}

// WGPUStatus wgpuBufferWriteMappedRange(WGPUBuffer buffer, size_t offset, void const* data, size_t size)
// {
// }

void wgpuBufferAddRef(WGPUBuffer buffer) {
    if (!buffer) unreachable();
    buffer->refCount++;
}

void wgpuBufferRelease(WGPUBuffer buffer) {
    if (!buffer) unreachable();
    if (buffer->refCount == 0) unreachable();
    buffer->refCount--;
    if (buffer->refCount == 0) {
        freeBufferRanges(buffer);
        wasi_webgpu_webgpu_gpu_buffer_drop_own(buffer->buffer);
        free(buffer);
    }
}

// void wgpuCommandBufferSetLabel(WGPUCommandBuffer commandBuffer, WGPUStringView label)
// {
// }

void wgpuCommandBufferAddRef(WGPUCommandBuffer commandBuffer) {
    if (!commandBuffer) unreachable();
    commandBuffer->refCount++;
}

void wgpuCommandBufferRelease(WGPUCommandBuffer commandBuffer) {
    if (!commandBuffer) unreachable();
    if (commandBuffer->refCount == 0) unreachable();
    commandBuffer->refCount--;
    if (commandBuffer->refCount == 0) {
        wasi_webgpu_webgpu_gpu_command_buffer_drop_own(commandBuffer->command_buffer);
        free(commandBuffer);
    }
}

WGPUComputePassEncoder
wgpuCommandEncoderBeginComputePass(WGPUCommandEncoder commandEncoder, WGPUComputePassDescriptor const* descriptor) {
    if (!commandEncoder) unreachable();

    wasi_webgpu_webgpu_gpu_compute_pass_descriptor_t descriptor_wasi = {};

    if (descriptor) {
        descriptor_wasi.label = optionalStringNativeToWasi(&descriptor->label);
        if (descriptor->timestampWrites) {
            if (!descriptor->timestampWrites->querySet) unreachable();

            WGPUPassTimestampWrites const* writesNative = descriptor->timestampWrites;
            wasi_webgpu_webgpu_gpu_compute_pass_timestamp_writes_t* writes_wasi = &descriptor_wasi.timestamp_writes.val;

            descriptor_wasi.timestamp_writes.is_some = true;
            writes_wasi->query_set = wasi_webgpu_webgpu_borrow_gpu_query_set(writesNative->querySet->query_set);
            writes_wasi->beginning_of_pass_write_index.is_some =
                writesNative->beginningOfPassWriteIndex != WGPU_QUERY_SET_INDEX_UNDEFINED;
            if (writes_wasi->beginning_of_pass_write_index.is_some) {
                writes_wasi->beginning_of_pass_write_index.val = writesNative->beginningOfPassWriteIndex;
            }
            writes_wasi->end_of_pass_write_index.is_some =
                writesNative->endOfPassWriteIndex != WGPU_QUERY_SET_INDEX_UNDEFINED;
            if (writes_wasi->end_of_pass_write_index.is_some) {
                writes_wasi->end_of_pass_write_index.val = writesNative->endOfPassWriteIndex;
            }
        }
    };

    wasi_webgpu_webgpu_own_gpu_compute_pass_encoder_t compute_pass_encoder =
        wasi_webgpu_webgpu_method_gpu_command_encoder_begin_compute_pass(
            wasi_webgpu_webgpu_borrow_gpu_command_encoder(commandEncoder->command_encoder),
            descriptor ? &descriptor_wasi : NULL
        );

    wasi_webgpu_webgpu_gpu_compute_pass_descriptor_free(&descriptor_wasi);

    WGPUComputePassEncoderImpl* compute_pass_encoder_struct = malloc(sizeof(WGPUComputePassEncoderImpl));
    if (!compute_pass_encoder_struct) oom();
    compute_pass_encoder_struct->compute_pass_encoder = compute_pass_encoder;
    compute_pass_encoder_struct->refCount = 1;
    return compute_pass_encoder_struct;
}

// WGPURenderPassEncoder wgpuCommandEncoderBeginRenderPass(WGPUCommandEncoder commandEncoder,
//     WGPURenderPassDescriptor const* descriptor)
// {
// }

void wgpuCommandEncoderClearBuffer(
    WGPUCommandEncoder commandEncoder,
    WGPUBuffer buffer,
    uint64_t offset,
    uint64_t size
) {
    if (!commandEncoder || !buffer) unreachable();
    wasi_webgpu_webgpu_method_gpu_command_encoder_clear_buffer(
        wasi_webgpu_webgpu_borrow_gpu_command_encoder(commandEncoder->command_encoder),
        wasi_webgpu_webgpu_borrow_gpu_buffer(buffer->buffer),
        &offset,
        // none means to the end of the buffer
        size == WGPU_WHOLE_SIZE ? NULL : &size
    );
}

void wgpuCommandEncoderCopyBufferToBuffer(
    WGPUCommandEncoder commandEncoder,
    WGPUBuffer source,
    uint64_t sourceOffset,
    WGPUBuffer destination,
    uint64_t destinationOffset,
    uint64_t size
) {
    if (!commandEncoder || !source || !destination) unreachable();
    wasi_webgpu_webgpu_method_gpu_command_encoder_copy_buffer_to_buffer(
        wasi_webgpu_webgpu_borrow_gpu_command_encoder(commandEncoder->command_encoder),
        wasi_webgpu_webgpu_borrow_gpu_buffer(source->buffer),
        &sourceOffset,
        wasi_webgpu_webgpu_borrow_gpu_buffer(destination->buffer),
        &destinationOffset,
        &size
    );
}

// void wgpuCommandEncoderCopyBufferToTexture(WGPUCommandEncoder commandEncoder, WGPUTexelCopyBufferInfo const* source,
//     WGPUTexelCopyTextureInfo const* destination, WGPUExtent3D const* copySize)
// {
// }

// void wgpuCommandEncoderCopyTextureToBuffer(WGPUCommandEncoder commandEncoder, WGPUTexelCopyTextureInfo const* source,
//     WGPUTexelCopyBufferInfo const* destination, WGPUExtent3D const* copySize)
// {
// }

// void wgpuCommandEncoderCopyTextureToTexture(WGPUCommandEncoder commandEncoder, WGPUTexelCopyTextureInfo const*
// source,
//     WGPUTexelCopyTextureInfo const* destination, WGPUExtent3D const* copySize)
// {
// }

WGPUCommandBuffer
wgpuCommandEncoderFinish(WGPUCommandEncoder commandEncoder, WGPUCommandBufferDescriptor const* descriptor) {
    if (!commandEncoder) unreachable();

    wasi_webgpu_webgpu_gpu_command_buffer_descriptor_t descriptor_wasi = {
        .label = optionalStringNativeToWasi(&descriptor->label),
    };

    wasi_webgpu_webgpu_borrow_gpu_command_encoder_t command_encoder_borrow =
        wasi_webgpu_webgpu_borrow_gpu_command_encoder(commandEncoder->command_encoder);
    wasi_webgpu_webgpu_own_gpu_command_buffer_t command_buffer_wasi =
        wasi_webgpu_webgpu_method_gpu_command_encoder_finish(command_encoder_borrow, &descriptor_wasi);

    wasi_webgpu_webgpu_gpu_command_buffer_descriptor_free(&descriptor_wasi);

    WGPUCommandBufferImpl* command_buffer_struct = malloc(sizeof(WGPUCommandBufferImpl));
    if (!command_buffer_struct) oom();
    command_buffer_struct->command_buffer = command_buffer_wasi;
    command_buffer_struct->refCount = 1;
    return command_buffer_struct;
}

// void wgpuCommandEncoderInsertDebugMarker(WGPUCommandEncoder commandEncoder, WGPUStringView markerLabel)
// {
// }

// void wgpuCommandEncoderPopDebugGroup(WGPUCommandEncoder commandEncoder)
// {
// }

// void wgpuCommandEncoderPushDebugGroup(WGPUCommandEncoder commandEncoder, WGPUStringView groupLabel)
// {
// }

void wgpuCommandEncoderResolveQuerySet(WGPUCommandEncoder commandEncoder, WGPUQuerySet querySet, uint32_t firstQuery,
    uint32_t queryCount, WGPUBuffer destination, uint64_t destinationOffset) {
    if (!commandEncoder || !querySet || !destination) unreachable();
    wasi_webgpu_webgpu_method_gpu_command_encoder_resolve_query_set(
        wasi_webgpu_webgpu_borrow_gpu_command_encoder(commandEncoder->command_encoder),
        wasi_webgpu_webgpu_borrow_gpu_query_set(querySet->query_set),
        firstQuery,
        queryCount,
        wasi_webgpu_webgpu_borrow_gpu_buffer(destination->buffer),
        destinationOffset
    );
}

// void wgpuCommandEncoderSetLabel(WGPUCommandEncoder commandEncoder, WGPUStringView label)
// {
// }

// void wgpuCommandEncoderWriteTimestamp(WGPUCommandEncoder commandEncoder, WGPUQuerySet querySet, uint32_t queryIndex)
// {
// }

void wgpuCommandEncoderAddRef(WGPUCommandEncoder commandEncoder) {
    if (!commandEncoder) unreachable();
    commandEncoder->refCount++;
}

void wgpuCommandEncoderRelease(WGPUCommandEncoder commandEncoder) {
    if (!commandEncoder) unreachable();
    if (commandEncoder->refCount == 0) unreachable();
    commandEncoder->refCount--;
    if (commandEncoder->refCount == 0) {
        wasi_webgpu_webgpu_gpu_command_encoder_drop_own(commandEncoder->command_encoder);
        free(commandEncoder);
    }
}

void wgpuComputePassEncoderDispatchWorkgroups(
    WGPUComputePassEncoder computePassEncoder,
    uint32_t workgroupCountX,
    uint32_t workgroupCountY,
    uint32_t workgroupCountZ
) {
    if (!computePassEncoder) unreachable();
    wasi_webgpu_webgpu_method_gpu_compute_pass_encoder_dispatch_workgroups(
        wasi_webgpu_webgpu_borrow_gpu_compute_pass_encoder(computePassEncoder->compute_pass_encoder),
        workgroupCountX,
        &workgroupCountY,
        &workgroupCountZ
    );
}

void wgpuComputePassEncoderDispatchWorkgroupsIndirect(WGPUComputePassEncoder computePassEncoder,
    WGPUBuffer indirectBuffer, uint64_t indirectOffset) {
    if (!computePassEncoder || !indirectBuffer) unreachable();
    wasi_webgpu_webgpu_method_gpu_compute_pass_encoder_dispatch_workgroups_indirect(
        wasi_webgpu_webgpu_borrow_gpu_compute_pass_encoder(computePassEncoder->compute_pass_encoder),
        wasi_webgpu_webgpu_borrow_gpu_buffer(indirectBuffer->buffer),
        indirectOffset
    );
}

void wgpuComputePassEncoderEnd(WGPUComputePassEncoder computePassEncoder) {
    if (!computePassEncoder) unreachable();
    wasi_webgpu_webgpu_method_gpu_compute_pass_encoder_end(
        wasi_webgpu_webgpu_borrow_gpu_compute_pass_encoder(computePassEncoder->compute_pass_encoder)
    );
}

// void wgpuComputePassEncoderInsertDebugMarker(WGPUComputePassEncoder computePassEncoder, WGPUStringView markerLabel)
// {
// }

// void wgpuComputePassEncoderPopDebugGroup(WGPUComputePassEncoder computePassEncoder)
// {
// }

// void wgpuComputePassEncoderPushDebugGroup(WGPUComputePassEncoder computePassEncoder, WGPUStringView groupLabel)
// {
// }

void wgpuComputePassEncoderSetBindGroup(
    WGPUComputePassEncoder computePassEncoder,
    uint32_t groupIndex,
    WGPUBindGroup group,
    size_t dynamicOffsetCount,
    uint32_t const* dynamicOffsets
) {
    if (!computePassEncoder) unreachable();

    wasi_webgpu_webgpu_set_bind_group_error_t err;

    wasi_webgpu_webgpu_borrow_gpu_bind_group_t group_borrow;
    wasi_webgpu_webgpu_borrow_gpu_bind_group_t* group_wasi = NULL;
    if (group) {
        group_borrow = wasi_webgpu_webgpu_borrow_gpu_bind_group(group->bind_group);
        group_wasi = &group_borrow;
    }

    wasi_webgpu_webgpu_list_gpu_buffer_dynamic_offset_t offsets_data_val;
    wasi_webgpu_webgpu_list_gpu_buffer_dynamic_offset_t* offsets_data_wasi = NULL;
    if (dynamicOffsetCount > 0) {
        offsets_data_val = (wasi_webgpu_webgpu_list_gpu_buffer_dynamic_offset_t){
            .ptr = malloc(dynamicOffsetCount * sizeof(wasi_webgpu_webgpu_gpu_buffer_dynamic_offset_t)),
            .len = dynamicOffsetCount,
        };
        if (!offsets_data_val.ptr) oom();
        memcpy(
            offsets_data_val.ptr,
            dynamicOffsets,
            dynamicOffsetCount * sizeof(wasi_webgpu_webgpu_gpu_buffer_dynamic_offset_t)
        );

        offsets_data_wasi = &offsets_data_val;
    }

    bool success = wasi_webgpu_webgpu_method_gpu_compute_pass_encoder_set_bind_group(
        wasi_webgpu_webgpu_borrow_gpu_compute_pass_encoder(computePassEncoder->compute_pass_encoder),
        groupIndex,
        group_wasi,
        offsets_data_wasi,
        NULL, // No offsets offset in webgpu.h
        NULL, // length already handled in group_wasi.val.len
        &err
    );
    if (!success) {
        wasi_webgpu_webgpu_set_bind_group_error_free(&err);
        todo();
    }
    if (dynamicOffsetCount > 0) {
        free(offsets_data_wasi->ptr);
    }
}

// void wgpuComputePassEncoderSetLabel(WGPUComputePassEncoder computePassEncoder, WGPUStringView label)
// {
// }

void wgpuComputePassEncoderSetPipeline(WGPUComputePassEncoder computePassEncoder, WGPUComputePipeline pipeline) {
    if (!computePassEncoder) unreachable();
    wasi_webgpu_webgpu_method_gpu_compute_pass_encoder_set_pipeline(
        wasi_webgpu_webgpu_borrow_gpu_compute_pass_encoder(computePassEncoder->compute_pass_encoder),
        wasi_webgpu_webgpu_borrow_gpu_compute_pipeline(pipeline->compute_pipeline)
    );
}

void wgpuComputePassEncoderAddRef(WGPUComputePassEncoder computePassEncoder) {
    if (!computePassEncoder) unreachable();
    computePassEncoder->refCount++;
}

void wgpuComputePassEncoderRelease(WGPUComputePassEncoder computePassEncoder) {
    if (!computePassEncoder) unreachable();
    if (computePassEncoder->refCount == 0) unreachable();
    computePassEncoder->refCount--;
    if (computePassEncoder->refCount == 0) {
        wasi_webgpu_webgpu_gpu_compute_pass_encoder_drop_own(computePassEncoder->compute_pass_encoder);
        free(computePassEncoder);
    }
}

WGPUBindGroupLayout wgpuComputePipelineGetBindGroupLayout(WGPUComputePipeline computePipeline, uint32_t groupIndex) {
    if (!computePipeline) unreachable();

    wasi_webgpu_webgpu_own_gpu_bind_group_layout_t bind_group_layout =
        wasi_webgpu_webgpu_method_gpu_compute_pipeline_get_bind_group_layout(
            wasi_webgpu_webgpu_borrow_gpu_compute_pipeline(computePipeline->compute_pipeline),
            groupIndex
        );
    WGPUBindGroupLayoutImpl* bind_group_layout_struct = malloc(sizeof(WGPUBindGroupLayoutImpl));
    if (!bind_group_layout_struct) oom();
    bind_group_layout_struct->bind_group_layout = bind_group_layout;
    bind_group_layout_struct->refCount = 1;
    return (WGPUBindGroupLayout)bind_group_layout_struct;
}

// void wgpuComputePipelineSetLabel(WGPUComputePipeline computePipeline, WGPUStringView label)
// {
// }

void wgpuComputePipelineAddRef(WGPUComputePipeline computePipeline) {
    if (!computePipeline) unreachable();
    computePipeline->refCount++;
}

void wgpuComputePipelineRelease(WGPUComputePipeline computePipeline) {
    if (!computePipeline) unreachable();
    if (computePipeline->refCount == 0) unreachable();
    computePipeline->refCount--;
    if (computePipeline->refCount == 0) {
        wasi_webgpu_webgpu_gpu_compute_pipeline_drop_own(computePipeline->compute_pipeline);
        free(computePipeline);
    }
}

WGPUBindGroup wgpuDeviceCreateBindGroup(WGPUDevice device, WGPUBindGroupDescriptor const* descriptor) {
    if (!device || !descriptor || !descriptor->entries) unreachable();

    wasi_webgpu_webgpu_gpu_bind_group_entry_t* entries_array =
        malloc(descriptor->entryCount * sizeof(wasi_webgpu_webgpu_gpu_bind_group_entry_t));
    if (!entries_array) oom();

    for (size_t i = 0; i < descriptor->entryCount; i++) {
        wasi_webgpu_webgpu_gpu_binding_resource_t resource = {};
        if (descriptor->entries[i].buffer) {
            resource.tag = WASI_WEBGPU_WEBGPU_GPU_BINDING_RESOURCE_GPU_BUFFER_BINDING;
            resource.val.gpu_buffer_binding = (wasi_webgpu_webgpu_gpu_buffer_binding_t){
                .buffer = wasi_webgpu_webgpu_borrow_gpu_buffer(descriptor->entries[i].buffer->buffer),
                .offset =
                    (wasi_webgpu_webgpu_option_gpu_size64_t){
                        .is_some = true,
                        .val = descriptor->entries[i].offset,
                    },
                .size = (wasi_webgpu_webgpu_option_gpu_size64_t){
                    .is_some = descriptor->entries[i].size != WGPU_WHOLE_SIZE,
                    .val = descriptor->entries[i].size,
                },
            };
        } else if (descriptor->entries[i].sampler) {
            resource.tag = WASI_WEBGPU_WEBGPU_GPU_BINDING_RESOURCE_GPU_SAMPLER;
            todo();
        } else if (descriptor->entries[i].textureView) {
            resource.tag = WASI_WEBGPU_WEBGPU_GPU_BINDING_RESOURCE_GPU_TEXTURE_VIEW;
            todo();
        } else {
            unreachable();
        }

        entries_array[i] = (wasi_webgpu_webgpu_gpu_bind_group_entry_t){
            .binding = descriptor->entries[i].binding,
            .resource = resource,
        };
    }

    wasi_webgpu_webgpu_gpu_bind_group_descriptor_t descriptor_wasi = {
        .layout = wasi_webgpu_webgpu_borrow_gpu_bind_group_layout(descriptor->layout->bind_group_layout),
        .label = optionalStringNativeToWasi(&descriptor->label),
        .entries = (wasi_webgpu_webgpu_list_gpu_bind_group_entry_t){
            .ptr = entries_array,
            .len = descriptor->entryCount,
        },
    };

    wasi_webgpu_webgpu_own_gpu_bind_group_t bind_group = wasi_webgpu_webgpu_method_gpu_device_create_bind_group(
        wasi_webgpu_webgpu_borrow_gpu_device(device->device),
        &descriptor_wasi
    );

    wasi_webgpu_webgpu_gpu_bind_group_descriptor_free(&descriptor_wasi);

    WGPUBindGroupImpl* bind_group_struct = malloc(sizeof(WGPUBindGroupImpl));
    if (!bind_group_struct) oom();
    bind_group_struct->bind_group = bind_group;
    bind_group_struct->refCount = 1;
    return bind_group_struct;
}

WGPUBindGroupLayout wgpuDeviceCreateBindGroupLayout(WGPUDevice device, WGPUBindGroupLayoutDescriptor const* descriptor) {
    if (!device || !descriptor) unreachable();
    if (descriptor->entryCount > 0 && !descriptor->entries) unreachable();

    wasi_webgpu_webgpu_list_gpu_bind_group_layout_entry_t entries_wasi = {
        .ptr = malloc(descriptor->entryCount * sizeof(wasi_webgpu_webgpu_gpu_bind_group_layout_entry_t)),
        .len = descriptor->entryCount,
    };
    if (descriptor->entryCount > 0 && !entries_wasi.ptr) oom();

    for (size_t i = 0; i < descriptor->entryCount; i++) {
        WGPUBindGroupLayoutEntry const* entry = &descriptor->entries[i];
        // TODO: binding arrays
        if (entry->bindingArraySize > 1) todo();

        entries_wasi.ptr[i] = (wasi_webgpu_webgpu_gpu_bind_group_layout_entry_t){
            .binding = entry->binding,
            // WGPUShaderStage uses the same bits as gpu-shader-stage
            .visibility = (wasi_webgpu_webgpu_gpu_shader_stage_t)entry->visibility,
            .buffer = bufferBindingLayoutNativeToWasi(&entry->buffer),
            .sampler = samplerBindingLayoutNativeToWasi(&entry->sampler),
            .texture = textureBindingLayoutNativeToWasi(&entry->texture),
            .storage_texture = storageTextureBindingLayoutNativeToWasi(&entry->storageTexture),
        };
    }

    wasi_webgpu_webgpu_gpu_bind_group_layout_descriptor_t descriptor_wasi = {
        .entries = entries_wasi,
        .label = optionalStringNativeToWasi(&descriptor->label),
    };

    wasi_webgpu_webgpu_own_gpu_bind_group_layout_t bind_group_layout =
        wasi_webgpu_webgpu_method_gpu_device_create_bind_group_layout(
            wasi_webgpu_webgpu_borrow_gpu_device(device->device),
            &descriptor_wasi
        );

    wasi_webgpu_webgpu_gpu_bind_group_layout_descriptor_free(&descriptor_wasi);

    WGPUBindGroupLayoutImpl* bind_group_layout_struct = malloc(sizeof(WGPUBindGroupLayoutImpl));
    if (!bind_group_layout_struct) oom();
    bind_group_layout_struct->bind_group_layout = bind_group_layout;
    bind_group_layout_struct->refCount = 1;
    return bind_group_layout_struct;
}

WGPUBuffer wgpuDeviceCreateBuffer(WGPUDevice device, WGPUBufferDescriptor const* descriptor) {
    if (!device) unreachable();

    wasi_webgpu_webgpu_gpu_buffer_descriptor_t descriptor_wasi = {};

    if (descriptor) {
        descriptor_wasi.size = descriptor->size;
        descriptor_wasi.usage = bufferUsageNativeToWasi(descriptor->usage);
        descriptor_wasi.label = optionalStringNativeToWasi(&descriptor->label);
        descriptor_wasi.mapped_at_creation = (imports_option_bool_t){
            .is_some = true,
            .val = descriptor->mappedAtCreation,
        };
    }

    wasi_webgpu_webgpu_own_gpu_buffer_t buffer = wasi_webgpu_webgpu_method_gpu_device_create_buffer(
        wasi_webgpu_webgpu_borrow_gpu_device(device->device),
        &descriptor_wasi
    );

    wasi_webgpu_webgpu_gpu_buffer_descriptor_free(&descriptor_wasi);

    WGPUBufferImpl* buffer_struct = malloc(sizeof(WGPUBufferImpl));
    if (!buffer_struct) oom();
    buffer_struct->buffer = buffer;
    buffer_struct->refCount = 1;
    buffer_struct->views = NULL;
    buffer_struct->views_len = 0;
    buffer_struct->views_cap = 0;
    buffer_struct->map_mode = descriptor && descriptor->mappedAtCreation ? WASI_WEBGPU_WEBGPU_GPU_MAP_MODE_WRITE : 0;
    return (WGPUBuffer)buffer_struct;
}

WGPUCommandEncoder wgpuDeviceCreateCommandEncoder(WGPUDevice device, WGPUCommandEncoderDescriptor const* descriptor) {
    if (!device) unreachable();

    wasi_webgpu_webgpu_gpu_command_encoder_descriptor_t descriptor_wasi = {};
    if (descriptor) {
        descriptor_wasi.label = optionalStringNativeToWasi(&descriptor->label);
    }
    wasi_webgpu_webgpu_own_gpu_command_encoder_t command_encoder =
        wasi_webgpu_webgpu_method_gpu_device_create_command_encoder(
            wasi_webgpu_webgpu_borrow_gpu_device(device->device),
            &descriptor_wasi
        );

    wasi_webgpu_webgpu_gpu_command_encoder_descriptor_free(&descriptor_wasi);

    WGPUCommandEncoderImpl* command_encoder_struct = malloc(sizeof(WGPUCommandEncoderImpl));
    if (!command_encoder_struct) oom();
    command_encoder_struct->command_encoder = command_encoder;
    command_encoder_struct->refCount = 1;
    return command_encoder_struct;
}

static wasi_webgpu_webgpu_gpu_compute_pipeline_descriptor_t
computePipelineDescriptorNativeToWasi(WGPUComputePipelineDescriptor const* descriptor) {
    if (!descriptor->compute.module) unreachable();

    wasi_webgpu_webgpu_gpu_layout_mode_t layout_wasi = {};
    if (!descriptor->layout) {
        layout_wasi.tag = WASI_WEBGPU_WEBGPU_GPU_LAYOUT_MODE_AUTO;
    } else {
        layout_wasi.tag = WASI_WEBGPU_WEBGPU_GPU_LAYOUT_MODE_SPECIFIC;
        layout_wasi.val.specific = wasi_webgpu_webgpu_borrow_gpu_pipeline_layout(descriptor->layout->pipeline_layout);
    }

    imports_option_string_t entry_point_wasi = {};
    entry_point_wasi.is_some = descriptor->compute.entryPoint.data != NULL;
    if (entry_point_wasi.is_some) {
        entry_point_wasi.val = stringNativeToWasi(&descriptor->compute.entryPoint);
    }

    wasi_webgpu_webgpu_option_own_record_gpu_pipeline_constant_value_t constants_wasi = {};
    constants_wasi.is_some = descriptor->compute.constantCount > 0;
    if (constants_wasi.is_some) {
        if (!descriptor->compute.constants) unreachable();

        constants_wasi.val = wasi_webgpu_webgpu_constructor_record_gpu_pipeline_constant_value();
        for (size_t i = 0; i < descriptor->compute.constantCount; i++) {
            imports_string_t key = stringNativeToWasi(&descriptor->compute.constants[i].key);
            wasi_webgpu_webgpu_method_record_gpu_pipeline_constant_value_add(
                wasi_webgpu_webgpu_borrow_record_gpu_pipeline_constant_value(constants_wasi.val),
                &key,
                descriptor->compute.constants[i].value
            );
            imports_string_free(&key);
        }
    }

    wasi_webgpu_webgpu_gpu_compute_pipeline_descriptor_t descriptor_wasi = {
        .label = optionalStringNativeToWasi(&descriptor->label),
        .layout = layout_wasi,
        .compute = (wasi_webgpu_webgpu_gpu_programmable_stage_t){
            .module = wasi_webgpu_webgpu_borrow_gpu_shader_module(descriptor->compute.module->module),
            .entry_point = entry_point_wasi,
            .constants = constants_wasi,
        },
    };
    return descriptor_wasi;
}

static WGPUComputePipeline computePipelineWasiToNative(wasi_webgpu_webgpu_own_gpu_compute_pipeline_t compute_pipeline) {
    WGPUComputePipelineImpl* compute_pipeline_struct = malloc(sizeof(WGPUComputePipelineImpl));
    if (!compute_pipeline_struct) oom();
    compute_pipeline_struct->compute_pipeline = compute_pipeline;
    compute_pipeline_struct->refCount = 1;
    return (WGPUComputePipeline)compute_pipeline_struct;
}

WGPUComputePipeline
wgpuDeviceCreateComputePipeline(WGPUDevice device, WGPUComputePipelineDescriptor const* descriptor) {
    if (!device || !descriptor) unreachable();

    wasi_webgpu_webgpu_gpu_compute_pipeline_descriptor_t descriptor_wasi =
        computePipelineDescriptorNativeToWasi(descriptor);

    wasi_webgpu_webgpu_own_gpu_compute_pipeline_t compute_pipeline =
        wasi_webgpu_webgpu_method_gpu_device_create_compute_pipeline(
            wasi_webgpu_webgpu_borrow_gpu_device(device->device),
            &descriptor_wasi
        );

    wasi_webgpu_webgpu_gpu_compute_pipeline_descriptor_free(&descriptor_wasi);

    return computePipelineWasiToNative(compute_pipeline);
}

static void onCreateComputePipelineDone(void* result_untyped, void* userdata) {
    wasi_webgpu_webgpu_result_own_gpu_compute_pipeline_create_pipeline_error_t* result = result_untyped;
    WGPUCreateComputePipelineAsyncCallbackInfo cb = *(WGPUCreateComputePipelineAsyncCallbackInfo*)userdata;
    if (result->is_err) {
        wasi_webgpu_webgpu_create_pipeline_error_t err = result->val.err;
        WGPUCreatePipelineAsyncStatus status;
        switch (err.kind.tag) {
        case WASI_WEBGPU_WEBGPU_CREATE_PIPELINE_ERROR_KIND_GPU_PIPELINE_ERROR:
            switch (err.kind.val.gpu_pipeline_error) {
            case WASI_WEBGPU_WEBGPU_GPU_PIPELINE_ERROR_REASON_VALIDATION:
                status = WGPUCreatePipelineAsyncStatus_ValidationError;
                break;
            case WASI_WEBGPU_WEBGPU_GPU_PIPELINE_ERROR_REASON_INTERNAL:
                status = WGPUCreatePipelineAsyncStatus_InternalError;
                break;
            default:
                unreachable();
            }
            break;
        default:
            unreachable();
        }
        WGPUStringView message = stringWasiToNative(&err.message);
        cb.callback(status, NULL, message, cb.userdata1, cb.userdata2);
        free((void*)message.data);
        wasi_webgpu_webgpu_create_pipeline_error_free(&err);
        return;
    }

    cb.callback(
        WGPUCreatePipelineAsyncStatus_Success,
        computePipelineWasiToNative(result->val.ok),
        WGPU_STRING_VIEW_INIT,
        cb.userdata1,
        cb.userdata2
    );
}

static uint32_t callCreateComputePipelineAsync(void* args, void* result) {
    return wasi_webgpu_webgpu_method_gpu_device_create_compute_pipeline_async(args, result);
}

static void freeCreateComputePipelineAsyncArgs(void* args_untyped) {
    wasi_webgpu_webgpu_method_gpu_device_create_compute_pipeline_async_args_t* args = args_untyped;
    wasi_webgpu_webgpu_gpu_compute_pipeline_descriptor_free(&args->descriptor);
}

WGPUFuture wgpuDeviceCreateComputePipelineAsync(
    WGPUDevice device,
    WGPUComputePipelineDescriptor const* descriptor,
    WGPUCreateComputePipelineAsyncCallbackInfo callbackInfo
) {
    if (!device || !descriptor || !callbackInfo.callback) unreachable();
    validateCallbackMode(callbackInfo.mode);

    WGPUCreateComputePipelineAsyncCallbackInfo* cb = malloc(sizeof *cb);
    if (!cb) oom();
    *cb = callbackInfo;

    wasi_webgpu_webgpu_method_gpu_device_create_compute_pipeline_async_args_t args = {
        .self = wasi_webgpu_webgpu_borrow_gpu_device(device->device),
        .descriptor = computePipelineDescriptorNativeToWasi(descriptor),
    };
    return (WGPUFuture){.id = async_call((async_call_desc){
        .call = &callCreateComputePipelineAsync,
        .args = &args,
        .args_size = sizeof args,
        .args_free = &freeCreateComputePipelineAsyncArgs,
        .result_size = sizeof(wasi_webgpu_webgpu_result_own_gpu_compute_pipeline_create_pipeline_error_t),
        .on_done = &onCreateComputePipelineDone,
        .userdata = cb,
        .tag = (uint32_t)callbackInfo.mode,
    })};
}

WGPUPipelineLayout wgpuDeviceCreatePipelineLayout(WGPUDevice device,
    WGPUPipelineLayoutDescriptor const* descriptor) {
    if (!device || !descriptor) unreachable();

    wasi_webgpu_webgpu_list_option_borrow_gpu_bind_group_layout_t layouts_wasi = {
        .ptr = malloc(descriptor->bindGroupLayoutCount * sizeof(wasi_webgpu_webgpu_option_borrow_gpu_bind_group_layout_t)),
        .len = descriptor->bindGroupLayoutCount,
    };
    if (descriptor->bindGroupLayoutCount > 0 && !layouts_wasi.ptr) oom();

    for (size_t i = 0; i < descriptor->bindGroupLayoutCount; i++) {
        WGPUBindGroupLayout bgl = descriptor->bindGroupLayouts[i];
        if (bgl) {
            layouts_wasi.ptr[i].is_some = true;
            layouts_wasi.ptr[i].val = wasi_webgpu_webgpu_borrow_gpu_bind_group_layout(bgl->bind_group_layout);
        } else {
            layouts_wasi.ptr[i].is_some = false;
        }
    }

    wasi_webgpu_webgpu_gpu_pipeline_layout_descriptor_t descriptor_wasi = {
        .bind_group_layouts = layouts_wasi,
        .label = optionalStringNativeToWasi(&descriptor->label),
    };

    wasi_webgpu_webgpu_own_gpu_pipeline_layout_t pipeline_layout =
        wasi_webgpu_webgpu_method_gpu_device_create_pipeline_layout(
            wasi_webgpu_webgpu_borrow_gpu_device(device->device),
            &descriptor_wasi
        );

    free(layouts_wasi.ptr);

    WGPUPipelineLayoutImpl* pipeline_layout_struct = malloc(sizeof(WGPUPipelineLayoutImpl));
    if (!pipeline_layout_struct) oom();
    pipeline_layout_struct->pipeline_layout = pipeline_layout;
    pipeline_layout_struct->refCount = 1;
    return pipeline_layout_struct;
}

WGPUQuerySet wgpuDeviceCreateQuerySet(WGPUDevice device, WGPUQuerySetDescriptor const* descriptor) {
    if (!device || !descriptor) unreachable();

    wasi_webgpu_webgpu_gpu_query_type_t type_wasi;
    switch (descriptor->type) {
    case WGPUQueryType_Occlusion:
        type_wasi = WASI_WEBGPU_WEBGPU_GPU_QUERY_TYPE_OCCLUSION;
        break;
    case WGPUQueryType_Timestamp:
        type_wasi = WASI_WEBGPU_WEBGPU_GPU_QUERY_TYPE_TIMESTAMP;
        break;
    default:
        unreachable();
    }

    wasi_webgpu_webgpu_gpu_query_set_descriptor_t descriptor_wasi = {
        .type = type_wasi,
        .count = descriptor->count,
        .label = optionalStringNativeToWasi(&descriptor->label),
    };

    wasi_webgpu_webgpu_own_gpu_query_set_t query_set;
    wasi_webgpu_webgpu_create_query_set_error_t err;
    bool success = wasi_webgpu_webgpu_method_gpu_device_create_query_set(
        wasi_webgpu_webgpu_borrow_gpu_device(device->device),
        &descriptor_wasi,
        &query_set,
        &err
    );

    if (!success) {
        wasi_webgpu_webgpu_create_query_set_error_free(&err);
        todo();
    }

    WGPUQuerySetImpl* query_set_struct = malloc(sizeof(WGPUQuerySetImpl));
    if (!query_set_struct) oom();
    query_set_struct->query_set = query_set;
    query_set_struct->refCount = 1;
    return query_set_struct;
}

// WGPURenderBundleEncoder wgpuDeviceCreateRenderBundleEncoder(WGPUDevice device,
//     WGPURenderBundleEncoderDescriptor const* descriptor)
// {
// }

// WGPURenderPipeline wgpuDeviceCreateRenderPipeline(WGPUDevice device, WGPURenderPipelineDescriptor const* descriptor)
// {
// }

// WGPUFuture wgpuDeviceCreateRenderPipelineAsync(WGPUDevice device, WGPURenderPipelineDescriptor const* descriptor,
//     WGPUCreateRenderPipelineAsyncCallbackInfo callbackInfo)
// {
// }

// WGPUSampler wgpuDeviceCreateSampler(WGPUDevice device, WGPUSamplerDescriptor const* descriptor)
// {
// }

WGPUShaderModule wgpuDeviceCreateShaderModule(WGPUDevice device, WGPUShaderModuleDescriptor const* descriptor) {
    if (!device || !descriptor || !descriptor->nextInChain) unreachable();

    WGPUShaderSourceWGSL* wgsl_source = NULL;
    switch (descriptor->nextInChain->sType) {
    case WGPUSType_ShaderSourceWGSL:
        wgsl_source = (WGPUShaderSourceWGSL*)descriptor->nextInChain;
        break;
    case WGPUSType_ShaderSourceSPIRV:
        // consider adding SPIRV support
        todo();
        break;
    default:
        unreachable();
    }

    imports_string_t code_wasi = stringNativeToWasi(&wgsl_source->code);

    wasi_webgpu_webgpu_gpu_shader_module_descriptor_t descriptor_wasi = {
        .code = code_wasi,
        .label = optionalStringNativeToWasi(&descriptor->label),
        .compilation_hints = (wasi_webgpu_webgpu_option_list_gpu_shader_module_compilation_hint_t){
            // webgpu.h doesn't have compilation hints yet
            .is_some = false,
        },
    };

    wasi_webgpu_webgpu_own_gpu_shader_module_t shader_module =
        wasi_webgpu_webgpu_method_gpu_device_create_shader_module(
            wasi_webgpu_webgpu_borrow_gpu_device(device->device),
            &descriptor_wasi
        );

    wasi_webgpu_webgpu_gpu_shader_module_descriptor_free(&descriptor_wasi);

    WGPUShaderModuleImpl* shader_module_struct = malloc(sizeof(WGPUShaderModuleImpl));
    if (!shader_module_struct) oom();
    shader_module_struct->module = shader_module;
    shader_module_struct->refCount = 1;
    return shader_module_struct;
}

// WGPUTexture wgpuDeviceCreateTexture(WGPUDevice device, WGPUTextureDescriptor const* descriptor)
// {
// }

void wgpuDeviceDestroy(WGPUDevice device) {
    if (!device) return;
    wasi_webgpu_webgpu_method_gpu_device_destroy(wasi_webgpu_webgpu_borrow_gpu_device(device->device));
}

WGPUStatus wgpuDeviceGetAdapterInfo(WGPUDevice device, WGPUAdapterInfo* adapterInfo) {
    if (!device || !adapterInfo) unreachable();
    adapterInfoWasiToNative(
        wasi_webgpu_webgpu_method_gpu_device_adapter_info(wasi_webgpu_webgpu_borrow_gpu_device(device->device)),
        adapterInfo
    );
    return WGPUStatus_Success;
}

void wgpuDeviceGetFeatures(WGPUDevice device, WGPUSupportedFeatures* features) {
    if (!device || !features) unreachable();
    wasi_webgpu_webgpu_own_gpu_supported_features_t wasi_features =
        wasi_webgpu_webgpu_method_gpu_device_features(wasi_webgpu_webgpu_borrow_gpu_device(device->device));
    wasi_webgpu_webgpu_borrow_gpu_supported_features_t b =
        wasi_webgpu_webgpu_borrow_gpu_supported_features(wasi_features);

    // enumerate all known feature names, collect those present
    static const WGPUFeatureName kAllFeatures[] = {
        WGPUFeatureName_DepthClipControl,
        WGPUFeatureName_Depth32FloatStencil8,
        WGPUFeatureName_TextureCompressionBC,
        WGPUFeatureName_TextureCompressionBCSliced3D,
        WGPUFeatureName_TextureCompressionETC2,
        WGPUFeatureName_TextureCompressionASTC,
        WGPUFeatureName_TextureCompressionASTCSliced3D,
        WGPUFeatureName_TimestampQuery,
        WGPUFeatureName_IndirectFirstInstance,
        WGPUFeatureName_ShaderF16,
        WGPUFeatureName_RG11B10UfloatRenderable,
        WGPUFeatureName_BGRA8UnormStorage,
        WGPUFeatureName_Float32Filterable,
        WGPUFeatureName_Float32Blendable,
        WGPUFeatureName_ClipDistances,
        WGPUFeatureName_DualSourceBlending,
        WGPUFeatureName_Subgroups,
    };
    static const size_t kFeatureCount = sizeof(kAllFeatures) / sizeof(kAllFeatures[0]);

    WGPUFeatureName* features_native = malloc(kFeatureCount * sizeof(WGPUFeatureName));
    if (!features_native) oom();
    size_t count = 0;
    for (size_t i = 0; i < kFeatureCount; i++) {
        imports_string_t name = featureNativeToWasiString(kAllFeatures[i]);
        bool has = wasi_webgpu_webgpu_method_gpu_supported_features_has(b, &name);
        imports_string_free(&name);
        if (has) {
            features_native[count++] = kAllFeatures[i];
        }
    }
    wasi_webgpu_webgpu_gpu_supported_features_drop_own(wasi_features);

    features->featureCount = count;
    features->features = features_native;
}

WGPUStatus wgpuDeviceGetLimits(WGPUDevice device, WGPULimits* limits) {
    if (!device || !limits) unreachable();
    wasi_webgpu_webgpu_own_gpu_supported_limits_t wasi_limits =
        wasi_webgpu_webgpu_method_gpu_device_limits(wasi_webgpu_webgpu_borrow_gpu_device(device->device));
    limitsWasiToNative(wasi_limits, limits);
    wasi_webgpu_webgpu_gpu_supported_limits_drop_own(wasi_limits);
    return WGPUStatus_Success;
}

// WGPUFuture wgpuDeviceGetLostFuture(WGPUDevice device)
// {
// }

WGPUQueue wgpuDeviceGetQueue(WGPUDevice device) {
    if (!device) unreachable();
    wasi_webgpu_webgpu_own_gpu_queue_t queue =
        wasi_webgpu_webgpu_method_gpu_device_queue(wasi_webgpu_webgpu_borrow_gpu_device(device->device));

    WGPUQueueImpl* queue_struct = malloc(sizeof(WGPUQueueImpl));
    if (!queue_struct) oom();
    queue_struct->queue = queue;
    queue_struct->refCount = 1;
    return queue_struct;
}

WGPUBool wgpuDeviceHasFeature(WGPUDevice device, WGPUFeatureName feature) {
    if (!device) unreachable();
    imports_string_t feature_wasi_string = featureNativeToWasiString(feature);
    wasi_webgpu_webgpu_own_gpu_supported_features_t available_features =
        wasi_webgpu_webgpu_method_gpu_device_features(wasi_webgpu_webgpu_borrow_gpu_device(device->device));
    bool has_feature = wasi_webgpu_webgpu_method_gpu_supported_features_has(
        wasi_webgpu_webgpu_borrow_gpu_supported_features(available_features),
        &feature_wasi_string
    );
    imports_string_free(&feature_wasi_string);
    wasi_webgpu_webgpu_gpu_supported_features_drop_own(available_features);
    return has_feature;
}

static void onPopErrorScopeDone(void* result_untyped, void* userdata) {
    wasi_webgpu_webgpu_result_option_own_gpu_error_pop_error_scope_error_t* result = result_untyped;
    WGPUPopErrorScopeCallbackInfo cb = *(WGPUPopErrorScopeCallbackInfo*)userdata;

    if (result->is_err) {
        wasi_webgpu_webgpu_pop_error_scope_error_t pop_error = result->val.err;
        WGPUStringView pop_error_message = stringWasiToNative(&pop_error.message);
        cb.callback(WGPUPopErrorScopeStatus_Error, WGPUErrorType_Unknown, pop_error_message, cb.userdata1, cb.userdata2);
        free((void*)pop_error_message.data);
        wasi_webgpu_webgpu_pop_error_scope_error_free(&pop_error);
        return;
    }

    wasi_webgpu_webgpu_option_own_gpu_error_t popped_error = result->val.ok;
    if (!popped_error.is_some) {
        cb.callback(WGPUPopErrorScopeStatus_Success, WGPUErrorType_NoError, WGPU_STRING_VIEW_INIT, cb.userdata1, cb.userdata2);
        return;
    }

    wasi_webgpu_webgpu_borrow_gpu_error_t popped_error_borrow = wasi_webgpu_webgpu_borrow_gpu_error(popped_error.val);
    wasi_webgpu_webgpu_gpu_error_kind_t kind;
    wasi_webgpu_webgpu_method_gpu_error_kind(popped_error_borrow, &kind);
    imports_string_t message = {};
    wasi_webgpu_webgpu_method_gpu_error_message(popped_error_borrow, &message);

    WGPUErrorType error_type;
    switch (kind.tag) {
    case WASI_WEBGPU_WEBGPU_GPU_ERROR_KIND_VALIDATION_ERROR:
        error_type = WGPUErrorType_Validation;
        break;
    case WASI_WEBGPU_WEBGPU_GPU_ERROR_KIND_OUT_OF_MEMORY_ERROR:
        error_type = WGPUErrorType_OutOfMemory;
        break;
    case WASI_WEBGPU_WEBGPU_GPU_ERROR_KIND_INTERNAL_ERROR:
        error_type = WGPUErrorType_Internal;
        break;
    default:
        error_type = WGPUErrorType_Unknown;
        break;
    }

    WGPUStringView popped_error_message = stringWasiToNative(&message);
    cb.callback(WGPUPopErrorScopeStatus_Success, error_type, popped_error_message, cb.userdata1, cb.userdata2);
    free((void*)popped_error_message.data);

    imports_string_free(&message);
    wasi_webgpu_webgpu_gpu_error_drop_own(popped_error.val);
}

static uint32_t callPopErrorScope(void* args, void* result) {
    return wasi_webgpu_webgpu_method_gpu_device_pop_error_scope(
        *(wasi_webgpu_webgpu_borrow_gpu_device_t*)args, result);
}

WGPUFuture wgpuDevicePopErrorScope(WGPUDevice device, WGPUPopErrorScopeCallbackInfo callbackInfo) {
    if (!device) unreachable();
    validateCallbackMode(callbackInfo.mode);

    WGPUPopErrorScopeCallbackInfo* cb = malloc(sizeof *cb);
    if (!cb) oom();
    *cb = callbackInfo;

    // args is just the handle to the device since that's all pop_error_scope takes
    wasi_webgpu_webgpu_borrow_gpu_device_t args = wasi_webgpu_webgpu_borrow_gpu_device(device->device);
    return (WGPUFuture){.id = async_call((async_call_desc){
        .call = &callPopErrorScope,
        .args = &args,
        .args_size = sizeof args,
        .result_size = sizeof(wasi_webgpu_webgpu_result_option_own_gpu_error_pop_error_scope_error_t),
        .on_done = &onPopErrorScopeDone,
        .userdata = cb,
        .tag = (uint32_t)callbackInfo.mode,
    })};
}

void wgpuDevicePushErrorScope(WGPUDevice device, WGPUErrorFilter filter) {
    if (!device) unreachable();
    wasi_webgpu_webgpu_gpu_error_filter_t wasi_filter;
    switch (filter) {
    case WGPUErrorFilter_Validation:
        wasi_filter = WASI_WEBGPU_WEBGPU_GPU_ERROR_FILTER_VALIDATION;
        break;
    case WGPUErrorFilter_OutOfMemory:
        wasi_filter = WASI_WEBGPU_WEBGPU_GPU_ERROR_FILTER_OUT_OF_MEMORY;
        break;
    case WGPUErrorFilter_Internal:
        wasi_filter = WASI_WEBGPU_WEBGPU_GPU_ERROR_FILTER_INTERNAL;
        break;
    default:
        unreachable();
    }
    wasi_webgpu_webgpu_method_gpu_device_push_error_scope(
        wasi_webgpu_webgpu_borrow_gpu_device(device->device),
        wasi_filter
    );
}

// void wgpuDeviceSetLabel(WGPUDevice device, WGPUStringView label)
// {
// }

void wgpuDeviceAddRef(WGPUDevice device) {
    if (!device) unreachable();
    device->refCount++;
}

void wgpuDeviceRelease(WGPUDevice device) {
    if (!device) unreachable();
    if (device->refCount == 0) unreachable();
    device->refCount--;
    if (device->refCount == 0) {
        wasi_webgpu_webgpu_gpu_device_drop_own(device->device);
        free(device);
    }
}

// WGPUSurface wgpuInstanceCreateSurface(WGPUInstance instance, WGPUSurfaceDescriptor const* descriptor)
// {
// }

// WGPUStatus wgpuInstanceGetWGSLLanguageFeatures(WGPUInstance instance, WGPUSupportedWGSLLanguageFeatures* features)
// {
// }

WGPUBool wgpuInstanceHasWGSLLanguageFeature(WGPUInstance instance, WGPUWGSLLanguageFeatureName feature) {
    if (!instance) unreachable();

    const char* name;
    switch (feature) {
    case WGPUWGSLLanguageFeatureName_ReadonlyAndReadwriteStorageTextures:
        name = "readonly_and_readwrite_storage_textures";
        break;
    case WGPUWGSLLanguageFeatureName_Packed4x8IntegerDotProduct:
        name = "packed_4x8_integer_dot_product";
        break;
    case WGPUWGSLLanguageFeatureName_UnrestrictedPointerParameters:
        name = "unrestricted_pointer_parameters";
        break;
    case WGPUWGSLLanguageFeatureName_PointerCompositeAccess:
        name = "pointer_composite_access";
        break;
    case WGPUWGSLLanguageFeatureName_UniformBufferStandardLayout:
        name = "uniform_buffer_standard_layout";
        break;
    case WGPUWGSLLanguageFeatureName_SubgroupId:
        name = "subgroup_id";
        break;
    case WGPUWGSLLanguageFeatureName_SubgroupUniformity:
        name = "subgroup_uniformity";
        break;
    case WGPUWGSLLanguageFeatureName_TextureAndSamplerLet:
        name = "texture_and_sampler_let";
        break;
    case WGPUWGSLLanguageFeatureName_TextureFormatsTier1:
        name = "texture_formats_tier1";
        break;
    case WGPUWGSLLanguageFeatureName_LinearIndexing:
        name = "linear_indexing";
        break;
    case WGPUWGSLLanguageFeatureName_ImmediateAddressSpace:
        name = "immediate_address_space";
        break;
    case WGPUWGSLLanguageFeatureName_FragmentDepth:
        name = "fragment_depth";
        break;
    case WGPUWGSLLanguageFeatureName_BufferView:
        name = "buffer_view";
        break;
    case WGPUWGSLLanguageFeatureName_SwizzleAssignment:
        name = "swizzle_assignment";
        break;
    // TODO: enable once added to webgpu.h
    // case WGPUWGSLLanguageFeatureName_AtomicVec2uMinMax:
    //     name = "atomic_vec2u_min_max";
    //     break;
    default:
        // Not supported by wasi:webgpu
        return false;
    }

    if (!instance->hasWgslFeatures) {
        instance->wgslFeatures =
            wasi_webgpu_webgpu_method_gpu_wgsl_language_features(wasi_webgpu_webgpu_borrow_gpu(instance->gpu));
        instance->hasWgslFeatures = true;
    }

    imports_string_t name_wasi = {.ptr = (uint8_t*)name, .len = strlen(name)};
    return wasi_webgpu_webgpu_method_wgsl_language_features_has(
        wasi_webgpu_webgpu_borrow_wgsl_language_features(instance->wgslFeatures),
        &name_wasi
    );
}

// every operation registers its WGPUCallbackMode as its dispatch tag
static bool mayDispatchProcessEvents(async_future_t id, uint32_t tag, void* ctx) {
    (void)id;
    (void)ctx;
    WGPUCallbackMode mode = (WGPUCallbackMode)tag;
    return mode == WGPUCallbackMode_AllowProcessEvents || mode == WGPUCallbackMode_AllowSpontaneous;
}

void wgpuInstanceProcessEvents(WGPUInstance instance) {
    if (!instance) unreachable();
    async_dispatch_ready(&mayDispatchProcessEvents, NULL);
}

static void onRequestAdapterDone(void* result_untyped, void* userdata) {
    wasi_webgpu_webgpu_option_own_gpu_adapter_t* result = result_untyped;
    WGPURequestAdapterCallbackInfo cb = *(WGPURequestAdapterCallbackInfo*)userdata;
    if (!result->is_some) {
        cb.callback(WGPURequestAdapterStatus_Unavailable, NULL, WGPU_STRING_VIEW_INIT, cb.userdata1, cb.userdata2);
        return;
    }

    WGPUAdapterImpl* adapter = malloc(sizeof(WGPUAdapterImpl));
    if (!adapter) oom();
    adapter->refCount = 1;
    adapter->adapter = result->val;
    cb.callback(WGPURequestAdapterStatus_Success, adapter, WGPU_STRING_VIEW_INIT, cb.userdata1, cb.userdata2);
}

static uint32_t callRequestAdapter(void* args, void* result) {
    return wasi_webgpu_webgpu_method_gpu_request_adapter(args, result);
}

static void freeRequestAdapterArgs(void* args_untyped) {
    wasi_webgpu_webgpu_method_gpu_request_adapter_args_t* args = args_untyped;
    if (args->options.is_some) {
        wasi_webgpu_webgpu_gpu_request_adapter_options_free(&args->options.val);
    }
}

WGPUFuture wgpuInstanceRequestAdapter(
    WGPUInstance instance,
    WGPURequestAdapterOptions const* options,
    WGPURequestAdapterCallbackInfo callbackInfo
) {
    if (!instance) unreachable();
    validateCallbackMode(callbackInfo.mode);

    wasi_webgpu_webgpu_gpu_request_adapter_options_t wasi_options = {};
    if (options) {
        wasi_options.feature_level = featureLevelNativeToWasi(options->featureLevel);
        wasi_options.power_preference = powerPreferenceNativeToWasi(options->powerPreference);
        wasi_options.force_fallback_adapter.is_some = true;
        wasi_options.force_fallback_adapter.val = options->forceFallbackAdapter;
    }
    // TODO: set xr_compatible

    WGPURequestAdapterCallbackInfo* cb = malloc(sizeof *cb);
    if (!cb) oom();
    *cb = callbackInfo;

    wasi_webgpu_webgpu_method_gpu_request_adapter_args_t args = {
        .self = wasi_webgpu_webgpu_borrow_gpu(instance->gpu),
        .options = {.is_some = options != NULL, .val = wasi_options},
    };
    return (WGPUFuture){.id = async_call((async_call_desc){
        .call = &callRequestAdapter,
        .args = &args,
        .args_size = sizeof args,
        .args_free = &freeRequestAdapterArgs,
        .result_size = sizeof(wasi_webgpu_webgpu_option_own_gpu_adapter_t),
        .on_done = &onRequestAdapterDone,
        .userdata = cb,
        .tag = (uint32_t)callbackInfo.mode,
    })};
}

typedef struct {
    WGPUFutureWaitInfo const* futures;
    size_t count;
} WaitAnyDispatchCtx;

// accepts the futures being waited on, plus AllowSpontaneous ones
static bool mayDispatchWaitAny(async_future_t id, uint32_t tag, void* ctx) {
    WaitAnyDispatchCtx const* wait = ctx;
    for (size_t i = 0; i < wait->count; i++) {
        if (wait->futures[i].future.id == id) return true;
    }
    return (WGPUCallbackMode)tag == WGPUCallbackMode_AllowSpontaneous;
}

WGPUWaitStatus
wgpuInstanceWaitAny(WGPUInstance instance, size_t futureCount, WGPUFutureWaitInfo* futures, uint64_t timeoutNS) {
    if (!instance) unreachable();

    for (size_t i = 0; i < futureCount; i++) {
        if (futures[i].future.id == 0) {
            // TODO: support `0` if required by webgpu.h
            abort();
        }
    }

    // nothing was asked for, so nothing can complete
    if (futureCount == 0) {
        return WGPUWaitStatus_TimedOut;
    }

    WaitAnyDispatchCtx ctx = {.futures = futures, .count = futureCount};
    for (;;) {
        // Fire callbacks for the eligible futures that have completed so far (non-blocking)
        async_dispatch_ready(&mayDispatchWaitAny, &ctx);

        bool anyRequestedComplete = false;
        for (size_t i = 0; i < futureCount; i++) {
            uint64_t id = futures[i].future.id;
            if (async_future_pending(id)) {
                futures[i].completed = false;
            } else {
                // issued and no longer pending -> it has completed
                futures[i].completed = true;
                anyRequestedComplete = true;
            }
        }

        if (anyRequestedComplete) {
            return WGPUWaitStatus_Success;
        }
        if (timeoutNS == 0) {
            return WGPUWaitStatus_TimedOut;
        }

        // something requested is still pending and the caller allowed waiting
        // TODO: honor finite timeouts, this blocks until a subtask completes
        if (!async_block_on_any(&mayDispatchWaitAny, &ctx)) {
            // a still-pending future the dispatch above skipped must be running
            unreachable();
        }
    }
}

void wgpuInstanceAddRef(WGPUInstance instance) {
    if (!instance) unreachable();
    instance->refCount++;
}

void wgpuInstanceRelease(WGPUInstance instance) {
    if (!instance) unreachable();
    if (instance->refCount == 0) unreachable();
    instance->refCount--;
    if (instance->refCount == 0) {
        // TODO: fire the leftovers with *_CallbackCancelled instead of aborting
        if (async_pending_count() > 0) abort();
        if (instance->hasWgslFeatures) wasi_webgpu_webgpu_wgsl_language_features_drop_own(instance->wgslFeatures);
        wasi_webgpu_webgpu_gpu_drop_own(instance->gpu);
        free(instance);
        g_instanceLive = false;
    }
}

// void wgpuPipelineLayoutSetLabel(WGPUPipelineLayout pipelineLayout, WGPUStringView label)
// {
// }

void wgpuPipelineLayoutAddRef(WGPUPipelineLayout pipelineLayout) {
    if (!pipelineLayout) unreachable();
    pipelineLayout->refCount++;
}

void wgpuPipelineLayoutRelease(WGPUPipelineLayout pipelineLayout) {
    if (!pipelineLayout) unreachable();
    if (pipelineLayout->refCount == 0) unreachable();
    pipelineLayout->refCount--;
    if (pipelineLayout->refCount == 0) {
        wasi_webgpu_webgpu_gpu_pipeline_layout_drop_own(pipelineLayout->pipeline_layout);
        free(pipelineLayout);
    }
}

void wgpuQuerySetDestroy(WGPUQuerySet querySet) {
    if (!querySet) return;
    wasi_webgpu_webgpu_method_gpu_query_set_destroy(wasi_webgpu_webgpu_borrow_gpu_query_set(querySet->query_set));
}

// uint32_t wgpuQuerySetGetCount(WGPUQuerySet querySet)
// {
// }

// WGPUQueryType wgpuQuerySetGetType(WGPUQuerySet querySet)
// {
// }

// void wgpuQuerySetSetLabel(WGPUQuerySet querySet, WGPUStringView label)
// {
// }

void wgpuQuerySetAddRef(WGPUQuerySet querySet) {
    if (!querySet) unreachable();
    querySet->refCount++;
}

void wgpuQuerySetRelease(WGPUQuerySet querySet) {
    if (!querySet) unreachable();
    if (querySet->refCount == 0) unreachable();
    querySet->refCount--;
    if (querySet->refCount == 0) {
        wasi_webgpu_webgpu_gpu_query_set_drop_own(querySet->query_set);
        free(querySet);
    }
}

static void onQueueWorkDone(void* result_untyped, void* userdata) {
    // on-submitted-work-done has no result, so completing the subtask is success
    (void)result_untyped;
    WGPUQueueWorkDoneCallbackInfo cb = *(WGPUQueueWorkDoneCallbackInfo*)userdata;
    cb.callback(WGPUQueueWorkDoneStatus_Success, WGPU_STRING_VIEW_INIT, cb.userdata1, cb.userdata2);
}

static uint32_t callQueueOnSubmittedWorkDone(void* args, void* result) {
    (void)result;
    return wasi_webgpu_webgpu_method_gpu_queue_on_submitted_work_done(
        *(wasi_webgpu_webgpu_borrow_gpu_queue_t*)args);
}

WGPUFuture wgpuQueueOnSubmittedWorkDone(WGPUQueue queue, WGPUQueueWorkDoneCallbackInfo callbackInfo) {
    if (!queue) unreachable();
    validateCallbackMode(callbackInfo.mode);

    WGPUQueueWorkDoneCallbackInfo* cb = malloc(sizeof *cb);
    if (!cb) oom();
    *cb = callbackInfo;

    // args is just the handle to the queue since that's all on_submitted_work_done takes
    wasi_webgpu_webgpu_borrow_gpu_queue_t args = wasi_webgpu_webgpu_borrow_gpu_queue(queue->queue);
    return (WGPUFuture){.id = async_call((async_call_desc){
        .call = &callQueueOnSubmittedWorkDone,
        .args = &args,
        .args_size = sizeof args,
        .on_done = &onQueueWorkDone,
        .userdata = cb,
        .tag = (uint32_t)callbackInfo.mode,
    })};
}

// void wgpuQueueSetLabel(WGPUQueue queue, WGPUStringView label)
// {
// }

void wgpuQueueSubmit(WGPUQueue queue, size_t commandCount, WGPUCommandBuffer const* commands) {
    if (!queue) unreachable();
    wasi_webgpu_webgpu_list_borrow_gpu_command_buffer_t commands_wasi = {
        .ptr = malloc(sizeof(wasi_webgpu_webgpu_borrow_gpu_command_buffer_t) * commandCount),
        .len = commandCount
    };
    if (!commands_wasi.ptr) oom();
    for (size_t i = 0; i < commandCount; i++) {
        commands_wasi.ptr[i] = wasi_webgpu_webgpu_borrow_gpu_command_buffer(commands[i]->command_buffer);
    }
    wasi_webgpu_webgpu_method_gpu_queue_submit(wasi_webgpu_webgpu_borrow_gpu_queue(queue->queue), &commands_wasi);

    wasi_webgpu_webgpu_list_borrow_gpu_command_buffer_free(&commands_wasi);
}

void wgpuQueueWriteBuffer(WGPUQueue queue, WGPUBuffer buffer, uint64_t bufferOffset, void const* data, size_t size) {
    if (!queue || !buffer || !data) unreachable();

    imports_list_u8_t data_wasi = {
        .ptr = (uint8_t*)data,
        .len = size,
    };

    wasi_webgpu_webgpu_write_buffer_error_t err;
    bool success = wasi_webgpu_webgpu_method_gpu_queue_write_buffer_with_copy(
        wasi_webgpu_webgpu_borrow_gpu_queue(queue->queue),
        wasi_webgpu_webgpu_borrow_gpu_buffer(buffer->buffer),
        bufferOffset,
        &data_wasi,
        NULL, // no data-offset in webgpu.h
        NULL, // no data-size in webgpu.h
        &err
    );
    if (!success) {
        wasi_webgpu_webgpu_write_buffer_error_free(&err);
        todo();
    }
}

// void wgpuQueueWriteTexture(WGPUQueue queue, WGPUTexelCopyTextureInfo const* destination, void const* data, size_t
// dataSize,
//     WGPUTexelCopyBufferLayout const* dataLayout, WGPUExtent3D const* writeSize)
// {
// }

void wgpuQueueAddRef(WGPUQueue queue) {
    if (!queue) unreachable();
    queue->refCount++;
}

void wgpuQueueRelease(WGPUQueue queue) {
    if (!queue) unreachable();
    if (queue->refCount == 0) unreachable();
    queue->refCount--;
    if (queue->refCount == 0) {
        wasi_webgpu_webgpu_gpu_queue_drop_own(queue->queue);
        free(queue);
    }
}

// void wgpuRenderBundleSetLabel(WGPURenderBundle renderBundle, WGPUStringView label)
// {
// }

void wgpuRenderBundleAddRef(WGPURenderBundle renderBundle) {
    if (!renderBundle) unreachable();
    renderBundle->refCount++;
}

void wgpuRenderBundleRelease(WGPURenderBundle renderBundle) {
    if (!renderBundle) unreachable();
    if (renderBundle->refCount == 0) unreachable();
    renderBundle->refCount--;
    if (renderBundle->refCount == 0) {
        wasi_webgpu_webgpu_gpu_render_bundle_drop_own(renderBundle->render_bundle);
        free(renderBundle);
    }
}

// void wgpuRenderBundleEncoderDraw(WGPURenderBundleEncoder renderBundleEncoder, uint32_t vertexCount,
//     uint32_t instanceCount, uint32_t firstVertex, uint32_t firstInstance)
// {
// }

// void wgpuRenderBundleEncoderDrawIndexed(WGPURenderBundleEncoder renderBundleEncoder, uint32_t indexCount,
//     uint32_t instanceCount, uint32_t firstIndex, int32_t baseVertex, uint32_t firstInstance)
// {
// }

// void wgpuRenderBundleEncoderDrawIndexedIndirect(WGPURenderBundleEncoder renderBundleEncoder, WGPUBuffer
// indirectBuffer,
//     uint64_t indirectOffset)
// {
// }

// void wgpuRenderBundleEncoderDrawIndirect(WGPURenderBundleEncoder renderBundleEncoder, WGPUBuffer indirectBuffer,
//     uint64_t indirectOffset)
// {
// }

// WGPURenderBundle wgpuRenderBundleEncoderFinish(WGPURenderBundleEncoder renderBundleEncoder,
//     WGPURenderBundleDescriptor const* descriptor)
// {
// }

// void wgpuRenderBundleEncoderInsertDebugMarker(WGPURenderBundleEncoder renderBundleEncoder, WGPUStringView
// markerLabel)
// {
// }

// void wgpuRenderBundleEncoderPopDebugGroup(WGPURenderBundleEncoder renderBundleEncoder)
// {
// }

// void wgpuRenderBundleEncoderPushDebugGroup(WGPURenderBundleEncoder renderBundleEncoder, WGPUStringView groupLabel)
// {
// }

// void wgpuRenderBundleEncoderSetBindGroup(WGPURenderBundleEncoder renderBundleEncoder, uint32_t groupIndex,
//     WGPUBindGroup group, size_t dynamicOffsetCount, uint32_t const* dynamicOffsets)
// {
// }

// void wgpuRenderBundleEncoderSetIndexBuffer(WGPURenderBundleEncoder renderBundleEncoder, WGPUBuffer buffer,
//     WGPUIndexFormat format, uint64_t offset, uint64_t size)
// {
// }

// void wgpuRenderBundleEncoderSetLabel(WGPURenderBundleEncoder renderBundleEncoder, WGPUStringView label)
// {
// }

// void wgpuRenderBundleEncoderSetPipeline(WGPURenderBundleEncoder renderBundleEncoder, WGPURenderPipeline pipeline)
// {
// }

// void wgpuRenderBundleEncoderSetVertexBuffer(WGPURenderBundleEncoder renderBundleEncoder, uint32_t slot,
//     WGPUBuffer buffer, uint64_t offset, uint64_t size)
// {
// }

void wgpuRenderBundleEncoderAddRef(WGPURenderBundleEncoder renderBundleEncoder) {
    if (!renderBundleEncoder) unreachable();
    renderBundleEncoder->refCount++;
}

void wgpuRenderBundleEncoderRelease(WGPURenderBundleEncoder renderBundleEncoder) {
    if (!renderBundleEncoder) unreachable();
    if (renderBundleEncoder->refCount == 0) unreachable();
    renderBundleEncoder->refCount--;
    if (renderBundleEncoder->refCount == 0) {
        wasi_webgpu_webgpu_gpu_render_bundle_encoder_drop_own(renderBundleEncoder->render_bundle_encoder);
        free(renderBundleEncoder);
    }
}

// void wgpuRenderPassEncoderBeginOcclusionQuery(WGPURenderPassEncoder renderPassEncoder, uint32_t queryIndex)
// {
// }

// void wgpuRenderPassEncoderDraw(WGPURenderPassEncoder renderPassEncoder, uint32_t vertexCount, uint32_t instanceCount,
//     uint32_t firstVertex, uint32_t firstInstance)
// {
// }

// void wgpuRenderPassEncoderDrawIndexed(WGPURenderPassEncoder renderPassEncoder, uint32_t indexCount,
//     uint32_t instanceCount, uint32_t firstIndex, int32_t baseVertex, uint32_t firstInstance)
// {
// }

// void wgpuRenderPassEncoderDrawIndexedIndirect(WGPURenderPassEncoder renderPassEncoder, WGPUBuffer indirectBuffer,
//     uint64_t indirectOffset)
// {
// }

// void wgpuRenderPassEncoderDrawIndirect(WGPURenderPassEncoder renderPassEncoder, WGPUBuffer indirectBuffer,
//     uint64_t indirectOffset)
// {
// }

// void wgpuRenderPassEncoderEnd(WGPURenderPassEncoder renderPassEncoder)
// {
// }

// void wgpuRenderPassEncoderEndOcclusionQuery(WGPURenderPassEncoder renderPassEncoder)
// {
// }

// void wgpuRenderPassEncoderExecuteBundles(WGPURenderPassEncoder renderPassEncoder, size_t bundleCount,
//     WGPURenderBundle const* bundles)
// {
// }

// void wgpuRenderPassEncoderInsertDebugMarker(WGPURenderPassEncoder renderPassEncoder, WGPUStringView markerLabel)
// {
// }

// void wgpuRenderPassEncoderPopDebugGroup(WGPURenderPassEncoder renderPassEncoder)
// {
// }

// void wgpuRenderPassEncoderPushDebugGroup(WGPURenderPassEncoder renderPassEncoder, WGPUStringView groupLabel)
// {
// }

// void wgpuRenderPassEncoderSetBindGroup(WGPURenderPassEncoder renderPassEncoder, uint32_t groupIndex,
//     WGPUBindGroup group, size_t dynamicOffsetCount, uint32_t const* dynamicOffsets)
// {
// }

// void wgpuRenderPassEncoderSetBlendConstant(WGPURenderPassEncoder renderPassEncoder, WGPUColor const* color)
// {
// }

// void wgpuRenderPassEncoderSetIndexBuffer(WGPURenderPassEncoder renderPassEncoder, WGPUBuffer buffer,
//     WGPUIndexFormat format, uint64_t offset, uint64_t size)
// {
// }

// void wgpuRenderPassEncoderSetLabel(WGPURenderPassEncoder renderPassEncoder, WGPUStringView label)
// {
// }

// void wgpuRenderPassEncoderSetPipeline(WGPURenderPassEncoder renderPassEncoder, WGPURenderPipeline pipeline)
// {
// }

// void wgpuRenderPassEncoderSetScissorRect(WGPURenderPassEncoder renderPassEncoder, uint32_t x, uint32_t y,
//     uint32_t width, uint32_t height)
// {
// }

// void wgpuRenderPassEncoderSetStencilReference(WGPURenderPassEncoder renderPassEncoder, uint32_t reference)
// {
// }

// void wgpuRenderPassEncoderSetVertexBuffer(WGPURenderPassEncoder renderPassEncoder, uint32_t slot, WGPUBuffer buffer,
//     uint64_t offset, uint64_t size)
// {
// }

// void wgpuRenderPassEncoderSetViewport(WGPURenderPassEncoder renderPassEncoder, float x, float y, float width,
//     float height, float minDepth, float maxDepth)
// {
// }

void wgpuRenderPassEncoderAddRef(WGPURenderPassEncoder renderPassEncoder) {
    if (!renderPassEncoder) unreachable();
    renderPassEncoder->refCount++;
}

void wgpuRenderPassEncoderRelease(WGPURenderPassEncoder renderPassEncoder) {
    if (!renderPassEncoder) unreachable();
    if (renderPassEncoder->refCount == 0) unreachable();
    renderPassEncoder->refCount--;
    if (renderPassEncoder->refCount == 0) {
        wasi_webgpu_webgpu_gpu_render_pass_encoder_drop_own(renderPassEncoder->render_pass_encoder);
        free(renderPassEncoder);
    }
}

// WGPUBindGroupLayout wgpuRenderPipelineGetBindGroupLayout(WGPURenderPipeline renderPipeline, uint32_t groupIndex)
// {
// }

// void wgpuRenderPipelineSetLabel(WGPURenderPipeline renderPipeline, WGPUStringView label)
// {
// }

void wgpuRenderPipelineAddRef(WGPURenderPipeline renderPipeline) {
    if (!renderPipeline) unreachable();
    renderPipeline->refCount++;
}

void wgpuRenderPipelineRelease(WGPURenderPipeline renderPipeline) {
    if (!renderPipeline) unreachable();
    if (renderPipeline->refCount == 0) unreachable();
    renderPipeline->refCount--;
    if (renderPipeline->refCount == 0) {
        wasi_webgpu_webgpu_gpu_render_pipeline_drop_own(renderPipeline->render_pipeline);
        free(renderPipeline);
    }
}

// void wgpuSamplerSetLabel(WGPUSampler sampler, WGPUStringView label)
// {
// }

void wgpuSamplerAddRef(WGPUSampler sampler) {
    if (!sampler) unreachable();
    sampler->refCount++;
}

void wgpuSamplerRelease(WGPUSampler sampler) {
    if (!sampler) unreachable();
    if (sampler->refCount == 0) unreachable();
    sampler->refCount--;
    if (sampler->refCount == 0) {
        wasi_webgpu_webgpu_gpu_sampler_drop_own(sampler->sampler);
        free(sampler);
    }
}

// WGPUFuture wgpuShaderModuleGetCompilationInfo(WGPUShaderModule shaderModule,
//     WGPUCompilationInfoCallbackInfo callbackInfo)
// {
// }

// void wgpuShaderModuleSetLabel(WGPUShaderModule shaderModule, WGPUStringView label)
// {
// }

void wgpuShaderModuleAddRef(WGPUShaderModule shaderModule) {
    if (!shaderModule) unreachable();
    shaderModule->refCount++;
}

void wgpuShaderModuleRelease(WGPUShaderModule shaderModule) {
    if (!shaderModule) unreachable();
    if (shaderModule->refCount == 0) unreachable();
    shaderModule->refCount--;
    if (shaderModule->refCount == 0) {
        wasi_webgpu_webgpu_gpu_shader_module_drop_own(shaderModule->module);
        free(shaderModule);
    }
}

void wgpuSupportedFeaturesFreeMembers(WGPUSupportedFeatures supportedFeatures) {
    free((void*)supportedFeatures.features);
}

// void wgpuSupportedWGSLLanguageFeaturesFreeMembers(WGPUSupportedWGSLLanguageFeatures supportedWGSLLanguageFeatures)
// {
// }

// void wgpuSurfaceConfigure(WGPUSurface surface, WGPUSurfaceConfiguration const* config)
// {
// }

// WGPUStatus wgpuSurfaceGetCapabilities(WGPUSurface surface, WGPUAdapter adapter, WGPUSurfaceCapabilities*
// capabilities)
// {
// }

// void wgpuSurfaceGetCurrentTexture(WGPUSurface surface, WGPUSurfaceTexture* surfaceTexture)
// {
// }

// WGPUStatus wgpuSurfacePresent(WGPUSurface surface)
// {
// }

// void wgpuSurfaceSetLabel(WGPUSurface surface, WGPUStringView label)
// {
// }

// void wgpuSurfaceUnconfigure(WGPUSurface surface)
// {
// }

// void wgpuSurfaceAddRef(WGPUSurface surface)
// {
// }

void wgpuSurfaceRelease(WGPUSurface surface) {
    // Defined, not commented out, because webgpu_cpp.h references it and the link fails without one.
    todo();
}

// void wgpuSurfaceCapabilitiesFreeMembers(WGPUSurfaceCapabilities surfaceCapabilities)
// {
// }

// WGPUTextureView wgpuTextureCreateView(WGPUTexture texture, WGPUTextureViewDescriptor const* descriptor)
// {
// }

// void wgpuTextureDestroy(WGPUTexture texture)
// {
// }

// uint32_t wgpuTextureGetDepthOrArrayLayers(WGPUTexture texture)
// {
// }

// WGPUTextureDimension wgpuTextureGetDimension(WGPUTexture texture)
// {
// }

// WGPUTextureFormat wgpuTextureGetFormat(WGPUTexture texture)
// {
// }

// uint32_t wgpuTextureGetHeight(WGPUTexture texture)
// {
// }

// uint32_t wgpuTextureGetMipLevelCount(WGPUTexture texture)
// {
// }

// uint32_t wgpuTextureGetSampleCount(WGPUTexture texture)
// {
// }

// WGPUTextureUsage wgpuTextureGetUsage(WGPUTexture texture)
// {
// }

// uint32_t wgpuTextureGetWidth(WGPUTexture texture)
// {
// }

// void wgpuTextureSetLabel(WGPUTexture texture, WGPUStringView label)
// {
// }

void wgpuTextureAddRef(WGPUTexture texture) {
    if (!texture) unreachable();
    texture->refCount++;
}

void wgpuTextureRelease(WGPUTexture texture) {
    if (!texture) unreachable();
    if (texture->refCount == 0) unreachable();
    texture->refCount--;
    if (texture->refCount == 0) {
        wasi_webgpu_webgpu_gpu_texture_drop_own(texture->texture);
        free(texture);
    }
}

// void wgpuTextureViewSetLabel(WGPUTextureView textureView, WGPUStringView label)
// {
// }

void wgpuTextureViewAddRef(WGPUTextureView textureView) {
    if (!textureView) unreachable();
    textureView->refCount++;
}

void wgpuTextureViewRelease(WGPUTextureView textureView) {
    if (!textureView) unreachable();
    if (textureView->refCount == 0) unreachable();
    textureView->refCount--;
    if (textureView->refCount == 0) {
        wasi_webgpu_webgpu_gpu_texture_view_drop_own(textureView->texture_view);
        free(textureView);
    }
}

static void adapterInfoWasiToNative(wasi_webgpu_webgpu_own_gpu_adapter_info_t info_wasi, WGPUAdapterInfo* info) {
    wasi_webgpu_webgpu_borrow_gpu_adapter_info_t info_borrow =
        wasi_webgpu_webgpu_borrow_gpu_adapter_info(info_wasi);

    // defaults for fields wasi:webgpu doesn't expose
    *info = WGPU_ADAPTER_INFO_INIT;

    imports_string_t s;
    wasi_webgpu_webgpu_method_gpu_adapter_info_vendor(info_borrow, &s);
    info->vendor = stringWasiToNative(&s);
    imports_string_free(&s);
    wasi_webgpu_webgpu_method_gpu_adapter_info_architecture(info_borrow, &s);
    info->architecture = stringWasiToNative(&s);
    imports_string_free(&s);
    wasi_webgpu_webgpu_method_gpu_adapter_info_device(info_borrow, &s);
    info->device = stringWasiToNative(&s);
    imports_string_free(&s);
    wasi_webgpu_webgpu_method_gpu_adapter_info_description(info_borrow, &s);
    info->description = stringWasiToNative(&s);
    imports_string_free(&s);

    info->subgroupMinSize = wasi_webgpu_webgpu_method_gpu_adapter_info_subgroup_min_size(info_borrow);
    info->subgroupMaxSize = wasi_webgpu_webgpu_method_gpu_adapter_info_subgroup_max_size(info_borrow);

    wasi_webgpu_webgpu_gpu_adapter_info_drop_own(info_wasi);
}

static imports_option_string_t optionalStringNativeToWasi(WGPUStringView const* stringNative) {
    imports_option_string_t string_wasi = {};
    if (!stringNative || !stringNative->data) return string_wasi;

    size_t len = stringNative->length;
    if (len == WGPU_STRLEN) {
        // WGPU_STRLEN sentinel means null-terminated — compute actual length
        len = strlen(stringNative->data);
    }

    string_wasi.is_some = true;
    string_wasi.val.ptr = malloc(len);
    if (!string_wasi.val.ptr) oom();
    memcpy(string_wasi.val.ptr, stringNative->data, len);
    string_wasi.val.len = len;

    return string_wasi;
}

static imports_string_t stringNativeToWasi(WGPUStringView const* stringNative) {
    if (!stringNative || !stringNative->data) unreachable();

    size_t len = stringNative->length;
    if (len == WGPU_STRLEN) {
        // WGPU_STRLEN sentinel means null-terminated — compute actual length
        len = strlen(stringNative->data);
    }

    imports_string_t string_wasi = {};
    string_wasi.ptr = malloc(len);
    if (!string_wasi.ptr) oom();
    memcpy(string_wasi.ptr, stringNative->data, len);
    string_wasi.len = len;

    return string_wasi;
}

static WGPUStringView stringWasiToNative(imports_string_t const* string_wasi) {
    if (string_wasi->len == 0) {
        return (WGPUStringView){
            .data = NULL,
            .length = 0
        };
    }

    char* buf = malloc(string_wasi->len);
    if (!buf) oom();
    memcpy(buf, string_wasi->ptr, string_wasi->len);
    return (WGPUStringView){
        .data = buf,
        .length = string_wasi->len
    };
}

static WGPUBufferMapState bufferMapStateWasiToNative(wasi_webgpu_webgpu_gpu_buffer_map_state_t const buffer_map_state) {
    switch (buffer_map_state) {
    case WASI_WEBGPU_WEBGPU_GPU_BUFFER_MAP_STATE_UNMAPPED:
        return WGPUBufferMapState_Unmapped;
    case WASI_WEBGPU_WEBGPU_GPU_BUFFER_MAP_STATE_PENDING:
        return WGPUBufferMapState_Pending;
    case WASI_WEBGPU_WEBGPU_GPU_BUFFER_MAP_STATE_MAPPED:
        return WGPUBufferMapState_Mapped;
    default:
        unreachable();
    }
}

// Map flag bits explicitly; webgpu.h and WIT number them independently.
// TODO: https://github.com/WebAssembly/component-model/issues/662
static const struct {
    WGPUBufferUsage native;
    wasi_webgpu_webgpu_gpu_buffer_usage_t wasi;
} bufferUsageBits[] = {
    {WGPUBufferUsage_MapRead, WASI_WEBGPU_WEBGPU_GPU_BUFFER_USAGE_MAP_READ},
    {WGPUBufferUsage_MapWrite, WASI_WEBGPU_WEBGPU_GPU_BUFFER_USAGE_MAP_WRITE},
    {WGPUBufferUsage_CopySrc, WASI_WEBGPU_WEBGPU_GPU_BUFFER_USAGE_COPY_SRC},
    {WGPUBufferUsage_CopyDst, WASI_WEBGPU_WEBGPU_GPU_BUFFER_USAGE_COPY_DST},
    {WGPUBufferUsage_Index, WASI_WEBGPU_WEBGPU_GPU_BUFFER_USAGE_INDEX},
    {WGPUBufferUsage_Vertex, WASI_WEBGPU_WEBGPU_GPU_BUFFER_USAGE_VERTEX},
    {WGPUBufferUsage_Uniform, WASI_WEBGPU_WEBGPU_GPU_BUFFER_USAGE_UNIFORM},
    {WGPUBufferUsage_Storage, WASI_WEBGPU_WEBGPU_GPU_BUFFER_USAGE_STORAGE},
    {WGPUBufferUsage_Indirect, WASI_WEBGPU_WEBGPU_GPU_BUFFER_USAGE_INDIRECT},
    {WGPUBufferUsage_QueryResolve, WASI_WEBGPU_WEBGPU_GPU_BUFFER_USAGE_QUERY_RESOLVE},
};

static wasi_webgpu_webgpu_gpu_buffer_usage_t bufferUsageNativeToWasi(WGPUBufferUsage usage) {
    wasi_webgpu_webgpu_gpu_buffer_usage_t wasi = 0;
    for (size_t i = 0; i < sizeof(bufferUsageBits) / sizeof(*bufferUsageBits); i++) {
        if (usage & bufferUsageBits[i].native) wasi |= bufferUsageBits[i].wasi;
    }
    return wasi;
}

static WGPUBufferUsage bufferUsageWasiToNative(wasi_webgpu_webgpu_gpu_buffer_usage_t wasi) {
    WGPUBufferUsage usage = 0;
    for (size_t i = 0; i < sizeof(bufferUsageBits) / sizeof(*bufferUsageBits); i++) {
        if (wasi & bufferUsageBits[i].wasi) usage |= bufferUsageBits[i].native;
    }
    return usage;
}

// Map flag bits explicitly; see bufferUsageBits.
static wasi_webgpu_webgpu_gpu_map_mode_t mapModeNativeToWasi(WGPUMapMode mode) {
    wasi_webgpu_webgpu_gpu_map_mode_t wasi = 0;
    if (mode & WGPUMapMode_Read) wasi |= WASI_WEBGPU_WEBGPU_GPU_MAP_MODE_READ;
    if (mode & WGPUMapMode_Write) wasi |= WASI_WEBGPU_WEBGPU_GPU_MAP_MODE_WRITE;
    return wasi;
}

static imports_option_string_t featureLevelNativeToWasi(WGPUFeatureLevel featureLevel) {
    imports_option_string_t output = {};
    if (featureLevel == WGPUFeatureLevel_Undefined) {
        return output;
    }

    output.is_some = true;
    switch (featureLevel) {
    case WGPUFeatureLevel_Compatibility:
        imports_string_dup(&output.val, "compatibility");
        break;
    case WGPUFeatureLevel_Core:
        imports_string_dup(&output.val, "core");
        break;
    default:
        unreachable();
    }
    return output;
}

static wasi_webgpu_webgpu_option_gpu_power_preference_t powerPreferenceNativeToWasi(WGPUPowerPreference powerPreference) {
    wasi_webgpu_webgpu_option_gpu_power_preference_t output = {};
    if (powerPreference == WGPUPowerPreference_Undefined) {
        return output;
    }

    output.is_some = true;
    switch (powerPreference) {
    case WGPUPowerPreference_LowPower:
        output.val = WASI_WEBGPU_WEBGPU_GPU_POWER_PREFERENCE_LOW_POWER;
        break;
    case WGPUPowerPreference_HighPerformance:
        output.val = WASI_WEBGPU_WEBGPU_GPU_POWER_PREFERENCE_HIGH_PERFORMANCE;
        break;
    default:
        unreachable();
    }
    return output;
}

static wasi_webgpu_webgpu_gpu_feature_name_t featureNativeToWasi(WGPUFeatureName const feature) {
    switch (feature) {
    case WGPUFeatureName_DepthClipControl:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_DEPTH_CLIP_CONTROL;
    case WGPUFeatureName_Depth32FloatStencil8:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_DEPTH32FLOAT_STENCIL8;
    case WGPUFeatureName_TextureCompressionBC:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_TEXTURE_COMPRESSION_BC;
    case WGPUFeatureName_TextureCompressionBCSliced3D:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_TEXTURE_COMPRESSION_BC_SLICED3D;
    case WGPUFeatureName_TextureCompressionETC2:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_TEXTURE_COMPRESSION_ETC2;
    case WGPUFeatureName_TextureCompressionASTC:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_TEXTURE_COMPRESSION_ASTC;
    case WGPUFeatureName_TextureCompressionASTCSliced3D:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_TEXTURE_COMPRESSION_ASTC_SLICED3D;
    case WGPUFeatureName_TimestampQuery:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_TIMESTAMP_QUERY;
    case WGPUFeatureName_IndirectFirstInstance:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_INDIRECT_FIRST_INSTANCE;
    case WGPUFeatureName_ShaderF16:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_SHADER_F16;
    case WGPUFeatureName_RG11B10UfloatRenderable:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_RG11B10UFLOAT_RENDERABLE;
    case WGPUFeatureName_BGRA8UnormStorage:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_BGRA8UNORM_STORAGE;
    case WGPUFeatureName_Float32Filterable:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_FLOAT32_FILTERABLE;
    case WGPUFeatureName_Float32Blendable:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_FLOAT32_BLENDABLE;
    case WGPUFeatureName_ClipDistances:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_CLIP_DISTANCES;
    case WGPUFeatureName_DualSourceBlending:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_DUAL_SOURCE_BLENDING;
    case WGPUFeatureName_Subgroups:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_SUBGROUPS;
    case WGPUFeatureName_CoreFeaturesAndLimits:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_CORE_FEATURES_AND_LIMITS;
    case WGPUFeatureName_TextureFormatsTier1:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_TEXTURE_FORMATS_TIER1;
    case WGPUFeatureName_TextureFormatsTier2:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_TEXTURE_FORMATS_TIER2;
    case WGPUFeatureName_PrimitiveIndex:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_PRIMITIVE_INDEX;
    case WGPUFeatureName_TextureComponentSwizzle:
        return WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_TEXTURE_COMPONENT_SWIZZLE;
    case WGPUFeatureName_SubgroupSizeControl:
        // not in webgpu.h yet
        todo();
    default:
        unreachable();
    }
}

// needed while feature checking is done with strings
// spec might change https://github.com/WebAssembly/wasi-gfx/issues/58
static imports_string_t featureNativeToWasiString(WGPUFeatureName const feature) {
    imports_string_t output = {};

    switch (feature) {
    case WGPUFeatureName_DepthClipControl:
        imports_string_dup(&output, "depth-clip-control");
        break;
    case WGPUFeatureName_Depth32FloatStencil8:
        imports_string_dup(&output, "depth32float-stencil8");
        break;
    case WGPUFeatureName_TextureCompressionBC:
        imports_string_dup(&output, "texture-compression-bc");
        break;
    case WGPUFeatureName_TextureCompressionBCSliced3D:
        imports_string_dup(&output, "texture-compression-bc-sliced3d");
        break;
    case WGPUFeatureName_TextureCompressionETC2:
        imports_string_dup(&output, "texture-compression-etc2");
        break;
    case WGPUFeatureName_TextureCompressionASTC:
        imports_string_dup(&output, "texture-compression-astc");
        break;
    case WGPUFeatureName_TextureCompressionASTCSliced3D:
        imports_string_dup(&output, "texture-compression-astc-sliced3d");
        break;
    case WGPUFeatureName_TimestampQuery:
        imports_string_dup(&output, "timestamp-query");
        break;
    case WGPUFeatureName_IndirectFirstInstance:
        imports_string_dup(&output, "indirect-first-instance");
        break;
    case WGPUFeatureName_ShaderF16:
        imports_string_dup(&output, "shader-f16");
        break;
    case WGPUFeatureName_RG11B10UfloatRenderable:
        imports_string_dup(&output, "rg11b10ufloat-renderable");
        break;
    case WGPUFeatureName_BGRA8UnormStorage:
        imports_string_dup(&output, "bgra8unorm-storage");
        break;
    case WGPUFeatureName_Float32Filterable:
        imports_string_dup(&output, "float32-filterable");
        break;
    case WGPUFeatureName_Float32Blendable:
        imports_string_dup(&output, "float32-blendable");
        break;
    case WGPUFeatureName_ClipDistances:
        imports_string_dup(&output, "clip-distances");
        break;
    case WGPUFeatureName_DualSourceBlending:
        imports_string_dup(&output, "dual-source-blending");
        break;
    case WGPUFeatureName_Subgroups:
        imports_string_dup(&output, "subgroups");
        break;
    case WGPUFeatureName_CoreFeaturesAndLimits:
        imports_string_dup(&output, "core-features-and-limits");
        break;
    case WGPUFeatureName_TextureFormatsTier1:
        imports_string_dup(&output, "texture-formats-tier1");
        break;
    case WGPUFeatureName_TextureFormatsTier2:
        imports_string_dup(&output, "texture-formats-tier2");
        break;
    case WGPUFeatureName_PrimitiveIndex:
        imports_string_dup(&output, "primitive-index");
        break;
    case WGPUFeatureName_TextureComponentSwizzle:
        imports_string_dup(&output, "texture-component-swizzle");
        break;
    case WGPUFeatureName_SubgroupSizeControl:
        imports_string_dup(&output, "subgroup-size-control");
        break;
    default:
        unreachable();
    }

    return output;
}

// TODO: remove `unused` once wgpuAdapterGetFeatures is implemented
__attribute__((unused))
static WGPUFeatureName featureWasiToNative(wasi_webgpu_webgpu_gpu_feature_name_t const feature) {
    switch (feature) {
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_DEPTH_CLIP_CONTROL:
        return WGPUFeatureName_DepthClipControl;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_DEPTH32FLOAT_STENCIL8:
        return WGPUFeatureName_Depth32FloatStencil8;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_TEXTURE_COMPRESSION_BC:
        return WGPUFeatureName_TextureCompressionBC;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_TEXTURE_COMPRESSION_BC_SLICED3D:
        return WGPUFeatureName_TextureCompressionBCSliced3D;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_TEXTURE_COMPRESSION_ETC2:
        return WGPUFeatureName_TextureCompressionETC2;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_TEXTURE_COMPRESSION_ASTC:
        return WGPUFeatureName_TextureCompressionASTC;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_TEXTURE_COMPRESSION_ASTC_SLICED3D:
        return WGPUFeatureName_TextureCompressionASTCSliced3D;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_TIMESTAMP_QUERY:
        return WGPUFeatureName_TimestampQuery;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_INDIRECT_FIRST_INSTANCE:
        return WGPUFeatureName_IndirectFirstInstance;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_SHADER_F16:
        return WGPUFeatureName_ShaderF16;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_RG11B10UFLOAT_RENDERABLE:
        return WGPUFeatureName_RG11B10UfloatRenderable;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_BGRA8UNORM_STORAGE:
        return WGPUFeatureName_BGRA8UnormStorage;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_FLOAT32_FILTERABLE:
        return WGPUFeatureName_Float32Filterable;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_FLOAT32_BLENDABLE:
        return WGPUFeatureName_Float32Blendable;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_CLIP_DISTANCES:
        return WGPUFeatureName_ClipDistances;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_DUAL_SOURCE_BLENDING:
        return WGPUFeatureName_DualSourceBlending;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_SUBGROUPS:
        return WGPUFeatureName_Subgroups;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_CORE_FEATURES_AND_LIMITS:
        return WGPUFeatureName_CoreFeaturesAndLimits;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_TEXTURE_FORMATS_TIER1:
        return WGPUFeatureName_TextureFormatsTier1;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_TEXTURE_FORMATS_TIER2:
        return WGPUFeatureName_TextureFormatsTier2;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_PRIMITIVE_INDEX:
        return WGPUFeatureName_PrimitiveIndex;
    case WASI_WEBGPU_WEBGPU_GPU_FEATURE_NAME_TEXTURE_COMPONENT_SWIZZLE:
        return WGPUFeatureName_TextureComponentSwizzle;
    default:
        unreachable();
    }
}

static wasi_webgpu_webgpu_option_own_record_option_gpu_size64_t limitsNativeToWasi(WGPULimits const* limits_native) {
#define ADD_LIMIT_U32(field, name)                                                                                     \
    if (limits_native->field != WGPU_LIMIT_U32_UNDEFINED) {                                                            \
        imports_string_t str = {};                                                                                     \
        imports_string_dup(&str, name);                                                                                \
        uint64_t val = (uint64_t)limits_native->field;                                                                 \
        wasi_webgpu_webgpu_method_record_option_gpu_size64_add(limits_wasi_borrow, &str, &val);                        \
    }
#define ADD_LIMIT_U64(field, name)                                                                                     \
    if (limits_native->field != WGPU_LIMIT_U64_UNDEFINED) {                                                            \
        imports_string_t str = {};                                                                                     \
        imports_string_dup(&str, name);                                                                                \
        uint64_t val = (uint64_t)limits_native->field;                                                                 \
        wasi_webgpu_webgpu_method_record_option_gpu_size64_add(limits_wasi_borrow, &str, &val);                        \
    }

    wasi_webgpu_webgpu_option_own_record_option_gpu_size64_t output = {};
    if (!limits_native) {
        return output;
    }

    output.is_some = true;
    output.val = wasi_webgpu_webgpu_constructor_record_option_gpu_size64();
    wasi_webgpu_webgpu_borrow_record_option_gpu_size64_t limits_wasi_borrow =
        wasi_webgpu_webgpu_borrow_record_option_gpu_size64(output.val);

    ADD_LIMIT_U32(maxTextureDimension1D, "max-texture-dimension1-d");
    ADD_LIMIT_U32(maxTextureDimension2D, "max-texture-dimension2-d");
    ADD_LIMIT_U32(maxTextureDimension3D, "max-texture-dimension3-d");
    ADD_LIMIT_U32(maxTextureArrayLayers, "max-texture-array-layers");
    ADD_LIMIT_U32(maxBindGroups, "max-bind-groups");
    ADD_LIMIT_U32(maxBindGroupsPlusVertexBuffers, "max-bind-groups-plus-vertex-buffers");
    ADD_LIMIT_U32(maxBindingsPerBindGroup, "max-bindings-per-bind-group");
    ADD_LIMIT_U32(maxDynamicUniformBuffersPerPipelineLayout, "max-dynamic-uniform-buffers-per-pipeline-layout");
    ADD_LIMIT_U32(maxDynamicStorageBuffersPerPipelineLayout, "max-dynamic-storage-buffers-per-pipeline-layout");
    ADD_LIMIT_U32(maxSampledTexturesPerShaderStage, "max-sampled-textures-per-shader-stage");
    ADD_LIMIT_U32(maxSamplersPerShaderStage, "max-samplers-per-shader-stage");
    ADD_LIMIT_U32(maxStorageBuffersPerShaderStage, "max-storage-buffers-per-shader-stage");
    ADD_LIMIT_U32(maxStorageTexturesPerShaderStage, "max-storage-textures-per-shader-stage");
    ADD_LIMIT_U32(maxUniformBuffersPerShaderStage, "max-uniform-buffers-per-shader-stage");
    ADD_LIMIT_U64(maxUniformBufferBindingSize, "max-uniform-buffer-binding-size");
    ADD_LIMIT_U64(maxStorageBufferBindingSize, "max-storage-buffer-binding-size");
    ADD_LIMIT_U32(minUniformBufferOffsetAlignment, "min-uniform-buffer-offset-alignment");
    ADD_LIMIT_U32(minStorageBufferOffsetAlignment, "min-storage-buffer-offset-alignment");
    ADD_LIMIT_U32(maxVertexBuffers, "max-vertex-buffers");
    ADD_LIMIT_U64(maxBufferSize, "max-buffer-size");
    ADD_LIMIT_U32(maxVertexAttributes, "max-vertex-attributes");
    ADD_LIMIT_U32(maxVertexBufferArrayStride, "max-vertex-buffer-array-stride");
    ADD_LIMIT_U32(maxInterStageShaderVariables, "max-inter-stage-shader-variables");
    ADD_LIMIT_U32(maxColorAttachments, "max-color-attachments");
    ADD_LIMIT_U32(maxColorAttachmentBytesPerSample, "max-color-attachment-bytes-per-sample");
    ADD_LIMIT_U32(maxComputeWorkgroupStorageSize, "max-compute-workgroup-storage-size");
    ADD_LIMIT_U32(maxComputeInvocationsPerWorkgroup, "max-compute-invocations-per-workgroup");
    ADD_LIMIT_U32(maxComputeWorkgroupSizeX, "max-compute-workgroup-size-x");
    ADD_LIMIT_U32(maxComputeWorkgroupSizeY, "max-compute-workgroup-size-y");
    ADD_LIMIT_U32(maxComputeWorkgroupSizeZ, "max-compute-workgroup-size-z");
    ADD_LIMIT_U32(maxComputeWorkgroupsPerDimension, "max-compute-workgroups-per-dimension");
    ADD_LIMIT_U32(maxImmediateSize, "max-immediate-size");

    return output;
}

static void limitsWasiToNative(wasi_webgpu_webgpu_own_gpu_supported_limits_t wasi_limits, WGPULimits* limits) {
    wasi_webgpu_webgpu_borrow_gpu_supported_limits_t wasi_limits_borrow =
        wasi_webgpu_webgpu_borrow_gpu_supported_limits(wasi_limits);
    limits->maxTextureDimension1D = wasi_webgpu_webgpu_method_gpu_supported_limits_max_texture_dimension1_d(wasi_limits_borrow);
    limits->maxTextureDimension2D = wasi_webgpu_webgpu_method_gpu_supported_limits_max_texture_dimension2_d(wasi_limits_borrow);
    limits->maxTextureDimension3D = wasi_webgpu_webgpu_method_gpu_supported_limits_max_texture_dimension3_d(wasi_limits_borrow);
    limits->maxTextureArrayLayers = wasi_webgpu_webgpu_method_gpu_supported_limits_max_texture_array_layers(wasi_limits_borrow);
    limits->maxBindGroups = wasi_webgpu_webgpu_method_gpu_supported_limits_max_bind_groups(wasi_limits_borrow);
    limits->maxBindGroupsPlusVertexBuffers = wasi_webgpu_webgpu_method_gpu_supported_limits_max_bind_groups_plus_vertex_buffers(wasi_limits_borrow);
    limits->maxBindingsPerBindGroup = wasi_webgpu_webgpu_method_gpu_supported_limits_max_bindings_per_bind_group(wasi_limits_borrow);
    limits->maxDynamicUniformBuffersPerPipelineLayout = wasi_webgpu_webgpu_method_gpu_supported_limits_max_dynamic_uniform_buffers_per_pipeline_layout(wasi_limits_borrow);
    limits->maxDynamicStorageBuffersPerPipelineLayout = wasi_webgpu_webgpu_method_gpu_supported_limits_max_dynamic_storage_buffers_per_pipeline_layout(wasi_limits_borrow);
    limits->maxSampledTexturesPerShaderStage = wasi_webgpu_webgpu_method_gpu_supported_limits_max_sampled_textures_per_shader_stage(wasi_limits_borrow);
    limits->maxSamplersPerShaderStage = wasi_webgpu_webgpu_method_gpu_supported_limits_max_samplers_per_shader_stage(wasi_limits_borrow);
    limits->maxStorageBuffersPerShaderStage = wasi_webgpu_webgpu_method_gpu_supported_limits_max_storage_buffers_per_shader_stage(wasi_limits_borrow);
    limits->maxStorageTexturesPerShaderStage = wasi_webgpu_webgpu_method_gpu_supported_limits_max_storage_textures_per_shader_stage(wasi_limits_borrow);
    limits->maxUniformBuffersPerShaderStage = wasi_webgpu_webgpu_method_gpu_supported_limits_max_uniform_buffers_per_shader_stage(wasi_limits_borrow);
    limits->maxUniformBufferBindingSize = wasi_webgpu_webgpu_method_gpu_supported_limits_max_uniform_buffer_binding_size(wasi_limits_borrow);
    limits->maxStorageBufferBindingSize = wasi_webgpu_webgpu_method_gpu_supported_limits_max_storage_buffer_binding_size(wasi_limits_borrow);
    limits->minUniformBufferOffsetAlignment = wasi_webgpu_webgpu_method_gpu_supported_limits_min_uniform_buffer_offset_alignment(wasi_limits_borrow);
    limits->minStorageBufferOffsetAlignment = wasi_webgpu_webgpu_method_gpu_supported_limits_min_storage_buffer_offset_alignment(wasi_limits_borrow);
    limits->maxVertexBuffers = wasi_webgpu_webgpu_method_gpu_supported_limits_max_vertex_buffers(wasi_limits_borrow);
    limits->maxBufferSize = wasi_webgpu_webgpu_method_gpu_supported_limits_max_buffer_size(wasi_limits_borrow);
    limits->maxVertexAttributes = wasi_webgpu_webgpu_method_gpu_supported_limits_max_vertex_attributes(wasi_limits_borrow);
    limits->maxVertexBufferArrayStride = wasi_webgpu_webgpu_method_gpu_supported_limits_max_vertex_buffer_array_stride(wasi_limits_borrow);
    limits->maxInterStageShaderVariables = wasi_webgpu_webgpu_method_gpu_supported_limits_max_inter_stage_shader_variables(wasi_limits_borrow);
    limits->maxColorAttachments = wasi_webgpu_webgpu_method_gpu_supported_limits_max_color_attachments(wasi_limits_borrow);
    limits->maxColorAttachmentBytesPerSample = wasi_webgpu_webgpu_method_gpu_supported_limits_max_color_attachment_bytes_per_sample(wasi_limits_borrow);
    limits->maxComputeWorkgroupStorageSize = wasi_webgpu_webgpu_method_gpu_supported_limits_max_compute_workgroup_storage_size(wasi_limits_borrow);
    limits->maxComputeInvocationsPerWorkgroup = wasi_webgpu_webgpu_method_gpu_supported_limits_max_compute_invocations_per_workgroup(wasi_limits_borrow);
    limits->maxComputeWorkgroupSizeX = wasi_webgpu_webgpu_method_gpu_supported_limits_max_compute_workgroup_size_x(wasi_limits_borrow);
    limits->maxComputeWorkgroupSizeY = wasi_webgpu_webgpu_method_gpu_supported_limits_max_compute_workgroup_size_y(wasi_limits_borrow);
    limits->maxComputeWorkgroupSizeZ = wasi_webgpu_webgpu_method_gpu_supported_limits_max_compute_workgroup_size_z(wasi_limits_borrow);
    limits->maxComputeWorkgroupsPerDimension = wasi_webgpu_webgpu_method_gpu_supported_limits_max_compute_workgroups_per_dimension(wasi_limits_borrow);
    limits->maxImmediateSize = wasi_webgpu_webgpu_method_gpu_supported_limits_max_immediate_size(wasi_limits_borrow);
}

static wasi_webgpu_webgpu_option_gpu_buffer_binding_layout_t bufferBindingLayoutNativeToWasi(WGPUBufferBindingLayout const* layout) {
    wasi_webgpu_webgpu_option_gpu_buffer_binding_layout_t wasi = {};
    if (layout->type == WGPUBufferBindingType_BindingNotUsed) return wasi;

    wasi.is_some = true;
    wasi.val.type.is_some = layout->type != WGPUBufferBindingType_Undefined;
    switch (layout->type) {
    case WGPUBufferBindingType_Undefined:
        break;
    case WGPUBufferBindingType_Uniform:
        wasi.val.type.val = WASI_WEBGPU_WEBGPU_GPU_BUFFER_BINDING_TYPE_UNIFORM;
        break;
    case WGPUBufferBindingType_Storage:
        wasi.val.type.val = WASI_WEBGPU_WEBGPU_GPU_BUFFER_BINDING_TYPE_STORAGE;
        break;
    case WGPUBufferBindingType_ReadOnlyStorage:
        wasi.val.type.val = WASI_WEBGPU_WEBGPU_GPU_BUFFER_BINDING_TYPE_READ_ONLY_STORAGE;
        break;
    default:
        unreachable();
    }
    wasi.val.has_dynamic_offset = (imports_option_bool_t){
        .is_some = true,
        .val = layout->hasDynamicOffset
    };
    wasi.val.min_binding_size = (wasi_webgpu_webgpu_option_gpu_size64_t){
        .is_some = layout->minBindingSize != 0,
        .val = layout->minBindingSize,
    };
    return wasi;
}

static wasi_webgpu_webgpu_option_gpu_sampler_binding_layout_t samplerBindingLayoutNativeToWasi(WGPUSamplerBindingLayout const* layout) {
    wasi_webgpu_webgpu_option_gpu_sampler_binding_layout_t wasi = {};
    if (layout->type == WGPUSamplerBindingType_BindingNotUsed) return wasi;

    wasi.is_some = true;
    wasi.val.type.is_some = layout->type != WGPUSamplerBindingType_Undefined;
    switch (layout->type) {
    case WGPUSamplerBindingType_Undefined:
        break;
    case WGPUSamplerBindingType_Filtering:
        wasi.val.type.val = WASI_WEBGPU_WEBGPU_GPU_SAMPLER_BINDING_TYPE_FILTERING;
        break;
    case WGPUSamplerBindingType_NonFiltering:
        wasi.val.type.val = WASI_WEBGPU_WEBGPU_GPU_SAMPLER_BINDING_TYPE_NON_FILTERING;
        break;
    case WGPUSamplerBindingType_Comparison:
        wasi.val.type.val = WASI_WEBGPU_WEBGPU_GPU_SAMPLER_BINDING_TYPE_COMPARISON;
        break;
    default:
        unreachable();
    }
    return wasi;
}

static wasi_webgpu_webgpu_option_gpu_texture_binding_layout_t textureBindingLayoutNativeToWasi(WGPUTextureBindingLayout const* layout) {
    wasi_webgpu_webgpu_option_gpu_texture_binding_layout_t wasi = {};
    if (layout->sampleType == WGPUTextureSampleType_BindingNotUsed) return wasi;
    todo();
}

static wasi_webgpu_webgpu_option_gpu_storage_texture_binding_layout_t storageTextureBindingLayoutNativeToWasi(WGPUStorageTextureBindingLayout const* layout) {
    wasi_webgpu_webgpu_option_gpu_storage_texture_binding_layout_t wasi = {};
    if (layout->access == WGPUStorageTextureAccess_BindingNotUsed) return wasi;
    todo();
}
