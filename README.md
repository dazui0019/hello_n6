# hello_n6 构建与调试

本工程面向 STM32N647（Cortex-M55），使用 CMake、Ninja 和 Arm GNU Toolchain 构建。下面的操作以 Windows、PowerShell 和 VS Code 为例。请打开包含 [CMakePresets.json](CMakePresets.json) 的工程根目录。

**日常开发**用 `Ctrl+Shift+B` 编译，点 **SRAM（Appli）** 下载后直接运行，需要断点时选 **STM32N647: Debug Appli (SRAM)** 并按 `F5`。需要写入外部 NOR 时再点 **Flash**，它会自动构建和打包。

## 1. 工具链与首次构建

| 工具 | 用途 | 配置要求 |
| --- | --- | --- |
| Git | 拉取依赖 | [.gitmodules](.gitmodules) 使用 GitHub SSH 地址，需具备相应的 SSH 访问权限 |
| CMake ≥ 3.22、Ninja | 配置工程、执行增量构建 | 将 `cmake`、`ninja` 加入 `PATH` |
| Arm GNU Toolchain | 交叉编译、链接、镜像转换、调试 | 将工具链的 `bin` 目录加入 `PATH`，命令前缀为 `arm-none-eabi-` |
| Python 3 | 打包启动镜像和 OpenOCD 外部 Flash 加载器 | 两个打包脚本只用标准库，Task 调用 `python` |
| STM32 Signing Tool | 为 FSBL 生成 BootROM 识别的镜像头 | 在 [tasks.json](.vscode/tasks.json) 搜索 `STM32_SigningTool_CLI.exe`，按本机安装位置修改路径 |
| OpenOCD、CMSIS-DAP 探针 | 通过 SWD 下载、调试和烧录 | 在 [settings.json](.vscode/settings.json) 设置 `cortex-debug.openocdPath`。OpenOCD 需提供 `target/stm32n6x.cfg`，烧录还需支持 `stldr` 和 `stldr set_loader` |

本机参考版本为 CMake 4.3.2、Ninja 1.13.2、Arm GNU Toolchain 15.2.Rel1、Python 3.14.7、OpenOCD 0.12.0+dev。换电脑时重点检查上表中的 **OpenOCD 和 Signing Tool 两个绝对路径**。

在 VS Code 的 PowerShell 终端中检查实际调用的程序。最后两行读取工程配置，两个路径都应返回 `True`。

```powershell
Get-Command git, cmake, ninja, python, arm-none-eabi-gcc, arm-none-eabi-g++, arm-none-eabi-objcopy, arm-none-eabi-size, arm-none-eabi-gdb |
    Select-Object Name, Source
$settings = Get-Content .vscode/settings.json -Raw -Encoding UTF8 | ConvertFrom-Json
$tasks = (Get-Content .vscode/tasks.json -Raw -Encoding UTF8 | ConvertFrom-Json).tasks
Test-Path -LiteralPath $settings.'cortex-debug.openocdPath'
Test-Path -LiteralPath ($tasks | Where-Object label -eq 'Package: FSBL and Appli for External Flash').args[2]
```

在工程根目录执行以下命令即可完成首次编译，无需连接开发板。

```powershell
git submodule update --init --recursive
cmake --preset Debug
cmake --build --preset Debug
```

VS Code 安装 **Action Buttons**（`seunlanlege.action-buttons`）显示状态栏按钮，安装 **Cortex-Debug**（`marus25.cortex-debug`）使用 F5 调试。没有按钮扩展时，也可以从命令面板执行 **Tasks: Run Task**。

## 2. 状态栏按钮与 Task

[settings.json](.vscode/settings.json) 定义按钮，[tasks.json](.vscode/tasks.json) 定义命令及依赖，[launch.json](.vscode/launch.json) 定义调试入口。六个操作按钮都配置了执行前保存文件。刷新图标用于重新加载按钮配置。

