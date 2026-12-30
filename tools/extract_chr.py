import sys

def main():
    if len(sys.argv) < 3:
        sys.exit(1)

    with open(sys.argv[1], "rb") as f:
        data = f.read()

    prg_banks = data[4] if len(data) > 4 else 1
    chr_offset = 16 + (prg_banks * 16384)
    chr_data = data[chr_offset:chr_offset + 8192]

    if len(chr_data) < 8192:
        chr_data = chr_data + bytes(8192 - len(chr_data))

    with open(sys.argv[2], "w") as out:
        out.write("#ifndef CHR_DATA_H\n#define CHR_DATA_H\n\n")
        out.write("#include <stdint.h>\n\n")
        out.write("static const uint8_t CHR_ROM[8192] = {\n")
        for i in range(0, len(chr_data), 16):
            chunk = ", ".join(f"0x{b:02X}" for b in chr_data[i:i+16])
            out.write(f"    {chunk},\n")
        out.write("};\n\n#endif\n")

if __name__ == "__main__":
    main()
