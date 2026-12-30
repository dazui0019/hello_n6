#include "app_filex.h"
#include "shell.h"
#include "shell/port/shell_port.h"
#include "work_queue.h"
#include "printf.h"
#include <string.h>

#define FS_USAGE "fs mount | fs ls | fs tree"

typedef enum { FS_MOUNT, FS_LS, FS_TREE } FsAction;

/* 串行 worker 复用，预留每层缩进、文件名和行尾。 */
static char line[4 * (FX_MAXIMUM_PATH / 2 + 1) + FX_MAX_LONG_NAME_LEN + 4];

static bool fs_print_entry(UINT depth, const CHAR *name, bool directory)
{
    if (depth > sizeof(line) / 4) {
        return false;
    }
    size_t len = 0;
    for (UINT i = 1; i < depth; ++i) {
        memcpy(line + len, "|   ", 4);
        len += 4;
    }
    int n = snprintf(line + len, sizeof(line) - len, "%s%s%s\r\n",
                     depth ? "|-- " : "", name, depth && directory ? "/" : "");
    if (n < 0 || (size_t)n >= sizeof(line) - len) {
        return false;
    }
    /* 大目录输出可能超过 Shell 缓冲区，等待串口排空。 */
    for (unsigned i = 0; i < 100 && shell_active(); ++i) {
        if (shell_log_submit(line, len + (size_t)n)) {
            return true;
        }
        osDelay(1);
    }
    return false;
}

static UINT fs_ls(void)
{
    FX_MEDIA *media = fs_get_media();
    if (media == FX_NULL)
    {
        return FX_MEDIA_NOT_OPEN;
    }

    CHAR *path;
    UINT status = fx_directory_default_get(media, &path);   /* pwd */
    if (status != FX_SUCCESS)
    {
        return status;
    }
    if (!fs_print_entry(0, *path ? path : "/", true))   /* 根目录的path指针是FX_NULL(0) */
    {
        return FX_BUFFER_ERROR;
    }

    CHAR name[FX_MAX_LONG_NAME_LEN];
    UINT attr;

    /* first_find 重置索引并获取第一个项目 */
    status = fx_directory_first_full_entry_find(    /* 获取文件或目录信息(传递FX_NULL表示不需要这些信息) */
        media, name, &attr, FX_NULL,
        FX_NULL, FX_NULL, FX_NULL,
        FX_NULL, FX_NULL, FX_NULL
    );

    while (status == FX_SUCCESS)
    {
        /* 排除不需要显示的项并打印 */
        if (!(attr & FX_VOLUME) && strcmp(name, ".") != 0 && strcmp(name, "..") != 0 &&
            !fs_print_entry(1, name, (attr & FX_DIRECTORY) != 0))
        {
            return FX_BUFFER_ERROR;
        }

        /* next_find 循环读取 */
        status = fx_directory_next_full_entry_find(
            media, name, &attr, FX_NULL,
            FX_NULL, FX_NULL, FX_NULL,
            FX_NULL, FX_NULL, FX_NULL
        );
    }

    return status == FX_NO_MORE_ENTRIES ? FX_SUCCESS : status;
}

static UINT fs_tree(void)
{
    FX_MEDIA *media = fs_get_media();
    if (media == FX_NULL)
    {
        return FX_MEDIA_NOT_OPEN;
    }

    /* 串行 worker 使用，避免递归消耗任务栈。每层至少占一个字符和一个分隔符。 */
    static ULONG visited[FX_MAXIMUM_PATH / 2 + 1];
    static CHAR path[FX_MAXIMUM_PATH];
    static CHAR name[FX_MAX_LONG_NAME_LEN];
    UINT depth = 0;
    UINT attr;
    strcpy(path, "/");
    visited[0] = 0;
    UINT status = fx_directory_default_set(media, path);
    if (status == FX_SUCCESS && !fs_print_entry(0, "/", true))
    {
        return FX_BUFFER_ERROR;
    }

    while (status == FX_SUCCESS)
    {
        /* 切换目录会改变 FileX 的遍历位置，返回父目录时跳过已处理项。 */
        status = fx_directory_first_full_entry_find(media, name, &attr, FX_NULL,
            FX_NULL, FX_NULL, FX_NULL, FX_NULL, FX_NULL, FX_NULL);
        ULONG index = 0;
        while (status == FX_SUCCESS)
        {
            if (++index > visited[depth] && !(attr & FX_VOLUME) &&
                strcmp(name, ".") != 0 && strcmp(name, "..") != 0)
            {
                bool directory = (attr & FX_DIRECTORY) != 0;
                if (!fs_print_entry(depth + 1, name, directory))
                {
                    status = FX_BUFFER_ERROR;
                    break;
                }
                if (directory)
                {
                    size_t len = strlen(path);
                    if (len + (depth != 0) + strlen(name) >= sizeof(path))
                    {
                        status = FX_INVALID_PATH;
                        break;
                    }
                    if (depth != 0)
                    {
                        path[len++] = '/';
                    }
                    strcpy(path + len, name);
                    visited[depth] = index;
                    visited[++depth] = 0;
                    break;
                }
            }
            status = fx_directory_next_full_entry_find(media, name, &attr, FX_NULL,
                FX_NULL, FX_NULL, FX_NULL, FX_NULL, FX_NULL, FX_NULL);
        }

        if (status == FX_NO_MORE_ENTRIES)
        {
            if (depth == 0)
            {
                return FX_SUCCESS;
            }
            CHAR *slash = strrchr(path, '/');
            slash[slash == path ? 1 : 0] = '\0';
            --depth;
        }
        else if (status != FX_SUCCESS)
        {
            break;
        }
        status = fx_directory_default_set(media, path);
    }

    fx_directory_default_set(media, "/");
    return status;
}

static void fs_work_handler(const void *data, size_t size)
{
    FsAction action;
    if (size != sizeof(action)) {
        return;
    }
    memcpy(&action, data, sizeof(action));

    UINT status;
    const char *cmd;
    switch (action) {
    case FS_MOUNT:
        cmd = "mount";
        status = fs_mount();
        break;
    case FS_LS:
        cmd = "ls";
        status = fs_ls();
        break;
    case FS_TREE:
        cmd = "tree";
        status = fs_tree();
        break;
    default:
        return;
    }

    const char *message;
    if (status == FX_MEDIA_NOT_OPEN && action != FS_MOUNT) {
        message = "Run 'fs mount' first\r\n";
    } else if (status != FX_SUCCESS) {
        snprintf(line, sizeof(line), "fs %s failed: FileX 0x%02X\r\n", cmd, status);
        message = line;
    } else if (action == FS_MOUNT) {
        message = "SD mounted\r\n";
    } else {
        return;
    }
    shell_log_submit(message, strlen(message));
}

static int32_t cmd_fs(int32_t argc, char **argv)
{
    FsAction action;
    if (argc == 2 && strcmp(argv[1], "mount") == 0) {
        action = FS_MOUNT;
    } else if (argc == 2 && strcmp(argv[1], "ls") == 0) {
        action = FS_LS;
    } else if (argc == 2 && strcmp(argv[1], "tree") == 0) {
        action = FS_TREE;
    } else {
        shell_port_write_str(FS_USAGE "\r\n");
        return -1;
    }

    if (!work_queue_submit(fs_work_handler, &action, sizeof(action))) {
        shell_port_write_str("Work queue busy or unavailable\r\n");
        return -1;
    }
    return 0;
}

SHELL_CMD_EXPORT(fs, cmd_fs, FS_USAGE);
