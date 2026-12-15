// SPDX-License-Identifier: MIT
// Compile the generated HLSL using the same entry points as the standalone scene.
// No GPU, plug-in or Streamline runtime is used in this test.
#include <windows.h>
#include <d3dcompiler.h>
#include <cstdio>

static const char shader[] =
#include "scene.generated.h"
;

static bool check(const char *entry, const char *target) {
    ID3DBlob *code = nullptr, *message = nullptr;
    const auto hr = D3DCompile(shader, sizeof(shader) - 1, "scene.hlsl", nullptr,
                               nullptr, entry, target, 0, 0, &code, &message);
    if (message) {
        std::fwrite(message->GetBufferPointer(), 1, message->GetBufferSize(), stderr);
        message->Release();
    }
    const bool ok = SUCCEEDED(hr) && code && code->GetBufferSize() != 0;
    if (code) code->Release();
    return ok;
}

int main() {
    const bool vertex = check("vs", "vs_5_0");
    const bool pixel = check("ps", "ps_5_0");
    return vertex && pixel ? 0 : 1;
}
