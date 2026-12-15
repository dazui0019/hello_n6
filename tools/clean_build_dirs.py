import os
import shutil
import stat
from pathlib import Path

def is_link(info):
    attributes = getattr(info, "st_file_attributes", 0)
    return stat.S_ISLNK(info.st_mode) or bool(attributes & stat.FILE_ATTRIBUTE_REPARSE_POINT)


def remove_readonly(operation, path, error_info):
    if not isinstance(error_info[1], PermissionError) or is_link(Path(path).lstat()):
        raise error_info[1]
    os.chmod(path, stat.S_IREAD | stat.S_IWRITE)
    operation(path)

# 清理build目录
def main():
    workspace = Path(__file__).resolve().parents[1]
    for relative_path in ("build", "Appli/build", "FSBL/build", "ExtMemLoader/build"):
        path = workspace / relative_path
        try:
            info = path.lstat()
        except FileNotFoundError:
            continue
        if is_link(info) or path.resolve() != path:
            raise RuntimeError(f"Refusing to clean a linked build directory: {path}")
        shutil.rmtree(path, onerror=remove_readonly)
        print(f"Removed {relative_path}")


if __name__ == "__main__":
    main()
