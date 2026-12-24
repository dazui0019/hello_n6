# Modbus RTU 从站

本模块基于 nanoMODBUS。RS-485 和 CH340 各运行一个从站任务，共用同一张寄存器地址表。当前从站地址为 `1`，支持读保持寄存器（`0x03`）、写单个寄存器（`0x06`）和写多个寄存器（`0x10`）。

## 模块结构

**Modbus 模块管理 Region（地址段），各业务模块管理自己的 Entry（字段映射）。** Region 决定请求交给哪个模块，Entry 决定访问该模块的哪个字段。

| 文件 | 职责 |
| --- | --- |
| [modbus_server.c](modbus_server.c) | 启动两个从站任务，轮询 nanoMODBUS，检查请求范围并调用 Region 的读写回调。提供 CH340 接收入口 `modbus_ch340_receive()`。 |
| [port/modbus_port.c](port/modbus_port.c) | 通过 USART3 DMA 接收 RS-485 数据，写入环形缓冲区并通知任务。 |
| [modbus_map.c](modbus_map.c) | 定义全局 `regions[]` 表，为各模块分配起始地址、寄存器数量和读写回调。 |
| [modbus_region.c](modbus_region.c) | 保存已注册的 Region 表，按绝对地址二分查找所属地址段。 |
| [modbus_entry.c](modbus_entry.c) | 按相对偏移在业务模块的 `entries[]` 表中二分查找字段，检查访问权限并转换数据类型。 |

## 请求如何找到业务字段

以读取 OCPP 配置的 `0x2202` 为例。

1. 从站在全局表中找到 OCPP 的 Region，范围为 `0x2200`～`0x22FF`。
2. 从站计算相对偏移 `0x2202 - 0x2200 = 0x02`，调用 `charge_config_ocpp_mb_read()`。
3. [OCPP 模块](../device_config/modbus/charge_config_ocpp_mb.c)提供 Entry 表，通用读函数按偏移 `0x02` 读取配置实例中的 `connect_delay_s` 字段。

一次请求必须落在同一个 Region 内。跨 Region 或访问未映射的地址时，从站返回异常码 `0x02`（非法数据地址）。

## 设备控制

[设备控制模块](../device_control/device_control_mb.c) 按相对偏移分发命令。当前仅开放保持寄存器 `0x1000`（CH340 模式），每次读写一个寄存器。

| 操作 | 用法 |
| --- | --- |
| 读取实际模式 | FC03 读 `0x1000`，`0` 表示 Shell，`1` 表示 Modbus RTU。 |
| 提交切换请求 | FC06 或 FC16 写 `0` 请求 Shell，写 `1` 请求 Modbus RTU。 |

写入成功仅表示请求已进入 Work 队列。当前处理函数尚未实现切换，写寄存器不会改变串口模式。写入其他值返回 `0x03`，入队失败返回 `0x04`。原有 Shell 命令 `ch340 modbus` 仍可切换到 Modbus。

## 初始化与扩展

[app.c](../app.c) 只需调用一次 `modbus_server_init()`。两个从站任务共用的映射在创建任务前完成初始化。

```text
modbus_server_init()
├── modbus_map_init()
│   ├── conf_mb_init()        绑定设备配置实例
│   └── modbus_region_init()  注册全局 Region 表
├── 创建 RS-485 任务
└── 创建 CH340 任务
```

- **新增地址段**时，在业务模块中实现读写回调，再将 Region 加入 `modbus_map.c`。各段须按起始地址升序排列，且互不重叠。
- **在已有地址段内新增字段**时，按 `offset` 升序插入对应业务模块的 Entry 表。各条目可以不连续，但区间不能重叠。偏移和长度均以 16 位寄存器为单位。

设备配置的地址分配和字段约定见 [设备配置 README](../device_config/README.md)。
