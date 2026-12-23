# CCU 配置寄存器

以 CCU 的 `firmware/app/storage/config` 数据结构为准，按模块注册 Holding Register Region。地址为从零开始的协议地址，与 EEPROM 块号无关。System 与 Server 原有地址不变。各 Region 中的空洞、未分配地址和跨 Region 请求返回异常 02。

| 模块 | 分配区间 | 已用区间或字段位置 | 权限 |
| --- | --- | --- | --- |
| 系统 | 0000–00FF | 0000–0003 原字段，0004 功率控制，0005 POS，0006 RFID，0007–0008 两枪 CAN 地址 | RW |
| 服务器 | 0100–01FF | 0100–017F，0140–015F HTTP 密钥 | RW，密钥 WO |
| 网络 | 0200–02FF | 0200–02F0，0226 APN 密码，0256 Wi-Fi 密码 | RW，密码 WO |
| OCPP | 0300–03FF | 0300–0307 | RW |
| 充电 | 0400–07FF | 0400–0407 常规参数，0410–05D1 卡号，0600–07C1 VIN | RW |
| 电气 | 0800–08FF | 0800–083E | RW |
| 计费 | 0900–09FF | 0900–0942，0907 起 10 组时段，每组 6 字 | RW |
| HMI | 0A00–0BFF | 0A00–0BC7，账号、时间和屏幕电价 | RW，密码 WO，电价标识和版本 RO |
| POS 离线订单 | 0C00–0DFF | 0C00 和 0D00 分别为两枪起点，各 185 字 | RO，卡号和后台数据返回零 |
| 固件包信息 | 0E00–0EFF | 0E00–0E62，含版本、型号、长度、摘要及 CRC | RO |
| 固件包原始记录 | 1000–1BFF | 1000 包头、1200 签名、1400 证书，原始密文字节 | RO |

详细偏移、长度、权限和控件见 [regions.json](../../../tools/configurator/shared/regions.json)。绝对地址等于模块 start 加条目 offset。固件侧按 `modbus/charge_config_*_mb.c` 中的成员偏移访问对应的 RAM 实例。queue 是存储请求队列，reserved 和 reserved0 是布局填充，均不作为参数发布。

## 数据约定

- 读 FC03，每帧最多 125 个寄存器。只写字段读零。写 FC06 或 FC16，单个参数必须完整写入，单帧最多 123 字。加锁后从 FreeRTOS 堆按当前配置大小申请副本，申请失败返回异常 04。整个请求成功才提交，解锁前清零并释放副本。上位机逐项写入，多个请求之间不回滚。
- U8、U16、I16 和枚举各占一字。U32 和 I64 高字在前，有符号值用补码。枪温单位 0.1℃，时间偏移单位分钟，POS 金额按 amount_scale 解释。原始二进制按字节顺序打包，高字节在前。
- 字符串为 ASCII，包含 NUL，满字段写入并补零。奇数字节容量向上取整到寄存器数，最后的填充字节不写入内存。卡号和 VIN 各 50 项，每项 9 字，最多分别为 16 和 17 个字符。HMI 两个权限组各 5 个账号，每项用户名和密码各 9 字。管理员密码要求 6～10 个可打印字符，不预置来源工程的默认密码。
- 计费时段的开始小时 255 表示未使用。HMI 时间月、日初始为 1，电价标识和版本初始化为源格式值，初始时段数 1、精度 2，货币代码为空表示尚未配置。各字段按格式校验，不执行充电业务或跨字段联动。
- 读零只隐藏读响应，写入内容在串口上仍为明文。离线卡号、VIN 和订单流水号可读，按调试接口管理访问权限。

## 接入

[config/](config/) 存放各模块的配置数据，[modbus/](modbus/) 存放设备配置的寄存器映射和 Region 注册。通用协议框架仍在 [App/modbus/](../modbus/)。

- 配置层由 `charge_config_tables.c` 和各模块的 `config/charge_config_<模块>.c/.h` 组成，负责 RAM 实例、默认值、互斥锁、快照和发布。只使用配置时，启动阶段调用 `charge_config_tables_init()` 并检查返回值，业务模块包含对应配置头文件即可，无需链接 Modbus。
- Modbus 适配层由 `modbus/charge_config_*_mb.c/.h` 和 `modbus/charge_config_mb_common.c` 组成，负责 Entry 表、写入校验和副本提交。使用 Modbus 时，`conf_mb_init()` 确保配置已初始化，将实例绑定到各适配器后注册 Region。重复初始化不会覆盖已有配置。
- 实例指针仅供内部启动绑定，业务代码通过各模块的快照接口读取。当前配置只保存在 RAM 中，未迁移 EEPROM 存储、业务任务、用户认证或升级逻辑。

POS 和 Boot 不接收 Modbus 写入。由业务层在互斥锁创建后调用 `charge_config_pos_publish()`、`charge_config_boot_publish()` 和 `charge_config_record_publish()` 复制快照，首次发布前读零。原始记录按 3 个字段存放，上位机拆成 48 个 128 字节块显示。实际存储和订单数据源尚未接入。

在 `tools/configurator` 下执行 `npm.cmd run test:firmware`，使用本机 GCC 检查上位机与固件表的对应关系。
