/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author TsukiNi

File Name:
##  @file gpu.cpp

File Description:
##  Video memory told by DXGI, whatever the maker of the card
\**************************************************************/

#include "xsynapse/platform/gpu.hpp"
#include <dxgi1_4.h>
#include <algorithm>

// MiB a program may still take on this card, never more than its own memory, 0: not told
static std::uint64_t free_on(IDXGIAdapter1* adapter)
{
    DXGI_QUERY_VIDEO_MEMORY_INFO info = {};
    DXGI_ADAPTER_DESC1 card = {};
    IDXGIAdapter3* budgeted = nullptr;

    if (FAILED(adapter->GetDesc1(&card)) || FAILED(adapter->QueryInterface(IID_PPV_ARGS(&budgeted)))) return 0;
    const HRESULT result = budgeted->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info);
    budgeted->Release();
    if (FAILED(result) || info.Budget <= info.CurrentUsage) return 0;
    // A card inside the processor owns little memory of its own: the shared one does not count
    return std::min<std::uint64_t>(info.Budget - info.CurrentUsage, card.DedicatedVideoMemory) / (1024 * 1024);
}

std::uint64_t xsynapse::platform::card_free_memory(void)
{
    IDXGIFactory1* factory = nullptr;
    IDXGIAdapter1* adapter = nullptr;
    std::uint64_t most = 0;

    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) return 0;
    for (UINT i = 0; factory->EnumAdapters1(i, &adapter) == S_OK; ++i) {
        most = std::max(most, free_on(adapter));
        adapter->Release();
    }
    factory->Release();
    return most;
}
