"""Package FSBL and Appli images for external flash."""

from argparse import ArgumentParser
from pathlib import Path
from stat import S_IWUSR
from subprocess import CalledProcessError, run
from tempfile import TemporaryDirectory


def prepare_images(directory, signing_tool):
    fsbl = directory / "fsbl.bin"
    appli = directory / "appli.bin"
    fsbl_boot = directory / "fsbl-boot.bin"

    run(["arm-none-eabi-objcopy", "-O", "binary", "FSBL/build/hello_n6_FSBL.elf", fsbl], check=True)
    run(["arm-none-eabi-objcopy", "-O", "binary", "Appli/build/hello_n6_Appli.elf", appli], check=True)

    with appli.open("rb") as image:
        vectors = image.read(8)
    reset_handler = int.from_bytes(vectors[4:8], "little")
    if not (8 <= appli.stat().st_size <= 0x7FC00 and
            reset_handler & 1 and 0x34000400 <= reset_handler < 0x34080000):
        raise ValueError("Appli must be linked with STM32N647XX_LRUN.ld.")

    run([
        signing_tool, "-bin", fsbl, "-s", "-nk", "-of", "0x80000000",
        "-t", "fsbl", "-o", fsbl_boot, "-hv", "2.3", "-align",
    ], check=True)

    boot_image = fsbl_boot.read_bytes()
    payload = fsbl.read_bytes()
    if not (boot_image.startswith(b"STM2") and
            boot_image[0x400:0x400 + len(payload)] == payload and
            len(boot_image) <= 0x40000):
        raise ValueError("Invalid FSBL boot image or image exceeds the primary boot slot.")


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("signing_tool", type=Path)
    args = parser.parse_args()

    try:
        images = Path(__file__).resolve().parents[2] / "build"
        images.mkdir(exist_ok=True)
        with TemporaryDirectory(prefix=".pack-", dir=images) as temp:
            staging = Path(temp)
            prepare_images(staging, args.signing_tool)
            for name in ("fsbl.bin", "appli.bin", "fsbl-boot.bin"):
                output = images / name
                # SigningTool marks the FSBL boot image read-only on Windows.
                if output.exists() and not output.stat().st_mode & S_IWUSR:
                    output.chmod(output.stat().st_mode | S_IWUSR)
                (staging / name).replace(output)
    except (OSError, ValueError, CalledProcessError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
