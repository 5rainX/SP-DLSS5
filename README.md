# SP-DLSS5

这是玩家整理的独立 DirectX 12 图形测试工程，供《白银之城》项目组评估社区画质插件的兼容性与安全审查范围。项目未获游戏官方授权或背书。

**希望项目组对能够核实来源的画质插件逐个版本进行安全测试。** 若某个构建通过审核并获准使用，希望官方将该构建及明确批准的依赖组合加入反作弊白名单，公布适用客户端版本、使用条件及更新后的复审方式。

## 审查入口

| 材料 | 可以核查的内容 |
| --- | --- |
| [独立场景](src/main.cpp) 和 [HLSL](src/scene.hlsl) | 宿主创建自己的窗口、交换链、球体和地面，不读取游戏资产或其他进程。 |
| [初始化](src/native-init.inc) 和 [逐帧调用](src/native-frame.inc) | 宿主只向 Streamline 请求 DLSS 超分辨率功能，预览使用 DLAA 模式。可检查颜色、反向深度、运动向量与输出资源的传递。 |
| [测量数据与口径](data/README.md) | 独立实验的 600 对帧、两组稳定性窗口、静态像素差异直方图。 |
| [复算代码](tests/review.py) 和 [回归测试](tests/test_review.py) | 可在无显卡、无游戏、无第三方图形组件的环境中检查统计结果。 |
| [组件边界与核验结果](REVIEW.md) | 区分公开宿主、外部依赖、独立实验和国服启动观察。 |

仓库没有游戏客户端、安装脚本、第三方 DLL、NR 模型、账号信息或原始日志。**公开源码仅覆盖自有测试宿主及验证工具。** 安全评估仍需针对实际插件及其依赖单独进行。

## 复算数据

在项目根目录运行以下命令。只需 Python 3.9 或更高版本，使用标准库。

```sh
python -B tests/review.py
python -B -m unittest discover -s tests -v
```

## 构建独立预览

在 Windows x64 上使用 CMake 3.20+、Ninja、支持 C++20 的 MinGW-w64、D3D12 开发文件及 [Streamline v2.14.16 头文件](https://github.com/NVIDIA-RTX/Streamline/tree/v2.14.16/include)。下面假设 Streamline 与本项目位于同一个上级目录。

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DSTREAMLINE_INCLUDE_DIR="../Streamline/include"
cmake --build build
ctest --test-dir build --output-on-failure
```

上述操作编译独立宿主，离线编译顶点与像素着色器，并复算公开数据。CTest 不运行预览程序。其他平台可以直接运行 Python 测试，或为 CMake 指定 `-DBUILD_PREVIEW=OFF`。

预览程序默认创建 1280 × 720 的自有场景。空格键暂停或继续物体运动，窗口最多运行十分钟。实际渲染需要兼容的 NVIDIA 显卡和独立取得的可信 Streamline / DLSS SR 运行环境，程序从自身目录查找 `sl.interposer.dll`。请在专用测试目录使用，不要把本工程或依赖放进游戏目录。仅构建此仓库不会开启神经渲染。

## 许可

自有工程和测试代码采用 [MIT 许可](LICENSE)。第三方 SDK、插件和游戏内容受各自许可约束。
