# 日志模块：异步格式化

`LOG_ASYNC_I()` 把一次打印分给两个任务。**业务任务保存“按什么格式打印、要打印哪些值”，`logTask` 取出这些数据后才生成正文。** 下面用一条带整数和局部字符串的日志，说明参数如何跨任务传递。

## 一条日志从调用到输出

[AppMainTask](../app.c) 已依次调用 `log_init()` 和 `shell_init()`。业务代码在 Shell 就绪后从任务中调用日志接口即可。

```c
#include "log.h"

LOG_MODULE_REGISTER(power);

void report_power(void)
{
    char state[] = "RUN";
    LOG_ASYNC_I("voltage=%u state=%s", 750U, state);
}
```

即使 `report_power()` 已经返回，只要这条日志成功入队并通过输出过滤，后台仍能还原出 `voltage=750 state=RUN`。原因是 **`750U` 按值保存，局部数组中的 `RUN\0` 已复制进参数包**。

```text
业务任务                                  logTask
LOG_ASYNC_I()                             StartLoggerTask()
  └─ log_async_submit()                     └─ osMessageQueueGet()
       ├─ HAL_GetTick()                          │
       ├─ cbvprintf_package()                    │
       └─ osMessageQueuePut() ── logQueue ──────►│
                                                 ├─ cbpprintf() → outputText
                                                 └─ elog_output(..., "%s", outputText)
                                                      └─ shell_log_submit() → USART1 DMA
```

### 1. 业务任务把参数打包

[log.h](log.h) 中的 `LOG_ASYNC_I()` 先检查模块等级。通过后，宏把 INFO 等级、模块名 `"power"`、调用位置、格式串和参数传给 [log_async_submit()](log.c)。等级被关闭时，格式串和参数都不会求值。

`log_async_submit()` 在入口记录毫秒时间戳，尝试获取 `submitMutex`，然后调用 `cbvprintf_package()`。打包器扫描格式串，遇到 `%u` 时保存整数，遇到 `%s` 时处理字符串。此时包里还没有十进制文本 `"750"`。

[LogMessage](log.c) 把等级、时间戳、tag、文件、函数、行号保存在独立字段中。其余打印数据放在 `package[]` 中。按本工程 32 位 ARM 配置，上例的[参数包](../../../Libraries/zephyr_cbprintf/cbprintf_packaged.c)布局如下。

| 包内偏移（字节） | 长度 | 入队时保存的内容 |
| --- | --- | --- |
| 0–3 | 4 | 包头，记录固定部分长度和追加的字符串数量 |
| 4–7 | 4 | 指向格式串 `"voltage=%u state=%s"` 的指针 |
| 8–11 | 4 | `%u` 对应的整数值 `750U` |
| 12–15 | 4 | `%s` 的指针位置，复制字符串后清空，解包时重新填写 |
| 16 | 1 | 指针位置索引 `3`，表示该指针位于偏移 `3 × 4 = 12` 处 |
| 17–20 | 4 | 字符串副本 `R U N \0` |

因此这条日志的参数包使用 **21 字节**。这个数字只适用于上面的参数组合。换成其他类型时，还可能增加对齐填充。

### 2. 队列复制整条消息

多个业务任务共用一份静态的 `pendingMessage`，由 `submitMutex` 保护。打包成功后，`osMessageQueuePut()` 把整个 `LogMessage` 复制到 `logQueue`。函数释放锁后，下一个任务就可以复用 `pendingMessage`。

当前配置下，`package[]` 容量为 128 字节，`sizeof(LogMessage)` 为 152 字节。上例即使只用了 21 字节，**每次入队仍复制 152 字节**。队列复制结构体时，指针字段只复制地址，字符串能否在调用后复用取决于打包时是否复制了内容。

### 3. 后台任务还原参数并生成正文

[StartLoggerTask()](log.c) 等待队列中的消息，取出后依次执行以下步骤。

1. 把提交时的时间戳保存到 `loggerTimestampMs`。输出端口据此显示日志发生时间，排队耗时不会改变时间戳。
2. `cbpprintf()` 调用 [cbpprintf_external()](../../../Libraries/zephyr_cbprintf/cbprintf_packaged.c)，根据索引 `3` 把偏移 12 处的指针改为指向**出队副本**里偏移 17 处的 `RUN\0`。这样即使消息经过多次复制，指针也能指向当前消息中的数据。
3. [cbprintf 适配层](../../../Libraries/zephyr_cbprintf/port/cbprintf_port.c) 调用 `vfctprintf()`，由 `LogOutputChar()` 逐字符写入 `outputText`，得到 `voltage=750 state=RUN`。
4. `elog_output(..., "%s", outputText)` 应用运行时过滤，补齐等级、模块、时间戳、颜色和换行。[输出端口](elog_port/elog_port.c) 再交给 Shell 缓冲和发送。

