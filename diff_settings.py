"""asm-differ settings: tools/asm-differ/diff.py -mwo <function>

The images are the original executable (assets/disc/files/<exe>, written
by `make extract`) and the rebuilt one; the map gives each function's place
in them (the executable's 0x800-byte header is linked in, so the map's
offsets are the file's).  The version is the one asm/ is extracted for
(.version).  tools/fdiff.py is the lighter stand-in.
"""
from pathlib import Path

EXE = {"us": "SCUS_949.02", "eu": "SCES_010.23"}


def apply(config, args):
    root = Path(__file__).resolve().parent
    version_file = root / ".version"
    version = version_file.read_text().strip() if version_file.exists() else "us"
    exe = EXE[version]
    config["baseimg"] = f"assets/disc/files/{exe}"
    config["myimg"] = f"build/{version}/{exe}"
    config["mapfile"] = f"build/{version}/sr.{version}.map"
    config["source_directories"] = ["src", "include"]
    config["make_command"] = ["make", f"VERSION={version}"]
    config["arch"] = "mipsel"
    config["objdump_executable"] = "mips-linux-gnu-objdump"
