// SPDX-License-Identifier: MIT
// A local D3D12 swap chain for ReShade UI and plug-in loading tests.
// No game assets, user data, network or in-game integration.
#define NOMINMAX
#include <windows.h>
#include <dxgi1_4.h>
#include <d3d12.h>
#include <cmath>
#include <d3dcompiler.h>
#include <cstdio>
#include <cwchar>
#include <utility>
#include <stdexcept>
static FILE *out;
static bool animate = false;
static bool checking = false;
#include "native-api.inc"

void ck(HRESULT h) {
    if (FAILED(h)) {
        fprintf(out, "error %08lx\n", h);
        throw std::runtime_error("D3D12");
    }
}
LRESULT CALLBACK windowProc(HWND w, UINT m, WPARAM p, LPARAM q) {
    if (m == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    if (m == WM_KEYDOWN && p == VK_SPACE && !(q & (1L << 30)))
        animate = !animate;
    return DefWindowProcW(w, m, p, q);
}
int WINAPI WinMain(HINSTANCE h, HINSTANCE, LPSTR arg, int) try {
    checking = arg && strcmp(arg, "--check") == 0;
    wchar_t path[MAX_PATH]{};
    DWORD count = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (!count || count >= MAX_PATH)
        return 10;
    auto slash = wcsrchr(path, L'\\');
    if (!slash)
        return 10;
    *slash = 0;
    if (!SetCurrentDirectoryW(path))
        return 10;
    out = fopen("R2-run.log", "a");
    if (!out)
        return 1;
    SetProcessDPIAware();
    WNDCLASSW wc{};
    wc.lpfnWndProc = windowProc;
    wc.hInstance = h;
    wc.lpszClassName = L"SP_Local_DX12_Test";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wc);
    HWND w = CreateWindowW(wc.lpszClassName,
                           L"SP-DLSS5   /   Standalone DX12   /   Space: motion   /   10 min",
                           WS_OVERLAPPEDWINDOW, 100, 100, 1296, 759, nullptr, nullptr, h, nullptr);
    ShowWindow(w, checking ? SW_HIDE : SW_SHOW);
#include "native-init.inc"
    IDXGIFactory4 *f{};
    ck(CreateDXGIFactory1(IID_PPV_ARGS(&f)));
    IDXGIAdapter1 *a{};
    DXGI_ADAPTER_DESC1 desc{};
    for (UINT i = 0; f->EnumAdapters1(i, &a) == S_OK; i++) {
        a->GetDesc1(&desc);
        if (desc.VendorId == 0x10de)
            break;
        a->Release();
        a = nullptr;
    }
    if (!a) {
        fprintf(out, "NVIDIA adapter unavailable.\n");
        return 2;
    }
    ID3D12Device *d{};
    ck(D3D12CreateDevice(a, D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&d)));
    ID3D12CommandQueue *queue{};
    R2_SL(slUpgradeInterface);
    SL_PASS(slSetD3DDevice(d));
    D3D12_COMMAND_QUEUE_DESC cq{};
    ck(d->CreateCommandQueue(&cq, IID_PPV_ARGS(&queue)));
    DXGI_SWAP_CHAIN_DESC1 ds{};
    ds.Width = 1280;
    ds.Height = 720;
    ds.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    ds.SampleDesc.Count = 1;
    ds.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    ds.BufferCount = 2;
    ds.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    IDXGISwapChain1 *s1{};
    ck(f->CreateSwapChainForHwnd(queue, w, &ds, nullptr, nullptr, &s1));
    auto originalChain = s1;
    SL_PASS(slUpgradeInterface((void **)&s1));
    if (s1 != originalChain)
        originalChain->Release();
    fprintf(out, "SL upgraded swap chain\n");
    fflush(out);
    IDXGISwapChain3 *s{};
    ck(s1->QueryInterface(IID_PPV_ARGS(&s)));
    D3D12_DESCRIPTOR_HEAP_DESC hd{};
    hd.NumDescriptors = 2;
    hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    ID3D12DescriptorHeap *heap{};
    ck(d->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&heap)));
    ID3D12Resource *buffers[2]{};
    D3D12_CPU_DESCRIPTOR_HANDLE views[2]{};
    for (int i = 0; i < 2; i++) {
        ck(s->GetBuffer(i, IID_PPV_ARGS(&buffers[i])));
        views[i] = heap->GetCPUDescriptorHandleForHeapStart();
        views[i].ptr += i * d->GetDescriptorHandleIncrementSize(hd.Type);
        d->CreateRenderTargetView(buffers[i], nullptr, views[i]);
    }
    ID3D12CommandAllocator *alloc{};
    ck(d->CreateCommandAllocator(cq.Type, IID_PPV_ARGS(&alloc)));
    ID3D12GraphicsCommandList *list{};
    ck(d->CreateCommandList(0, cq.Type, alloc, nullptr, IID_PPV_ARGS(&list)));
    ck(list->Close());
    ID3D12Fence *fence{};
    ck(d->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)));
    HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!event)
        return 11;
    fprintf(out, "GPU %ls D3D12 swapchain OK\n", desc.Description);
    fflush(out);

#include "depth.inc"
    const UINT W = ds.Width, H = ds.Height;
    float simTime = 2.25f;
#include "native-frame.inc"
    UINT64 seq = 0;
    auto start = GetTickCount64();
    bool quit = false;
    while (!quit && GetTickCount64() - start < (checking ? 72000 : 600000)) {
        MSG m{};
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
            if (m.message == WM_QUIT)
                quit = true;
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        if (quit || GetFileAttributesA("stop.test") != INVALID_FILE_ATTRIBUTES)
            break;
        auto i = s->GetCurrentBackBufferIndex();
        ck(alloc->Reset());
        ck(list->Reset(alloc, nullptr));
        D3D12_RESOURCE_BARRIER b{};
        b.Transition.pResource = buffers[i];
        b.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
        b.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
        list->ResourceBarrier(1, &b);
        float bg[] = {0.042f, 0.084f, 0.127f, 1.f};
        list->ClearRenderTargetView(views[i], bg, 0, nullptr);
        nativeSR(i, UINT(seq + 1));
        std::swap(b.Transition.StateBefore, b.Transition.StateAfter);
        list->ResourceBarrier(1, &b);
        ck(list->Close());
        ID3D12CommandList *cls[] = {list};
        queue->ExecuteCommandLists(1, cls);
        ck(s->Present(1, 0));
        ck(queue->Signal(fence, ++seq));
        ck(fence->SetEventOnCompletion(seq, event));
        if (WaitForSingleObject(event, 4000) != WAIT_OBJECT_0)
            return 4;
        if (seq == 1 || seq % 600 == 0) {
            fprintf(out, "Present OK frame=%llu\n", seq);
            fflush(out);
        }
        Sleep(60);
    }
    fprintf(out, "Exit frames=%llu\n", seq);
    CloseHandle(event);
    depth->Release();
    dh->Release();
    root->Release();
    pso->Release();
    serial->Release();
    vs->Release();
    ps->Release();
    fence->Release();
    list->Release();
    alloc->Release();
    for (auto b : buffers)
        b->Release();
    heap->Release();
    s->Release();
    s1->Release();
    freeSR();
    fclose(out);
    out = nullptr;
    queue->Release();
    d->Release();
    a->Release();
    f->Release();
    return 0;
} catch (...) {
    return 3;
}
