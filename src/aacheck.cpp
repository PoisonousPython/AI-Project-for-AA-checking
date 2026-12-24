#include "aacheck.hpp"

#include <algorithm>
#include <cwctype>
#include <optional>

namespace aacheck {
namespace {

std::wstring module_name(const std::wstring& path) {
    const auto separator = path.find_last_of(L"/\\");
    auto name = separator == std::wstring::npos ? path : path.substr(separator + 1);
    std::transform(name.begin(), name.end(), name.begin(), [](wchar_t value) {
        return static_cast<wchar_t>(std::towlower(value));
    });
    return name;
}

std::optional<GraphicsApi> api_for_module(const std::wstring& module) {
    const auto name = module_name(module);
    if (name == L"d3d9.dll") return GraphicsApi::directx9;
    if (name == L"d3d10.dll" || name == L"d3d10_1.dll" || name == L"d3d11.dll") {
        return GraphicsApi::directx10_11;
    }
    if (name == L"d3d12.dll") return GraphicsApi::directx12;
    if (name == L"vulkan-1.dll") return GraphicsApi::vulkan;
    if (name == L"opengl32.dll") return GraphicsApi::opengl;
    return std::nullopt;
}

AaAvailability combine(AaAvailability left, AaAvailability right) {
    if (left == AaAvailability::potentially_addable ||
        right == AaAvailability::potentially_addable) {
        return AaAvailability::potentially_addable;
    }
    if (left == AaAvailability::game_or_driver_only ||
        right == AaAvailability::game_or_driver_only) {
        return AaAvailability::game_or_driver_only;
    }
    return AaAvailability::unknown;
}

AaAssessment assess_api(GraphicsApi api, const GpuCaps& gpu) {
    AaAssessment result{
        AaAvailability::game_or_driver_only,
        AaAvailability::potentially_addable,
        AaAvailability::potentially_addable,
        AaAvailability::potentially_addable,
    };
    if (api == GraphicsApi::directx9) {
        result.ssaa = AaAvailability::unknown;
        if (!gpu.shader_model_3_or_later) {
            result.smaa = AaAvailability::unknown;
            result.mlaa = AaAvailability::unknown;
        }
    }
    return result;
}

}

std::vector<GraphicsApi> detect_graphics_apis(const std::vector<std::wstring>& modules) {
    const GraphicsApi candidates[] = {
        GraphicsApi::directx9,
        GraphicsApi::directx10_11,
        GraphicsApi::directx12,
        GraphicsApi::vulkan,
        GraphicsApi::opengl,
    };
    std::vector<GraphicsApi> result;
    for (const auto candidate : candidates) {
        for (const auto& module : modules) {
            const auto detected = api_for_module(module);
            if (detected && *detected == candidate) {
                result.push_back(candidate);
                break;
            }
        }
    }
    return result;
}

AaAssessment assess(const std::vector<GraphicsApi>& apis, const GpuCaps& gpu) {
    if (apis.empty()) return {};
    auto result = assess_api(apis.front(), gpu);
    for (std::size_t index = 1; index < apis.size(); ++index) {
        const auto next = assess_api(apis[index], gpu);
        result.msaa = combine(result.msaa, next.msaa);
        result.smaa = combine(result.smaa, next.smaa);
        result.ssaa = combine(result.ssaa, next.ssaa);
        result.mlaa = combine(result.mlaa, next.mlaa);
    }
    return result;
}

const wchar_t* to_string(GraphicsApi api) {
    switch (api) {
        case GraphicsApi::directx9: return L"DirectX 9";
        case GraphicsApi::directx10_11: return L"DirectX 10/11";
        case GraphicsApi::directx12: return L"DirectX 12";
        case GraphicsApi::vulkan: return L"Vulkan";
        case GraphicsApi::opengl: return L"OpenGL";
    }
    return L"unknown";
}

const wchar_t* to_string(AaAvailability availability) {
    switch (availability) {
        case AaAvailability::potentially_addable: return L"potentially addable externally";
        case AaAvailability::game_or_driver_only: return L"game/driver feature only";
        case AaAvailability::unknown: return L"unknown";
    }
    return L"unknown";
}

}
