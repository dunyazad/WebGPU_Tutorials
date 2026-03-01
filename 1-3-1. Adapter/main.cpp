#include <iostream>
#include <vector>
#include <cassert>
#include <string_view>
#include <webgpu/webgpu.h>

#ifdef __EMSCRIPTEN__
# include <emscripten.h>
#endif

std::string_view wgpuStringViewToStringView(WGPUStringView view)
{
    if (view.data == nullptr)
    {
        return "";
    }
    if (view.length == WGPU_STRLEN)
    {
        return std::string_view(view.data);
    }
    return std::string_view(view.data, view.length);
}

WGPUAdapter requestAdapterSync(WGPUInstance instance, WGPURequestAdapterOptions const* options)
{
    struct UserData
    {
        WGPUAdapter adapter = nullptr;
        bool requestEnded = false;
    };
    UserData userData;

    auto onAdapterRequestEnded = [](WGPURequestAdapterStatus status, WGPUAdapter adapter, WGPUStringView message, void* userdata1, void* /*userdata2*/)
        {
            UserData& userDataReference = *reinterpret_cast<UserData*>(userdata1);
            if (status == WGPURequestAdapterStatus_Success)
            {
                userDataReference.adapter = adapter;
            }
            else
            {
                std::cout << "Could not get WebGPU adapter: " << wgpuStringViewToStringView(message) << std::endl;
            }
            userDataReference.requestEnded = true;
        };

    WGPURequestAdapterCallbackInfo callbackInfo = {};
    callbackInfo.nextInChain = nullptr;
    callbackInfo.mode = WGPUCallbackMode_WaitAnyOnly;
    callbackInfo.callback = onAdapterRequestEnded;
    callbackInfo.userdata1 = (void*)&userData;
    callbackInfo.userdata2 = nullptr;

    (void)wgpuInstanceRequestAdapter(instance, options, callbackInfo);

#ifdef __EMSCRIPTEN__
    while (!userData.requestEnded)
    {
        emscripten_sleep(100);
    }
#endif

    assert(userData.requestEnded);
    return userData.adapter;
}

void inspectAdapter(WGPUAdapter adapter)
{
#ifndef __EMSCRIPTEN__
    WGPULimits limits = {};
    WGPUStatus limitStatus = wgpuAdapterGetLimits(adapter, &limits);

    if (limitStatus == WGPUStatus_Success)
    {
        std::cout << "Adapter limits:" << std::endl;
        std::cout << " - maxTextureDimension1D: " << limits.maxTextureDimension1D << std::endl;
        std::cout << " - maxTextureDimension2D: " << limits.maxTextureDimension2D << std::endl;
        std::cout << " - maxTextureDimension3D: " << limits.maxTextureDimension3D << std::endl;
        std::cout << " - maxTextureArrayLayers: " << limits.maxTextureArrayLayers << std::endl;
    }
#endif

    WGPUSupportedFeatures features = {};
    wgpuAdapterGetFeatures(adapter, &features);

    std::cout << "Adapter features:" << std::endl;
    std::cout << std::hex;
    for (uint32_t i = 0; i < features.featureCount; ++i)
    {
        std::cout << " - 0x" << features.features[i] << std::endl;
    }
    std::cout << std::dec;

    WGPUAdapterInfo info = {};
    wgpuAdapterGetInfo(adapter, &info);

    std::cout << "Adapter properties:" << std::endl;
    std::cout << " - vendorID: " << info.vendorID << std::endl;
    std::cout << " - vendor: " << wgpuStringViewToStringView(info.vendor) << std::endl;
    std::cout << " - architecture: " << wgpuStringViewToStringView(info.architecture) << std::endl;
    std::cout << " - deviceID: " << info.deviceID << std::endl;
    std::cout << " - device: " << wgpuStringViewToStringView(info.device) << std::endl;
    std::cout << " - description: " << wgpuStringViewToStringView(info.description) << std::endl;
    std::cout << std::hex;
    std::cout << " - adapterType: 0x" << info.adapterType << std::endl;
    std::cout << " - backendType: 0x" << info.backendType << std::endl;
    std::cout << std::dec;
}

int main()
{
    WGPUInstanceDescriptor desc = {};
    desc.nextInChain = nullptr;
    WGPUInstance instance = wgpuCreateInstance(&desc);

    if (!instance)
    {
        std::cerr << "Could not initialize WebGPU!" << std::endl;
        return 1;
    }
    std::cout << "WGPU instance: " << instance << std::endl;

    std::cout << "Requesting adapter..." << std::endl;
    WGPURequestAdapterOptions adapterOptions = {};
    adapterOptions.nextInChain = nullptr;
    WGPUAdapter adapter = requestAdapterSync(instance, &adapterOptions);
    std::cout << "Got adapter: " << adapter << std::endl;

    wgpuInstanceRelease(instance);

    inspectAdapter(adapter);

    wgpuAdapterRelease(adapter);

    return 0;
}