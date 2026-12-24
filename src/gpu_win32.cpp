#include "aacheck.hpp"

#include <windows.h>

#include <d3d9.h>
#include <d3d11.h>
#include <dxgi.h>

#include <stdexcept>

namespace aacheck {
namespace {

std::wstring widen(const char* text) {
    if (text == nullptr || *text == '\0') return {};
    const int length = MultiByteToWideChar(CP_ACP, 0, text, -1, nullptr, 0);
    if (length <= 0) return {};
    std::wstring result(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_ACP, 0, text, -1, result.data(), length);
    result.pop_back();
    return result;
}

void query_dxgi_name(GpuCaps& caps) {
    IDXGIFactory1* factory = nullptr;
    const HRESULT factory_result = CreateDXGIFactory1(
        IID_IDXGIFactory1, reinterpret_cast<void**>(&factory));
    if (FAILED(factory_result)) return;
    IDXGIAdapter1* adapter = nullptr;
    if (SUCCEEDED(factory->EnumAdapters1(0, &adapter))) {
        DXGI_ADAPTER_DESC1 description{};
        if (SUCCEEDED(adapter->GetDesc1(&description))) {
            caps.adapter_name = description.Description;
        }
        adapter->Release();
    }
    factory->Release();
}

void query_d3d9_msaa(IDirect3D9* d3d, GpuCaps& caps) {
    const D3DMULTISAMPLE_TYPE types[] = {
        D3DMULTISAMPLE_2_SAMPLES,
        D3DMULTISAMPLE_4_SAMPLES,
        D3DMULTISAMPLE_8_SAMPLES,
        D3DMULTISAMPLE_16_SAMPLES,
    };
    for (const auto type : types) {
        DWORD quality_levels = 0;
        const HRESULT result = d3d->CheckDeviceMultiSampleType(
            D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, TRUE, type, &quality_levels);
        if (result == D3D_OK && quality_levels > 0) {
            caps.direct3d9_msaa_samples.push_back(static_cast<unsigned>(type));
        }
    }
}

void query_d3d9(GpuCaps& caps) {
    IDirect3D9* d3d = Direct3DCreate9(D3D_SDK_VERSION);
    if (d3d == nullptr) return;
    caps.direct3d9_available = true;
    D3DADAPTER_IDENTIFIER9 identifier{};
    if (caps.adapter_name.empty() &&
        SUCCEEDED(d3d->GetAdapterIdentifier(D3DADAPTER_DEFAULT, 0, &identifier))) {
        caps.adapter_name = widen(identifier.Description);
    }
    D3DCAPS9 device_caps{};
    if (SUCCEEDED(d3d->GetDeviceCaps(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, &device_caps))) {
        caps.shader_model_3_or_later =
            device_caps.PixelShaderVersion >= D3DPS_VERSION(3, 0);
    }
    query_d3d9_msaa(d3d, caps);
    d3d->Release();
}

void query_d3d11_msaa(ID3D11Device* device, GpuCaps& caps) {
    const UINT samples[] = {2, 4, 8, 16};
    for (const UINT sample : samples) {
        UINT quality_levels = 0;
        const HRESULT result = device->CheckMultisampleQualityLevels(
            DXGI_FORMAT_R8G8B8A8_UNORM, sample, &quality_levels);
        if (SUCCEEDED(result) && quality_levels > 0) {
            caps.direct3d11_msaa_samples.push_back(sample);
        }
    }
}

void query_d3d11(GpuCaps& caps) {
    const D3D_FEATURE_LEVEL levels[] = {
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_1,
        D3D_FEATURE_LEVEL_10_0,
        D3D_FEATURE_LEVEL_9_3,
        D3D_FEATURE_LEVEL_9_2,
        D3D_FEATURE_LEVEL_9_1,
    };
    D3D_FEATURE_LEVEL selected = D3D_FEATURE_LEVEL_9_1;
    ID3D11Device* device = nullptr;
    const HRESULT result = D3D11CreateDevice(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels,
        static_cast<UINT>(std::size(levels)), D3D11_SDK_VERSION,
        &device, &selected, nullptr);
    if (FAILED(result)) return;
    caps.direct3d11_available = true;
    if (selected >= D3D_FEATURE_LEVEL_9_3) caps.shader_model_3_or_later = true;
    query_d3d11_msaa(device, caps);
    device->Release();
}

}

GpuCaps query_gpu_caps() {
    GpuCaps caps;
    query_dxgi_name(caps);
    query_d3d9(caps);
    query_d3d11(caps);
    if (caps.adapter_name.empty() && !caps.direct3d9_available && !caps.direct3d11_available) {
        throw std::runtime_error(
            "No DXGI adapter, Direct3D 9 device, or Direct3D 11 device could be queried");
    }
    return caps;
}

}
