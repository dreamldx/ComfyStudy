# ComfyStudy · 支线 platform-01：Linux 阶段 0

这是支线分支 `quest/platform-01-linux-foundation`。它不合并回 `main`，不发 Release。
起点是主线 tag `chapter-0.7-modules`；每一章对应一个或几个提交，提交信息以 `chapter-platform-1.N-` 开头，
每一章最后一个提交有一个 tag，名字就是提交信息开头的那段（比如 `chapter-platform-1.3-cmake-linux`）；
用 `git log --grep="^chapter-platform-1.1"` 可以找到本章的提交。
本分支在 Debian sid（x86_64、glibc、NVIDIA 显卡）上实现和验证。

完整的教程在 <https://dreamldx.github.io/ComfyStudy/>，这一条支线的说明在
[支线 platform-01：Linux 阶段 0](https://dreamldx.github.io/ComfyStudy/contrib/quest-platform-01-linux-foundation/)。
下面按章节列出这个分支上已经实现了什么、为什么这样做，以及每一章详细讲解的链接。

## 构建与运行

现在可以在 Linux 上构建、运行和测试整个项目。在仓库根目录：

```bash
scripts/check-env.sh                 # 检查工具链和 vcpkg，并做两次小的试编译
scripts/check-env.sh --no-smoke      # 只检查工具，不试编译
scripts/check-env.sh --gpu           # 另外检查 GPU（nvidia-smi 和 tools/gpu-probe）
bash tests/scripts/test-check-env.sh # 这个脚本自己的测试

# 第一次：按 check-env.sh 最后一行的提示装好 vcpkg，然后（VCPKG_ROOT 要先设好）
export VCPKG_ROOT=$HOME/vcpkg
$VCPKG_ROOT/vcpkg install --triplet x64-linux-gcc   # 在 vcpkg_installed/ 里装出清单里的库

# 构建、测试、运行（预设叫 linux-debug、linux-release、linux-asan）
cmake --preset linux-debug
cmake --build --preset linux-debug
ctest --preset linux-debug
build/linux-debug/bin/comfystudy

# 在 AddressSanitizer 和 UndefinedBehaviorSanitizer 下构建和测试（多出 11 个“金丝雀”测试）
cmake --preset linux-asan
cmake --build --preset linux-asan
ctest --preset linux-asan
ctest --preset linux-asan -L canary   # 只跑金丝雀
```

## 本分支实现了什么

### platform-1.1 Linux 工具链与环境检查

- 提交：`chapter-platform-1.1-toolchain-check:`
- 目的：拿到一台 Linux 机器，用一条命令知道工具链是否齐全、版本是否对，对应主线里的 `scripts/check-env.ps1`。
- 说明：
  - `scripts/check-env.sh`：检查 `g++-16`、`gcc-16`（编译器按主版本固定，只认带版本号的名字，不看 `g++` 别名）、CMake ≥ 3.25、Ninja、
    pkg-config、git、ld；报告 glibc 版本；用固定的编译器编译并运行一个用到 concepts、`std::span` 和协程的 C++20 小程序，再带
    AddressSanitizer 和 UndefinedBehaviorSanitizer 编译运行一次。缺东西时列出名字，并打印一行 `apt install`
    建议（只打印，不执行），退出码为 1。输出格式与 `check-env.ps1` 一致。
  - `tests/scripts/test-check-env.sh`：11 个用例，用假命令目录冒充各种缺失和版本不对的情况，不碰真实系统。
- 文档：[platform-1.1 Linux 工具链与环境检查](https://dreamldx.github.io/ComfyStudy/contrib/quest-platform-01-linux-foundation/platform-1.1-toolchain-check/)

### platform-1.2 用 vcpkg 管理依赖

- 提交：`chapter-platform-1.2-vcpkg-deps:`
- 目的：第三方库的版本由主线的 `vcpkg.json` 和 `builtin-baseline` 决定，在 Linux 上也一样；并且这些库和项目本身用同一个固定的 GCC 构建。
- 说明：
  - `cmake/toolchains/linux-gcc.cmake`：把 C 和 C++ 编译器设成 `gcc-16`、`g++-16`。
  - `triplets/x64-linux-gcc.cmake`：`x64-linux`（静态库，系统的动态运行库），加上链式加载的工具链文件。vcpkg 不使用 `CC`、`CXX` 环境变量，链式工具链是让所有端口用同一个编译器的办法。
  - `vcpkg-configuration.json`：告诉 vcpkg 到 `triplets/` 里找自定义的三元组。
  - `scripts/check-env.sh`：新增 `curl`、`zip`、`unzip`、`tar`、`make`、`perl`（要能加载 `IPC::Cmd`，openssl 端口要用）和 `vcpkg`（通过 `VCPKG_ROOT` 找）的检查；缺 vcpkg 时打印克隆（检出清单基线）和自举的命令。
  - `tests/scripts/test-check-env.sh`：增加到 21 个用例，其中一个断言脚本和工具链文件里固定的 GCC 主版本相同。
  - 在 `x64-linux-gcc` 下装出的库：cli11 2.7.2、curl 8.23.0（用 OpenSSL）、fmt 12.2.1、glaze 9.1.0、gtest 1.18.0、openssl 3.6.5#2、spdlog 1.17.0#1、zlib 1.4，每个静态库的 `.comment` 段都是 `GCC: (Debian 16.2.0-5) 16.2.0`；两边都有的端口，版本与 Windows 完全一致。
- 文档：[platform-1.2 用 vcpkg 管理依赖](https://dreamldx.github.io/ComfyStudy/contrib/quest-platform-01-linux-foundation/platform-1.2-vcpkg-deps/)

### platform-1.3 Linux 的 CMake 平台文件与最小移植

- 提交：`chapter-platform-1.3-cmake-linux:`
- 目的：让整个项目在 Linux 上构建、运行、跑通测试，库和项目由同一个固定的 `g++-16` 编译。
- 说明：
  - `cmake/platform/linux.cmake`：只接受 GCC；`-Wall -Wextra -Werror`；缓存变量 `COMFYSTUDY_SANITIZE`（非空时给所有目标加 `-fsanitize=...` 的编译和链接选项）；用 `find_package` 找 vcpkg 装好的库；顶层要求的变量和函数（Linux 上没有额外的源码、库、目标和测试）。
  - `cmake/presets/linux.json`：`linux-debug`、`linux-release`、`linux-asan` 的配置、构建和测试预设；接入 vcpkg 工具链、三元组 `x64-linux-gcc`，并通过 `VCPKG_CHAINLOAD_TOOLCHAIN_FILE` 让项目本身也用 `cmake/toolchains/linux-gcc.cmake`；只在 Linux 主机上可用。`CMakePresets.json` 多包含这一个文件。
  - `src/core/config.cpp`：`core::config::Get` 用 `getenv`，`core::config::ExeDirectory` 读 `/proc/self/exe`，替换原来的两处 `#error`。
  - `tests/env_util.h`：可移植的 `SetEnv`（空值表示删除变量）；`test_config.cpp`、`test_options.cpp` 改用它，`test_config` 里对可执行文件名的期望按系统决定。
  - 结果：`linux-debug` 和 `linux-release` 构建没有警告，`ctest` 43 个测试全部通过；`linux-asan` 能构建并运行（也顺手跑过一次测试，43 个里 42 个通过，`gpu_probe` 失败，原因和修法在 platform-1.5）。Windows 一侧不受影响：`windows-debug` 预设构建没有警告，`ctest` 62 个通过。
- 文档：[platform-1.3 Linux 的 CMake 平台文件与最小移植](https://dreamldx.github.io/ComfyStudy/contrib/quest-platform-01-linux-foundation/platform-1.3-cmake-linux/)

### platform-1.4 测试与 Sanitizer

- 提交：`chapter-platform-1.4-tests-sanitizers:`
- 目的：`linux-asan` 下的测试全部通过，不等于 sanitizer 在工作。这一章用“金丝雀”证明它真的能抓到错误，并带上调用栈。
- 说明：
  - `tests/sanitizer_canaries.cpp`：一个小程序，参数选择一种错误，共 11 种：堆越界、释放后使用、栈越界、返回后使用栈变量、全局越界、重复释放、内存泄漏，以及有符号整数溢出、移位过大、除以零、空指针。错误值经过 `volatile` 和 `noinline` 函数，编译器看不出来，所以在 `-O0`、`-O2`、`-O3` 下都能通过 `-Wall -Wextra -Werror`。
  - `cmake/platform/linux.cmake`：缓存变量 `COMFYSTUDY_CANARIES`（开了 sanitizer 就默认打开）；在 `comfystudy_platform_tests()` 里为每种错误登记一个测试 `canary.<名字>`，带标签 `canary`，用 `PASS_REGULAR_EXPRESSION` 要求输出里有 sanitizer 的那句话，没有就失败。开 `address` 登记 7 个，开 `undefined` 登记 4 个。
  - `cmake/presets/linux.json`：`linux-asan` 的测试预设带环境变量 `UBSAN_OPTIONS=print_stacktrace=1` 和 `ASAN_OPTIONS=detect_leaks=1`。
  - 结果：`linux-asan` 有 54 个测试（43 个原有，11 个金丝雀），53 个通过，失败的仍是 `gpu_probe`（platform-1.5 修好）；`linux-debug` 和 `linux-release` 仍是 43 个。没有 sanitizer 时手动打开金丝雀，11 个全部失败。
- 文档：[platform-1.4 测试与 Sanitizer](https://dreamldx.github.io/ComfyStudy/contrib/quest-platform-01-linux-foundation/platform-1.4-tests-sanitizers/)

### platform-1.5 GPU 与 CUDA 驱动

- 提交：`chapter-platform-1.5-cuda-env:`
- 目的：确认这台 Linux 机器上，一个普通的程序能用上显卡。只检查驱动这一层，不装 CUDA 工具包和 cuDNN（用到 `nvcc` 的章节再装、再检查）。
- 说明：
  - `tools/gpu-probe/` 是主线 0.6 创建的探针，这里原样使用：用 `find_library` 找到驱动自带的 `libcuda.so`，调用 Driver API 建出主上下文；主项目的 `CMakeLists.txt` 已经加入它，测试名 `gpu_probe`。
  - `scripts/check-env.sh --gpu`：在原有检查之后，读 `nvidia-smi`（显卡、驱动版本、驱动支持的 CUDA 版本），再用固定的 `g++-16` 单独配置、构建、运行探针。不带 `--gpu` 时输出和以前相同；`--no-smoke` 跳过探针。
  - `tests/scripts/test-check-env.sh`：增加到 29 个用例，用假的 `nvidia-smi` 测试各种情况；脚本不检查 `nvcc`。
  - `cmake/presets/linux.json`：`linux-asan` 的测试预设里 `ASAN_OPTIONS` 加了 `protect_shadow_gap=0`。AddressSanitizer 默认保护的影子内存间隙，会让 CUDA 驱动在 `cuInit` 里报“内存不足”（返回 2）。
  - 结果：`linux-debug` 和 `linux-release` 是 43 个，`linux-asan` 是 54 个，现在全部通过（前两章里 `linux-asan` 下的 `gpu_probe` 是失败的，本章修好），构建 0 个警告。
- 文档：[platform-1.5 GPU 与 CUDA 环境](https://dreamldx.github.io/ComfyStudy/contrib/quest-platform-01-linux-foundation/platform-1.5-cuda-env/)
