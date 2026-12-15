// SPDX-License-Identifier: MIT
// Ray-sphere intersection. Write reversed perspective depth to D32.
const char *shader =
#include "scene.generated.h"
    ;
auto compile = [&](const char *entry, const char *type) {
    ID3DBlob *code = nullptr, *err = nullptr;
    auto hr = D3DCompile(shader, strlen(shader), nullptr, nullptr, nullptr, entry, type, 0, 0,
                         &code, &err);
    if (err) {
        fprintf(out, "%s\n", (char *)err->GetBufferPointer());
        err->Release();
    }
    ck(hr);
    return code;
};
auto vs = compile("vs", "vs_5_0");
auto ps = compile("ps", "ps_5_0");
D3D12_ROOT_PARAMETER par{};
par.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
par.Constants.Num32BitValues = 2;
D3D12_ROOT_SIGNATURE_DESC rs{};
rs.NumParameters = 1;
rs.pParameters = &par;
ID3DBlob *serial{};
ck(D3D12SerializeRootSignature(&rs, D3D_ROOT_SIGNATURE_VERSION_1, &serial, nullptr));
ID3D12RootSignature *root{};
ck(d->CreateRootSignature(0, serial->GetBufferPointer(), serial->GetBufferSize(),
                          IID_PPV_ARGS(&root)));
D3D12_GRAPHICS_PIPELINE_STATE_DESC pd{};
pd.pRootSignature = root;
pd.VS = {vs->GetBufferPointer(), vs->GetBufferSize()};
pd.PS = {ps->GetBufferPointer(), ps->GetBufferSize()};
pd.SampleMask = UINT_MAX;
pd.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
pd.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
pd.RasterizerState.DepthClipEnable = TRUE;
pd.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
pd.DepthStencilState.DepthEnable = TRUE;
pd.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
pd.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_GREATER;
pd.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
pd.NumRenderTargets = 2;
pd.RTVFormats[1] = DXGI_FORMAT_R16G16_FLOAT;
pd.RTVFormats[0] = ds.Format;
pd.DSVFormat = DXGI_FORMAT_D32_FLOAT;
pd.SampleDesc.Count = 1;
ID3D12PipelineState *pso{};
ck(d->CreateGraphicsPipelineState(&pd, IID_PPV_ARGS(&pso)));
D3D12_RESOURCE_DESC rd{};
rd.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
rd.Width = ds.Width;
rd.Height = ds.Height;
rd.DepthOrArraySize = 1;
rd.MipLevels = 1;
rd.Format = DXGI_FORMAT_R32_TYPELESS;
rd.SampleDesc.Count = 1;
rd.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
D3D12_HEAP_PROPERTIES hp{};
hp.Type = D3D12_HEAP_TYPE_DEFAULT;
D3D12_CLEAR_VALUE clear{};
clear.Format = pd.DSVFormat;
ID3D12Resource *depth{};
ck(d->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_DEPTH_WRITE,
                              &clear, IID_PPV_ARGS(&depth)));
ID3D12DescriptorHeap *dh{};
hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
hd.NumDescriptors = 1;
ck(d->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&dh)));
auto handle = dh->GetCPUDescriptorHandleForHeapStart();
D3D12_DEPTH_STENCIL_VIEW_DESC dd{};
dd.Format = pd.DSVFormat;
dd.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
d->CreateDepthStencilView(depth, &dd, handle);
auto render = [&](int i, float time, float prev, D3D12_CPU_DESCRIPTOR_HANDLE mv) {
    D3D12_VIEWPORT vp{0, 0, 1280, 720, 0, 1};
    D3D12_RECT rect{0, 0, 1280, 720};
    list->RSSetViewports(1, &vp);
    list->RSSetScissorRects(1, &rect);
    list->SetGraphicsRootSignature(root);
    list->SetPipelineState(pso);
    list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    const float times[] = {time, prev};
    list->SetGraphicsRoot32BitConstants(0, 2, times, 0);
    D3D12_CPU_DESCRIPTOR_HANDLE targets[] = {views[i], mv};
    list->OMSetRenderTargets(2, targets, FALSE, &handle);
    list->ClearDepthStencilView(handle, D3D12_CLEAR_FLAG_DEPTH, 0, 0, 0, nullptr);
    for (int k = 0; k < 32; k++) {
        D3D12_RECT strip{k * 40, 0, k * 40 + 40, 720};
        list->RSSetScissorRects(1, &strip);
        list->DrawInstanced(384, 1, 0, 0);
    }
};
