// SPDX-License-Identifier: MIT
sl::AdapterInfo ai{};
ai.deviceLUID = (uint8_t *)&desc.AdapterLuid;
ai.deviceLUIDSizeInBytes = sizeof(LUID);
SL_PASS(slIsFeatureSupported(sl::kFeatureDLSS, ai));
void *entry = nullptr;
SL_PASS(slGetFeatureFunction(sl::kFeatureDLSS, "slDLSSSetOptions", entry));
auto setOptions = (PFun_slDLSSSetOptions *)entry;
sl::ViewportHandle viewport(0);
sl::DLSSOptions opt{};
opt.mode = sl::DLSSMode::eDLAA;
opt.outputWidth = W;
opt.outputHeight = H;
opt.colorBuffersHDR = sl::Boolean::eFalse;
opt.useAutoExposure = sl::Boolean::eTrue;
SL_PASS(setOptions(viewport, opt));
fprintf(out,
        "DLAA %ux%u, SDR, depth reversed, fixed camera, per-pixel current-to-previous sphere "
        "velocity\n",
        W, H);
fflush(out);
D3D12_RESOURCE_DESC tex = rd;
tex.Format = ds.Format;
tex.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
ID3D12Resource *color{}, *velocity{}, *resolved{};
ck(d->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &tex, D3D12_RESOURCE_STATE_RENDER_TARGET,
                              nullptr, IID_PPV_ARGS(&color)));
tex.Format = DXGI_FORMAT_R16G16_FLOAT;
ck(d->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &tex, D3D12_RESOURCE_STATE_RENDER_TARGET,
                              nullptr, IID_PPV_ARGS(&velocity)));
tex.Format = ds.Format;
tex.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
ck(d->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &tex,
                              D3D12_RESOURCE_STATE_UNORDERED_ACCESS, nullptr,
                              IID_PPV_ARGS(&resolved)));
hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
hd.NumDescriptors = 2;
ID3D12DescriptorHeap *srHeap{};
ck(d->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&srHeap)));
auto srView = srHeap->GetCPUDescriptorHandleForHeapStart();
auto mvView = srView;
mvView.ptr += d->GetDescriptorHandleIncrementSize(hd.Type);
d->CreateRenderTargetView(color, nullptr, srView);
d->CreateRenderTargetView(velocity, nullptr, mvView);
auto transition = [&](ID3D12Resource *tex, D3D12_RESOURCE_STATES before,
                      D3D12_RESOURCE_STATES after) {
    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Transition.pResource = tex;
    barrier.Transition.StateBefore = before;
    barrier.Transition.StateAfter = after;
    list->ResourceBarrier(1, &barrier);
};
auto nativeSR = [&](UINT i, UINT frame) {
    float zero[4] = {0, 0, 0, 0};
    list->ClearRenderTargetView(mvView, zero, 0, nullptr);
    list->ClearRenderTargetView(srView, zero, 0, nullptr);
    auto back = views[i];
    views[i] = srView;
    float prev = simTime;
    if (checking)
        animate = (frame > 120 && frame <= 510);
    if (animate)
        simTime += 1.f / 30;
    render(i, simTime, prev, mvView);
    views[i] = back;
    list->OMSetRenderTargets(0, nullptr, FALSE, nullptr);
    constexpr auto srv = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                   uav = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    transition(depth, D3D12_RESOURCE_STATE_DEPTH_WRITE, srv);
    transition(color, D3D12_RESOURCE_STATE_RENDER_TARGET, srv);
    transition(velocity, D3D12_RESOURCE_STATE_RENDER_TARGET, srv);
    sl::FrameToken *ft = nullptr;
    SL_PASS(slGetNewFrameToken(ft, &frame));
    sl::Constants c{};
    const auto yes = sl::Boolean::eTrue, no = sl::Boolean::eFalse;
    sl::float4x4 ident{};
    ident[0] = {1, 0, 0, 0};
    ident[1] = {0, 1, 0, 0};
    ident[2] = {0, 0, 1, 0};
    ident[3] = {0, 0, 0, 1};
    c.cameraAspectRatio = float(W) / H;
    c.cameraFOV = 2 * atanf(1.f / 1.7f);
    c.cameraNear = .5f;
    c.cameraFar = 100000.f;
    float sx = 1.7f / c.cameraAspectRatio;
    c.cameraViewToClip[0] = {sx, 0, 0, 0};
    c.cameraViewToClip[1] = {0, 1.7f, 0, 0};
    c.cameraViewToClip[2] = {0, 0, 0, 1};
    c.cameraViewToClip[3] = {0, 0, .5f, 0};
    c.clipToCameraView[0] = {1 / sx, 0, 0, 0};
    c.clipToCameraView[1] = {0, 1 / 1.7f, 0, 0};
    c.clipToCameraView[2] = {0, 0, 0, 2};
    c.clipToCameraView[3] = {0, 0, 1, 0};
    c.clipToLensClip = c.clipToPrevClip = c.prevClipToClip = ident;
    c.jitterOffset = {0, 0};
    c.mvecScale = {1.f / W, 1.f / H};
    c.cameraPinholeOffset = {0, 0};
    c.cameraPos = {0, 0, 0};
    c.cameraUp = {0, 1, 0};
    c.cameraRight = {1, 0, 0};
    c.cameraFwd = {0, 0, 1};
    c.depthInverted = yes;
    c.cameraMotionIncluded = yes;
    c.motionVectors3D = no;
    c.reset = frame == 1 ? yes : no;
    SL_PASS(slSetConstants(c, *ft, viewport));
    auto type = sl::ResourceType::eTex2d;
    sl::Resource sc(type, color, srv), sd(type, depth, srv), sv(type, velocity, srv),
        sr(type, resolved, uav);
    sl::Extent extent{0, 0, W, H};
    sl::ResourceTag tags[] = {
        {&sc, sl::kBufferTypeScalingInputColor, sl::eValidUntilPresent, &extent},
        {&sd, sl::kBufferTypeDepth, sl::eValidUntilPresent, &extent},
        {&sv, sl::kBufferTypeMotionVectors, sl::eValidUntilPresent, &extent},
        {&sr, sl::kBufferTypeScalingOutputColor, sl::eValidUntilPresent, &extent}};
    SL_PASS(slSetTagForFrame(*ft, viewport, tags, 4, list));
    const sl::BaseStructure *inputs[] = {&viewport};
    SL_PASS(slEvaluateFeature(sl::kFeatureDLSS, *ft, inputs, 1, list));
    if (frame == 1 || frame % 300 == 0) {
        fprintf(out, "slEvaluateFeature(DLSS) success frame=%u\n", frame);
        fflush(out);
    }
    transition(color, srv, D3D12_RESOURCE_STATE_RENDER_TARGET);
    transition(velocity, srv, D3D12_RESOURCE_STATE_RENDER_TARGET);
    transition(depth, srv, D3D12_RESOURCE_STATE_DEPTH_WRITE);
    transition(resolved, uav, D3D12_RESOURCE_STATE_COPY_SOURCE);
    transition(buffers[i], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_DEST);
    list->CopyResource(buffers[i], resolved);
    transition(buffers[i], D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_RENDER_TARGET);
    transition(resolved, D3D12_RESOURCE_STATE_COPY_SOURCE, uav);
};
auto freeSR = [&]() {
    fprintf(out, "slFreeResources %d\n", int(slFreeResources(sl::kFeatureDLSS, viewport)));
    fprintf(out, "slShutdown %d\n", int(slShutdown()));
    fflush(out);
    srHeap->Release();
    color->Release();
    velocity->Release();
    resolved->Release();
};
