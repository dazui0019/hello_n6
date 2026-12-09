"""Repack an STM32N6 external loader for OpenOCD's stldr driver."""

from argparse import ArgumentParser
from pathlib import Path
from struct import Struct, error as StructError
from tempfile import TemporaryDirectory


ELF_HEADER = Struct("<16sHHIIIIIHHHHHH")
PROGRAM_HEADER = Struct("<8I")
SECTION_HEADER = Struct("<10I")
SYMBOL = Struct("<IIIBBH")
PT_LOAD, PF_X = 1, 1
SHF_ALLOC, SHF_EXECINSTR = 2, 4


def require(condition, message):
    if not condition:
        raise ValueError(message)


def read_table(layout, image, offset, entry_size, count):
    require(entry_size == layout.size and offset + entry_size * count <= len(image),
            "Invalid ELF table.")
    return [list(layout.unpack_from(image, offset + i * entry_size)) for i in range(count)]


def repack(original):
    image = bytearray(original)
    header = ELF_HEADER.unpack_from(image)
    ident, elf_type, machine = header[:3]
    require(ident[:6] == b"\x7fELF\x01\x01" and (elf_type, machine) == (2, 40),
            "Expected a little-endian ARM ELF32 executable.")

    program_offset, section_offset = header[5:7]
    program_size, program_count, section_size, section_count, names_index = header[9:14]
    programs = read_table(PROGRAM_HEADER, image, program_offset, program_size, program_count)
    sections = read_table(SECTION_HEADER, image, section_offset, section_size, section_count)
    name_table = sections[names_index]
    names = bytes(image[name_table[4]:name_table[4] + name_table[5]])
    section_names = [names[s[0]:].split(b"\0", 1)[0] for s in sections]

    loads = [i for i, program in enumerate(programs) if program[0] == PT_LOAD]
    executable = [i for i in loads if programs[i][6] & PF_X]
    require(len(loads) == 2 and len(executable) == 1,
            "Expected one executable PT_LOAD and a second PT_LOAD for StorageInfo.")
    load_index = executable[0]
    run = programs[load_index]
    storage = programs[next(i for i in loads if i != load_index)]
    _, load_offset, start, physical, file_size, memory_size, _, alignment = run
    end = start + memory_size
    require(start == physical and 0 < file_size <= memory_size <= 1024 * 1024
            and load_offset + file_size <= len(image), "Invalid loader RAM image.")
    require(alignment > 0 and alignment & (alignment - 1) == 0,
            "Invalid load alignment.")

    text_index = section_names.index(b".text")
    info_index = section_names.index(b".stm32_device_info")
    info = sections[info_index]
    require(info[2] & SHF_ALLOC and not info[2] & SHF_EXECINSTR
            and (info[3], info[4], info[5]) == (storage[2], storage[1], storage[4])
            and storage[4] == storage[5] and storage[1] + storage[4] <= len(image)
            and start + file_size <= info[3] <= info[3] + info[5] <= end,
            "Unexpected StorageInfo placement.")

    removed = set()
    for index, section in enumerate(sections):
        if not section[2] & SHF_ALLOC or index in (info_index, text_index):
            continue
        require(start <= section[3] and section[3] + section[5] <= end,
                "An allocated section lies outside the loader RAM image.")
        removed.add(index)
    require(section_names.index(b".gnu.sgstubs") in removed,
            "Expected .gnu.sgstubs in the loader RAM image.")

    # The executable segment contains the original code and initialized data.
    # Fill the memory-only tail, and preserve StorageInfo where its mapping overlaps.
    data = bytearray(memory_size)
    data[:file_size] = image[load_offset:load_offset + file_size]
    info_offset = info[3] - start
    data[info_offset:info_offset + info[5]] = image[info[4]:info[4] + info[5]]
    packed_offset = len(image) + (start - len(image)) % alignment
    image.extend(bytes(packed_offset - len(image)))
    image.extend(data)

    run[1], run[4] = packed_offset, memory_size
    PROGRAM_HEADER.pack_into(image, program_offset + load_index * program_size, *run)
    text = sections[text_index]
    text[3:6] = [start, packed_offset, memory_size]
    text[8] = min(text[8], 4)
    SECTION_HEADER.pack_into(image, section_offset + text_index * section_size, *text)

    for section in sections:
        if section[1] != 2:  # SHT_SYMTAB
            continue
        require(section[9] == SYMBOL.size and section[5] % SYMBOL.size == 0
                and section[4] + section[5] <= len(original), "Invalid symbol table.")
        for offset in range(section[4], section[4] + section[5], SYMBOL.size):
            symbol = list(SYMBOL.unpack_from(image, offset))
            if symbol[-1] in removed:
                symbol[-1] = text_index
                SYMBOL.pack_into(image, offset, *symbol)

    for index in removed:
        SECTION_HEADER.pack_into(image, section_offset + index * section_size, *([0] * 10))
    return image


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path, help="Original loader ELF or .stldr file")
    parser.add_argument("output", type=Path, help="Output .stldr file for OpenOCD")
    parser.add_argument("--overwrite", action="store_true", help="Replace an existing output file")
    args = parser.parse_args()
    try:
        require(args.input.resolve() != args.output.resolve(),
                "Input and output must be different files.")
        packed = repack(args.input.read_bytes())
        if args.overwrite:
            with TemporaryDirectory(prefix=".stldr-", dir=args.output.parent) as directory:
                staged = Path(directory) / args.output.name
                staged.write_bytes(packed)
                staged.replace(args.output)
        else:
            with args.output.open("xb") as output:
                output.write(packed)
    except (OSError, StructError, IndexError, ValueError) as error:
        parser.exit(1, f"{error}\n")
    print(args.output.resolve())


if __name__ == "__main__":
    main()