| 按钮 | 调用入口 | 执行结果 |
| --- | --- | --- |
| **Build** | `CMake: Build Debug` | 默认构建任务，等同于 `Ctrl+Shift+B`。配置并编译三个子工程，保留根目录 `build/` 下已有的烧录镜像 |
| **打包 FSBL/Appli** | `Package: FSBL and Appli for External Flash` | 先执行 Build，再生成 `fsbl.bin`、`fsbl-boot.bin` 和 `appli.bin`，不访问开发板 |
| **生成 ST-LDR** | `Package: ExtMemLoader ST-LDR for OpenOCD` | 只构建 ExtMemLoader，再生成或覆盖 `build/hello_n6_ExtMemLoader_openocd.stldr` |
| **SRAM（Appli）** | `OpenOCD: Download to SRAM` | 构建并下载专用 FSBL 和 Appli，校验后从 FSBL 启动，程序继续运行，OpenOCD 退出 |
| **Flash** | `OpenOCD: Download FSBL and Appli to External Flash` | 自动执行打包任务，再由 OpenOCD 擦写外部 NOR 并逐个校验镜像，完成后退出 |
| **Debug** | `workbench.action.debug.start` | 等同于 F5，启动“运行和调试”下拉框当前选中的配置 |

### 内部构建任务

以下任务设置了 `hide: true`，由其他任务或调试配置自动调用。

| Task | 行为 |
| --- | --- |
| `CMake: Configure Debug` | 在根目录运行 `cmake --preset Debug`，供普通 Build 和单独构建 ExtMemLoader 使用 |
| `CMake: Configure SRAM FSBL` | 在 `FSBL/` 下使用 Debug 预设，输出到工程根目录的 `build/fsbl-sram/`，仅为这个构建目录添加 `EXTMEM_DEBUG_NO_LOAD_FROM_EXT_FLASH` |
| `CMake: Build Appli via SRAM FSBL` | 等待普通 Build 和 SRAM FSBL 配置完成，再构建专用 FSBL。供 SRAM（Appli）和 Debug Appli 共用 |
| `CMake: Build ExtMemLoader Debug` | 配置根工程后，指定 `--target hello_n6_ExtMemLoader`，供“生成 ST-LDR”使用 |

## 3. SRAM 运行与 F5 调试

| 入口 | 下载到 SRAM 的镜像 | 启动和停止位置 |
| --- | --- | --- |
| **SRAM（Appli）** | 专用 FSBL + Appli | 从 FSBL 开始，初始化时钟和外设后跳转到 Appli，自动运行 |
| **STM32N647: Debug Appli (SRAM)** | 专用 FSBL + Appli | 同样先执行 FSBL，GDB 使用 Appli 的 ELF，目标停在 Appli 的 `main()` |
| **STM32N647: Debug FSBL (SRAM)** | 仅普通 FSBL | 停在 FSBL 的 `main()`。继续运行时会从外部 Flash 加载 Appli，需要已有有效应用镜像 |

**为什么有两份 FSBL？** 普通 FSBL 在 `BOOT_Application()` 中调用 `CopyApplication()`，会覆盖调试器已下载到 SRAM 的应用。专用 FSBL 通过 [ST 提供的宏](Middlewares/ST/STM32_ExtMem_Manager/boot/stm32_boot_lrun.c) 跳过这一步，仍执行 [SystemClock_Config()](FSBL/Core/Src/main.c) 和外设初始化。当前工程的 CPU 时钟目标为 600 MHz。

SRAM（Appli）和 Debug Appli 共用 [OpenOCD 脚本](.vscode/openocd-n6-sram.cfg) 中的 `stm32n6_prepare_appli_via_fsbl`。脚本校验两个 ELF 后从 FSBL 向量表 `0x34180400` 设置初始栈和复位入口，FSBL 再跳转到 Appli 向量表 `0x34000400`。这两种操作均不烧写外部 Flash。

两套调试配置的 **Restart** 都会重新下载各自使用的 ELF。修改源码后，应先重新构建或结束调试再按 F5。使用独立的 SRAM 或 Flash 按钮前，请先结束占用同一探针的调试会话。

## 4. 外部 Flash 打包与烧录

[pack_n6_images.py](tools/stldr/pack_n6_images.py) 使用普通 FSBL 和 Appli 的 ELF。它先用 `arm-none-eabi-objcopy` 提取二进制，再用 Signing Tool 的 `-nk -hv 2.3 -align` 选项生成带头的 FSBL 启动镜像。脚本检查 Appli 的复位入口和大小（最大 `0x7FC00` 字节），并检查 FSBL 启动镜像中位于偏移 `0x400` 的载荷。

[Flash 脚本](.vscode/openocd-n6-flash.cfg) 按下表顺序写入，每次写入后执行校验。

| 顺序 | 输入文件 | NOR 偏移 | OpenOCD 写入地址 | 加载器 |
| --- | --- | --- | --- | --- |
| 1 | `build/appli.bin` | `0x00100000` | `0x70100000` | 双片 BY25FQ128EL |
| 2 | `build/fsbl-boot.bin` | `0x00000000` | `0x70000000` | 单片 BY25FQ128EL |

