import os
import stat

# Root folder to scan
ROOT = "watdiv/watdiv.100K/code"

# Folder to exclude
EXCLUDE_FOLDER = "other"

# Output script file
OUTPUT_FILE = "watdiv/watdiv.100K/code/other/run_all.sh"


def get_sorted_python_commands(root):
    files = []

    for dirpath, dirnames, filenames in os.walk(root):

        # Exclude the "other" folder anywhere
        dirnames[:] = [d for d in dirnames if d != EXCLUDE_FOLDER]

        for f in filenames:
            if f.endswith(".py"):
                files.append(os.path.join(dirpath, f))

    files.sort()
    return [f"python3 \"{path}\"" for path in files]


if __name__ == "__main__":
    commands = get_sorted_python_commands(ROOT)

    # Write output script
    with open(OUTPUT_FILE, "w", encoding="utf-8") as f:
        f.write("#!/bin/bash\n\n")
        for cmd in commands:
            f.write(cmd + "\n")

    # Make script executable
    st = os.stat(OUTPUT_FILE)
    os.chmod(OUTPUT_FILE, st.st_mode | stat.S_IEXEC)

    print(f"Executable script created: {OUTPUT_FILE}")
    print(f"Commands included: {len(commands)}")
