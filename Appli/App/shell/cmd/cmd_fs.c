#include "app_filex.h"
#include "shell.h"
#include "shell/port/shell_port.h"
#include "work_queue.h"
#include "printf.h"
#include <string.h>

#define FS_USAGE "fs mount | fs ls | fs tree"
#define FS_TREE_MAX_DEPTH 10U  /* 根目录为第 1 层 */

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

/* 执行递归时, 共用路径和文件名, 每层只保留自己的遍历进度。 */
static UINT fs_tree_walk(FX_MEDIA *media, CHAR *path, UINT depth)
{
    static CHAR name[FX_MAX_LONG_NAME_LEN]; /* 可以被覆盖 */
    ULONG visited = 0;
    UINT attr;

    for (;;)
    {
        UINT status = fx_directory_default_set(media, path);
        if (status != FX_SUCCESS)
        {
            return status;
        }

        /* FileX 共用遍历位置, 回到父目录后跳过已处理的目录项。 */
        ULONG index = 0;
        status = fx_directory_first_full_entry_find(media, name, &attr, FX_NULL,
            FX_NULL, FX_NULL, FX_NULL, FX_NULL, FX_NULL, FX_NULL);
        while (status == FX_SUCCESS)
        {
            if (++index > visited && !(attr & FX_VOLUME) &&
                strcmp(name, ".") != 0 && strcmp(name, "..") != 0)
            {
                bool directory = (attr & FX_DIRECTORY) != 0;
                if (!fs_print_entry(depth, name, directory))
                {
                    return FX_BUFFER_ERROR;
                }
                if (directory && depth < FS_TREE_MAX_DEPTH)
                {
                    size_t len = strlen(path);
                    if (len + (depth > 1) + strlen(name) >= FX_MAXIMUM_PATH)
                    {
                        return FX_INVALID_PATH;
                    }
                    if (depth > 1)
                    {
                        path[len] = '/';
                    }
                    strcpy(path + len + (depth > 1), name);
                    visited = index;
                    status = fs_tree_walk(media, path, depth + 1);
                    path[len] = '\0';
                    break;
                }
            }
            status = fx_directory_next_full_entry_find(media, name, &attr, FX_NULL,
                FX_NULL, FX_NULL, FX_NULL, FX_NULL, FX_NULL, FX_NULL);
        }
        if (status != FX_SUCCESS)
        {
            return status == FX_NO_MORE_ENTRIES ? FX_SUCCESS : status;
        }
    }
}

static UINT fs_tree(void)
{
    FX_MEDIA *media = fs_get_media();
    if (media == FX_NULL)
    {
        return FX_MEDIA_NOT_OPEN;
    }

    static CHAR path[FX_MAXIMUM_PATH];  /* 递归进入的子目录会追加在path后面 */
    strcpy(path, "/");
    if (!fs_print_entry(0, "/", true))
    {
        return FX_BUFFER_ERROR;
    }
    UINT status = fs_tree_walk(media, path, 1);
    if (status != FX_SUCCESS)
    {
        fx_directory_default_set(media, "/");
    }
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