`build/fsbl.bin` 是加头前的中间文件。Flash 任务完成后会关闭 OpenOCD，未执行 `resume`。验证上电启动时，按开发板的 Flash Boot 配置复位。

**“生成 ST-LDR”与“Flash”相互独立。** Flash 固定使用 `tools/stldr/` 下的 `DUAL_BY25FQ128EL_ATK-CNN647B_openocd.stldr` 和 `BY25FQ128EL_ATK-CNN647B_openocd.stldr`。生成到 `build/` 的新加载器不会自动替换它们。加载器打包与离线检查见 [ST-LDR 说明](tools/stldr/README.md)。

ExtMemLoader 重新链接时，[构建后命令](ExtMemLoader/mx-generated.cmake) 还会在 `ExtMemLoader/build/` 生成 `.hex` 和 `.bin`，并调用 `cmd ../postbuild.sh`。如果 Windows 在这一步停在命令提示符，输入 `exit` 返回构建任务，再检查任务是否成功结束。

## 5. CMake 结构与编译参数

根目录的 [CMakeLists.txt](CMakeLists.txt) 引入 [mx-generated.cmake](mx-generated.cmake)，使用 `ExternalProject_Add` 分别构建三个子工程。每个子工程都有自己的 CMake 缓存、链接脚本、ELF、同名 `.map` 和 `compile_commands.json`。

| 构建目标 | ELF 路径 | 链接脚本 |
| --- | --- | --- |
| `hello_n6_FSBL` | `FSBL/build/hello_n6_FSBL.elf` | [STM32N647XX_AXISRAM2_fsbl.ld](FSBL/STM32N647XX_AXISRAM2_fsbl.ld) |
| `hello_n6_Appli` | `Appli/build/hello_n6_Appli.elf` | [STM32N647XX_LRUN.ld](Appli/STM32N647XX_LRUN.ld) |
| `hello_n6_ExtMemLoader` | `ExtMemLoader/build/hello_n6_ExtMemLoader.elf` | [stm32n6xx_extmemloader_stm32cube.ld](ExtMemLoader/stm32n6xx_extmemloader_stm32cube.ld) |
| SRAM 专用 FSBL | `build/fsbl-sram/hello_n6_FSBL.elf` | 与普通 FSBL 相同 |

根预设有 `Debug` 和 `Release`，分别在 `build/Debug/`、`build/Release/` 组织构建。**三个普通子工程的输出目录由两种预设共用**，切换配置后请核对各自 `CMakeCache.txt` 的 `CMAKE_BUILD_TYPE`。VS Code 按钮使用 Debug。

[gcc-arm-none-eabi.cmake](gcc-arm-none-eabi.cmake) 统一选择 GNU 工具链。三个子工程均使用 `-mcpu=cortex-m55 -mfpu=fpv5-d16 -mfloat-abi=hard -mcmse`。链接时使用 `nano.specs` 和 `--gc-sections`，C 编译启用 `-fstack-usage` 生成 `.su` 文件。

**当前 C 代码的 Debug 和 Release 参数均为 `-Os -g0`。** Debug 名称本身不保证有源码行号和局部变量信息。如果 F5 能停在函数入口但无法正常单步，先检查工具链文件中的 `CMAKE_C_FLAGS_DEBUG` 和子工程的 `compile_commands.json`。需要源码级调试时可选 `-Og -g3`，重新配置并构建。

### 常用命令

在根目录配置 Debug 后，可按需单独构建一个目标。

```powershell
cmake --build --preset Debug --target hello_n6_Appli
cmake --build --preset Debug --target hello_n6_FSBL
cmake --build --preset Debug --target hello_n6_ExtMemLoader
```

若要在命令行复现 SRAM（Appli）的构建准备，先执行普通 Debug 构建，再执行以下命令。这里只生成专用 ELF，不操作开发板。

```powershell
Push-Location FSBL
cmake --preset Debug -B ../build/fsbl-sram -DCMAKE_C_FLAGS:STRING=-DEXTMEM_DEBUG_NO_LOAD_FROM_EXT_FLASH
Pop-Location
cmake --build build/fsbl-sram
```

添加应用源码时，优先修改 [Appli/CMakeLists.txt](Appli/CMakeLists.txt) 或所属模块的 `sources.cmake`。各级 `mx-generated.cmake` 由 CubeMX 生成，重新生成工程时可能被覆盖。
