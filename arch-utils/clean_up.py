import glob
for f in glob.glob("utility_*.h") + glob.glob("utility_*.c"):
    with open(f, "r") as file:
        content = file.read()
    content = content.replace("runepkg", "utility")
    content = content.replace("RUNEPKG", "UTILITY")

    # Do targeted bool replacements to avoid breaking words like "boolean"
    import re
    content = re.sub(r'\bbool\b', 'int', content)
    content = re.sub(r'\btrue\b', '1', content)
    content = re.sub(r'\bfalse\b', '0', content)

    # Clean up broken typedefs
    lines = content.split("\n")
    new_lines = []
    for line in lines:
        parts = line.split()
        if "typedef" in line and len(parts) >= 3 and parts[-1].strip(";") == parts[-2]:
            continue
        if "#define UTILITY_MATTER_OK UTILITY_MATTER_OK" in line:
            continue
        if "#define UTILITY_ENTRY_" in line and " UTILITY_ENTRY_" in line:
            continue
        new_lines.append(line)

    out = "\n".join(new_lines)
    out = out.replace("    UTILITY_MODE_HOST   = 0,\n    UTILITY_MODE_TARGET = 1,\n    UTILITY_MODE_HOST   = 0,\n    UTILITY_MODE_TARGET = 1", "    UTILITY_MODE_HOST   = 0,\n    UTILITY_MODE_TARGET = 1")

    with open(f, "w") as file:
        file.write(out)
