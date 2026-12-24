#include "aacheck.hpp"

#include <algorithm>
#include <cwctype>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

namespace {

struct Filter {
    std::wstring name;
    std::uint32_t pid = 0;
    bool help = false;
};

std::wstring lower(std::wstring value) {
    std::transform(value.begin(), value.end(), value.begin(), [](wchar_t character) {
        return static_cast<wchar_t>(std::towlower(character));
    });
    return value;
}

std::uint32_t parse_pid(const wchar_t* text) {
    std::size_t consumed = 0;
    const auto value = std::stoul(text, &consumed);
    if (text[consumed] != L'\0' || value == 0 ||
        value > std::numeric_limits<std::uint32_t>::max()) {
        throw std::invalid_argument("PID must be a positive 32-bit integer");
    }
    return static_cast<std::uint32_t>(value);
}

Filter parse_args(int argc, wchar_t** argv) {
    Filter filter;
    for (int index = 1; index < argc; ++index) {
        const std::wstring argument = argv[index];
        if (argument == L"--help" || argument == L"-h") {
            filter.help = true;
        } else if (argument == L"--pid" && index + 1 < argc) {
            filter.pid = parse_pid(argv[++index]);
        } else if (argument == L"--name" && index + 1 < argc) {
            filter.name = lower(argv[++index]);
        } else {
            throw std::invalid_argument("Usage: aacheck [--pid ID] [--name SUBSTRING]");
        }
    }
    return filter;
}

void print_usage() {
    std::wcout << L"Usage: aacheck [--pid ID] [--name SUBSTRING]\n"
               L"Checks running processes and local GPU capabilities; does not modify games.\n";
}

bool matches(const aacheck::ProcessInfo& process, const Filter& filter) {
    if (filter.pid != 0 && process.pid != filter.pid) return false;
    return filter.name.empty() ||
        lower(process.name).find(filter.name) != std::wstring::npos;
}

void print_sample_counts(
    const wchar_t* label, const std::vector<unsigned>& samples) {
    std::wcout << label << L": ";
    if (samples.empty()) {
        std::wcout << L"not reported";
    } else {
        for (std::size_t index = 0; index < samples.size(); ++index) {
            if (index != 0) std::wcout << L", ";
            std::wcout << samples[index] << L"x";
        }
    }
    std::wcout << L'\n';
}

void print_gpu(const aacheck::GpuCaps& gpu) {
    std::wcout << L"GPU: " << (gpu.adapter_name.empty() ? L"unknown" : gpu.adapter_name) << L'\n'
               << L"  Direct3D 9: " << (gpu.direct3d9_available ? L"available" : L"unavailable") << L'\n'
               << L"  Direct3D 11: " << (gpu.direct3d11_available ? L"available" : L"unavailable") << L'\n'
               << L"  Shader model 3+: " << (gpu.shader_model_3_or_later ? L"yes" : L"no") << L'\n';
    print_sample_counts(L"  Direct3D 9 MSAA samples", gpu.direct3d9_msaa_samples);
    print_sample_counts(L"  Direct3D 11 MSAA samples", gpu.direct3d11_msaa_samples);
}

void print_process(
    const aacheck::ProcessInfo& process,
    const std::vector<aacheck::GraphicsApi>& apis,
    const aacheck::AaAssessment& assessment) {
    std::wcout << L"\n" << process.name << L" (PID " << process.pid << L")\n  APIs: ";
    for (std::size_t index = 0; index < apis.size(); ++index) {
        if (index != 0) std::wcout << L", ";
        std::wcout << aacheck::to_string(apis[index]);
    }
    std::wcout << L"\n  MSAA: " << aacheck::to_string(assessment.msaa)
               << L"\n  SMAA: " << aacheck::to_string(assessment.smaa)
               << L"\n  SSAA: " << aacheck::to_string(assessment.ssaa)
               << L"\n  MLAA: " << aacheck::to_string(assessment.mlaa) << L'\n';
}

int run(const Filter& filter) {
    const auto gpu = aacheck::query_gpu_caps();
    print_gpu(gpu);
    const auto processes = aacheck::enumerate_processes();
    std::size_t matches_found = 0;
    for (const auto& process : processes) {
        if (!process.error.empty()) {
            std::wcerr << L"Warning: " << process.name << L": " << process.error << L'\n';
            continue;
        }
        const auto apis = aacheck::detect_graphics_apis(process.modules);
        if (apis.empty() || !matches(process, filter)) continue;
        print_process(process, apis, aacheck::assess(apis, gpu));
        ++matches_found;
    }
    if (matches_found == 0) {
        std::wcout << L"\nNo matching processes with a detectable graphics API.\n";
    }
    return 0;
}

}

int wmain(int argc, wchar_t** argv) {
    try {
        const auto filter = parse_args(argc, argv);
        if (filter.help) {
            print_usage();
            return 0;
        }
        return run(filter);
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
