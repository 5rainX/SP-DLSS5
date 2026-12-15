// SPDX-License-Identifier: MIT
auto slModule = LoadLibraryW((std::wstring(path) + L"\\sl.interposer.dll").c_str());
if (!slModule) {
    fprintf(out, "interposer load failed %lu\n", GetLastError());
    return 21;
}
R2_SL(slInit);
R2_SL(slShutdown);
R2_SL(slSetD3DDevice);
R2_SL(slGetFeatureFunction);
R2_SL(slSetTagForFrame);
R2_SL(slGetNewFrameToken);
R2_SL(slSetConstants);
R2_SL(slEvaluateFeature);
R2_SL(slFreeResources);
R2_SL(slIsFeatureSupported);
const wchar_t *pluginPath[] = {path};
sl::Feature features[] = {sl::kFeatureDLSS};
sl::Preferences pref{};
pref.pathsToPlugins = pluginPath;
pref.numPathsToPlugins = 1;
pref.pathToLogsAndData = path;
pref.featuresToLoad = features;
pref.numFeaturesToLoad = 1;
pref.flags = sl::PreferenceFlags::eUseManualHooking |
             sl::PreferenceFlags::eUseFrameBasedResourceTagging |
             sl::PreferenceFlags::eDisableCLStateTracking;
pref.engine = sl::EngineType::eCustom;
pref.engineVersion = "1.0.0";
pref.projectId = "58c0408b-24ec-43f8-994b-c3b9cccef7c4";
pref.logMessageCallback = slSink;
pref.logLevel = sl::LogLevel::eDefault;
pref.renderAPI = sl::RenderAPI::eD3D12;
SL_PASS(slInit(pref, sl::kSDKVersion));
fprintf(out, "SL init OK, requested DLSS SR only\n");
fflush(out);