**异步提交成功只代表消息已入队。** 业务任务无需等到串口发完。同步日志也使用同一条 Shell 发送路径，混用时，后提交的同步日志可能先显示。

## 长字符串如何处理

[打包器](../../../Libraries/zephyr_cbprintf/cbprintf_packaged.c) 对格式串和 `%s` 参数采用不同的保存方式。下面的规则适用于当前 `cbvprintf_package(..., 0, format, args)` 调用。

| 传入的数据 | 打包方式 | 调用方要保证什么 |
| --- | --- | --- |
| 格式串 `format` | 始终保存指针，打包器把第一个字符串视为只读 | 优先使用字符串字面量，避免把局部数组当作动态格式串 |
| `%s` 指向 `.rodata` 中的常量 | 保存指针 | 后台读取时内容仍有效 |
| `%s` 指向栈、堆或其他非只读区 | 复制到第一个 `\0`，连同 `\0` 和位置索引一起入包 | 打包期间字符串必须有效并以 `\0` 结尾，提交返回后可复用原数组 |
| 直接调用时传入的 `tag`、`file`、`function` | 在 `LogMessage` 中保存指针 | 有效期覆盖后台处理过程 |

`%s` 的判定依据是[地址范围](../../../Libraries/zephyr_cbprintf/port/cbprintf_port.c)。[链接脚本](../../STM32N647XX_LRUN.ld) 用 `__cbprintf_rodata_start` 和 `__cbprintf_rodata_end` 标记只读区。把局部数组赋给 `const char *` 不会改变数组所在的区域。

以 `LOG_ASYNC_I("%s", text)` 为例，同样是 1000 字节的文本，会出现两种结果。

- **字符串常量位于只读区**。包内只需保存包头、格式串指针和字符串指针，当前目标上共 12 字节。后台读取原字符串并生成 1000 字节正文。
- **可写数组内有 1000 字节有效文本**。除上述 12 字节，还需 1 字节位置索引和 1001 字节字符串副本，共 1014 字节。当前 128 字节的包容纳不下，返回 `-ENOSPC`，整条日志不会入队。数组即使声明为 `char text[1024]`，如果只装了 `"RUN"`，也只复制 4 字节字符串内容。

需要输出较长的动态文本时，可直接使用 `LOG_SYNC_I("%s", text)`，由调用任务完成格式化。不要将动态文本直接用作格式串，其中的 `%` 可能被解释为格式说明符。

## 如何确认提交成功

`LOG_ASYNC_*` 宏会丢弃返回值。需要区分包太小、队列已满等情况时，可以直接调用 [log_async_submit()](log.c)。直接调用会跳过宏的模块等级检查。

```c
#include "log.h"

int submit_power(unsigned int voltage, const char *state)
{
    return log_async_submit(ELOG_LVL_INFO, "power", ELOG_OUTPUT_DIR,
                            ELOG_OUTPUT_FUNC, ELOG_OUTPUT_LINE,
                            "voltage=%u state=%s", voltage, state);
}
```

| 返回值 | 调用时发生了什么 |
| --- | --- |
| `>= 0` | 消息已入队，返回参数包实际使用的字节数 |
| `-EPERM` | 来自中断、日志任务尚未创建或内核状态不允许提交 |
| `-EINVAL` | 等级、tag、格式串或打包参数无效 |
| `-EBUSY` | 未立即取得 `submitMutex` |
| `-ENOSPC` | 参数包空间不足，常见于较长的可写字符串 |
| `-EAGAIN` | 队列写入失败，常见于队列已满 |

提交锁和入队操作的超时参数都是 `0`。例如某任务尚未打包完成，另一个任务即使看到队列还有空位，也可能因拿不到提交锁而返回 `-EBUSY`。

## 如何配置容量

| 配置 | 当前值 | 影响 |
| --- | --- | --- |
| [LOG_ASYNC_PACKAGE_SIZE](log_cfg.h) | 128 字节 | 单条消息的打包容量。增大会增加每个队列槽的占用和复制量 |
| [LOG_ASYNC_QUEUE_LENGTH](log_cfg.h) | 10 条 | 允许积压的消息数。增大可吸收短时突发，无法提高串口持续吞吐量 |
| [ELOG_LINE_BUF_SIZE](elog_port/elog_cfg.h) | 10240 字节 | 异步正文 `outputText` 和 EasyLogger 整行缓冲区各自的容量 |

