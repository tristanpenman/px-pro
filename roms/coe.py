import pathlib
import sys

bin_path = pathlib.Path(sys.argv[1])
out_path = pathlib.Path(sys.argv[2])

data = bin_path.read_bytes()
hex_bytes = [f"{b:02X}" for b in data]

coe = (
    "memory_initialization_radix=16;\n"
    "memory_initialization_vector=\n"
    + ",\n".join(hex_bytes)
    + ";\n"
)

out_path.write_text(coe)
