import os, re, sys

build = os.path.abspath(sys.argv[1])
out   = sys.argv[2]

ninja = os.path.join(build, "build.ninja")
libs_file = os.path.join(out, "furengine-libs.txt")

with open(ninja, encoding="utf-8", errors="replace") as f:
    text = f.read()

m = re.search(r"^build furnace\.js:.*?\n(?:\s+\S.*\n)*?\s+LINK_LIBRARIES = (.*)$",
              text, re.MULTILINE)
if not m:
    sys.stderr.write("ERRO: LINK_LIBRARIES não encontrado\n")
    sys.exit(1)

libs = []
for item in m.group(1).split():
    if item.endswith(".a"):
        pos = item.find("extern/")
        if pos >= 0:
            libs.append(f"{out}/{item[pos:]}")
        else:
            libs.append(f"{out}/{os.path.basename(item)}")
    elif item.startswith("-"):
        libs.append(item)

with open(libs_file, "w") as f:
    f.write("\n".join(libs) + "\n")

print(f"Gerado {libs_file} com {len(libs)} entradas")
