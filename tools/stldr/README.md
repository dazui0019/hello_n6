# OpenOCD 外部 Flash Loader 打包工具

`pack_stldr_for_openocd.py` 将 STM32N6 外部 Flash loader 重新打包为一个可执行 ELF section，解决 OpenOCD 的 `FlashLoader contains multiple execute sections` 报错。正点原子的 BY25FQ128EL 单片和双片 loader 均已通过离线解析验证。

## 打包

需要 Python 3，无第三方依赖。输入可以是 ExtMemLoader 工程生成的 `.elf`，也可以是同一 ELF 已改名的 `.stldr`。脚本要求使用上述 loader 的 ELF 布局，输出文件必须是一个新路径。

在工程根目录执行：

```powershell
python .\tools\stldr\pack_stldr_for_openocd.py .\ExtMemLoader.elf .\dual_openocd.stldr
```

将 `ExtMemLoader.elf` 替换为实际的 loader 路径。生成的 `.stldr` 仍是 ELF 文件。

## 离线验证

用工程配置的 OpenOCD 注册打包后的 loader，再直接退出。命令不执行 `init`，所以只检查文件解析，无需连接开发板。

```powershell
$openocdRoot = 'D:/Toolchain/openocd-mingw64'
$loaderPath = (Resolve-Path -LiteralPath '.\dual_openocd.stldr').Path.Replace('\', '/')
& "$openocdRoot/bin/openocd.exe" -d3 -s "$openocdRoot/share/openocd/scripts" `
    -f '.vscode/openocd-n6-sram.cfg' `
    -c "flash bank n6_ext stldr 0 0 0 0 stm32n6.cpu {$loaderPath}" `
    -c 'shutdown'
```

双片 loader 的日志应显示 `base_addr 70000000`、`size 2000000` 和 `Loader function 'Init' found`。容量用十六进制显示，`0x02000000` 是 32 MiB。板端初始化和擦写需要单独验证。

## 打包原理

脚本读取原 ELF 中要加载到 SRAM 的 `PT_LOAD` 段，将 `.text`、`.gnu.sgstubs` 和 `.data` 等内容按原来的地址放进同一块镜像，并将 `.bss` 补零。输出文件的 `.text` 指向完整镜像，OpenOCD 因此只看到一个需要加载的可执行 section。`Init`、`Write` 等符号地址保留，`StorageInfo` 仍由独立的 `.stm32_device_info` 提供。