- **队列内存**。当前队列的消息存储占用 `10 × 152 = 1520` 字节，另有队列控制结构等开销。若把参数包增大到 1024 字节，仅消息存储就要 `10 × 1048 = 10480` 字节，超过当前 [FreeRTOS 堆](../../Core/Inc/FreeRTOSConfig.h) 的 8192 字节，`log_init()` 会因队列创建失败进入 `Error_Handler()`。
- **静态内存**。`pendingMessage`、出队用的 `message` 和 `outputText` 都是静态对象。即使默认使用同步宏，`log_init()` 仍创建异步队列和日志任务。
- **文本长度**。`outputText` 要为 `\0` 留一个字节，正文超限时 `LogOutputChar()` 返回 `-ENOSPC`，后台尝试输出 `async format failed`。最终整行还包括前缀和换行。[Shell 日志缓冲区](../shell/shell_log_buffer.c) 当前为 10240 字节，扣除环形缓冲区预留的 1 字节和记录头的 2 字节，空缓冲区最多接收 10237 字节的单条记录。

## 压力测试与排查

[压力测试](log_stress.c) 默认关闭。输入 `logstress async` 开启或切换到异步模式，`logstress sync` 切换到同步模式，`logstress off` 停止生成新日志。已入队的数据继续处理。每批最多 8 条，完成一批后延时 25 ms。

### 如何看调用耗时

Event Recorder 的 A 组槽 0 测同步调用，槽 1 测异步提交及失败计数。测量期间锁定调度器，中断仍可能计入。槽 1 不包含后台的 `cbpprintf()` 和 `elog_output()`，两个槽都不测串口发送完成时间。

比较前先统一两边的格式串、参数和字符串存储位置，并确认提交成功。例如用 1000 字节的可写数组测试 `%s`，当前配置测到的是打包失败的耗时。业务正常运行时，入队还可能唤醒更高优先级的 `logTask`，使调用任务在返回前被抢占。**调用端节省的时间不能直接折算成系统 CPU 负载的降幅。**

### 为什么 seq 跳号，rejected 却没增加

`rejected` 只统计压力任务中 `log_async_submit()` 返回负值的次数。已入队的消息仍可能在后续环节丢失。

1. 检查是否出现 `async format failed`，以及 EasyLogger 的运行时过滤规则。
2. 检查 [shell_log_submit()](../shell/shell.c)。Shell 未就绪或日志缓冲区空间不足时返回 `false`，当前输出端口忽略该结果。
3. 检查 [shell_port_write_bytes()](../shell/port/shell_port.c)。TX 环形缓冲区放不下本次数据时会拒绝整次写入，此时 Shell 已取走该条日志。
4. [USART1](../../Core/Src/usart.c) 当前为 921600、8N1，理论上限为 92160 字节/秒，包含前缀、换行和终端重绘数据。可用 `terminal off` 暂停重绘，测试后用 `terminal on` 恢复。

## 接口速查

[LOG_USE_ASYNC](log_cfg.h) 当前为 `0`，通用宏默认同步，设为 `1` 后默认异步。显式宏不受该开关影响。请从任务上下文调用。同步路径使用 RTOS 互斥锁，调度器锁定时若不能立即取得输出锁，[端口层](elog_port/elog_port.c) 会进入 `Error_Handler()`。

每个使用日志的 `.c` 文件注册一次模块。默认等级为 INFO。使用 `LOG_MODULE_REGISTER(power, LOG_LEVEL_DBG)` 开启调试日志，其他文件可用 `LOG_MODULE_DECLARE(power, LOG_LEVEL_DBG)` 共享相同 tag。`LOG_LEVEL_NONE` 关闭该文件的业务日志。

| 等级 | 强制异步 | 通用宏 | 强制同步 |
| --- | --- | --- | --- |
| `LOG_LEVEL_ERR` | `LOG_ASYNC_E` | `LOG_E` | `LOG_SYNC_E` |
| `LOG_LEVEL_WRN` | `LOG_ASYNC_W` | `LOG_W` | `LOG_SYNC_W` |
| `LOG_LEVEL_INF` | `LOG_ASYNC_I` | `LOG_I` | `LOG_SYNC_I` |
| `LOG_LEVEL_DBG` | `LOG_ASYNC_D` | `LOG_D` | `LOG_SYNC_D` |
| `LOG_LEVEL_VRB` | `LOG_ASYNC_V` | `LOG_V` | `LOG_SYNC_V` |
