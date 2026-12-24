#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace aacheck {

enum class GraphicsApi {
    directx9,
    directx10_11,
    directx12,
    vulkan,
    opengl,
};

enum class AaAvailability {
    potentially_addable,
    game_or_driver_only,
    unknown,
};

struct ProcessInfo {
    std::uint32_t pid = 0;
    std::wstring name;
    std::vector<std::wstring> modules;
    std::wstring error;
};

struct GpuCaps {
    std::wstring adapter_name;
    bool direct3d9_available = false;
    bool direct3d11_available = false;
    bool shader_model_3_or_later = false;
    std::vector<unsigned> direct3d9_msaa_samples;
    std::vector<unsigned> direct3d11_msaa_samples;
};

struct AaAssessment {
    AaAvailability msaa = AaAvailability::unknown;
    AaAvailability smaa = AaAvailability::unknown;
    AaAvailability ssaa = AaAvailability::unknown;
    AaAvailability mlaa = AaAvailability::unknown;
};

std::vector<GraphicsApi> detect_graphics_apis(const std::vector<std::wstring>& modules);
AaAssessment assess(const std::vector<GraphicsApi>& apis, const GpuCaps& gpu);
const wchar_t* to_string(GraphicsApi api);
const wchar_t* to_string(AaAvailability availability);

std::vector<ProcessInfo> enumerate_processes();
GpuCaps query_gpu_caps();

}
