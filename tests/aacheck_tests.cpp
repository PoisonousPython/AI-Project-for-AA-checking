#include "aacheck.hpp"

#include <iostream>
#include <string>
#include <vector>

namespace {

int failures = 0;

void expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

void test_directx9_detection() {
    const std::vector<std::wstring> modules{
        L"C:\\Games\\Old\\game.exe",
        L"C:\\Windows\\System32\\D3D9.DLL",
    };
    const std::vector<aacheck::GraphicsApi> expected{aacheck::GraphicsApi::directx9};
    expect(aacheck::detect_graphics_apis(modules) == expected, "detects DirectX 9 case-insensitively");
}

void test_multiple_api_detection() {
    const std::vector<std::wstring> modules{
        L"C:/Windows/System32/vulkan-1.dll",
        L"C:/Windows/System32/d3d9.dll",
        L"C:/Windows/System32/d3d12.dll",
    };
    const std::vector<aacheck::GraphicsApi> expected{
        aacheck::GraphicsApi::directx9,
        aacheck::GraphicsApi::directx12,
        aacheck::GraphicsApi::vulkan,
    };
    expect(aacheck::detect_graphics_apis(modules) == expected, "returns multiple APIs in stable order");
}

void test_unrelated_modules() {
    const std::vector<std::wstring> modules{L"kernel32.dll", L"game.exe"};
    expect(aacheck::detect_graphics_apis(modules).empty(), "ignores unrelated modules");
}

void test_empty_assessment() {
    const auto result = aacheck::assess({}, {});
    expect(result.msaa == aacheck::AaAvailability::unknown, "empty API list gives unknown MSAA");
    expect(result.smaa == aacheck::AaAvailability::unknown, "empty API list gives unknown SMAA");
    expect(result.ssaa == aacheck::AaAvailability::unknown, "empty API list gives unknown SSAA");
    expect(result.mlaa == aacheck::AaAvailability::unknown, "empty API list gives unknown MLAA");
}

void test_directx9_with_shader_model_3() {
    aacheck::GpuCaps gpu;
    gpu.shader_model_3_or_later = true;
    const auto result = aacheck::assess({aacheck::GraphicsApi::directx9}, gpu);
    expect(result.msaa == aacheck::AaAvailability::game_or_driver_only, "MSAA remains game/driver controlled");
    expect(result.smaa == aacheck::AaAvailability::potentially_addable, "SMAA is potential with shader model 3");
    expect(result.ssaa == aacheck::AaAvailability::unknown, "DirectX 9 SSAA remains unknown");
    expect(result.mlaa == aacheck::AaAvailability::potentially_addable, "MLAA is potential with shader model 3");
}

void test_directx9_without_shader_model_3() {
    const auto result = aacheck::assess({aacheck::GraphicsApi::directx9}, {});
    expect(result.smaa == aacheck::AaAvailability::unknown, "SMAA is unknown below shader model 3");
    expect(result.mlaa == aacheck::AaAvailability::unknown, "MLAA is unknown below shader model 3");
}

void test_modern_api_assessment() {
    const auto result = aacheck::assess({aacheck::GraphicsApi::directx12}, {});
    expect(result.msaa == aacheck::AaAvailability::game_or_driver_only, "modern MSAA remains game/driver controlled");
    expect(result.smaa == aacheck::AaAvailability::potentially_addable, "modern SMAA is potential");
    expect(result.ssaa == aacheck::AaAvailability::potentially_addable, "modern SSAA is potential");
    expect(result.mlaa == aacheck::AaAvailability::potentially_addable, "modern MLAA is potential");
}

void test_multiple_api_assessment() {
    aacheck::GpuCaps gpu;
    const auto result = aacheck::assess(
        {aacheck::GraphicsApi::directx9, aacheck::GraphicsApi::vulkan}, gpu);
    expect(result.smaa == aacheck::AaAvailability::potentially_addable, "one capable API makes SMAA potential");
    expect(result.ssaa == aacheck::AaAvailability::potentially_addable, "one capable API makes SSAA potential");
}

void test_strings() {
    expect(std::wstring(aacheck::to_string(aacheck::GraphicsApi::vulkan)) == L"Vulkan",
        "API names are readable");
    expect(std::wstring(aacheck::to_string(aacheck::AaAvailability::unknown)) == L"unknown",
        "availability names are readable");
}

}

int main() {
    test_directx9_detection();
    test_multiple_api_detection();
    test_unrelated_modules();
    test_empty_assessment();
    test_directx9_with_shader_model_3();
    test_directx9_without_shader_model_3();
    test_modern_api_assessment();
    test_multiple_api_assessment();
    test_strings();
    if (failures == 0) std::cout << "All tests passed\n";
    return failures == 0 ? 0 : 1;
}
