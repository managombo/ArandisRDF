import os
import stat

# Root folder to scan
# ROOT = "watdiv/watdiv.100K/code/"
ROOT = "watdiv/watdiv.10M/code/"

# Folder to exclude
EXCLUDE_FOLDERS = ["other", "main", "log"]

# Output .sh filename
# OUTPUT_FILE = "watdiv/watdiv.100K/code/main/run_all_scripts.sh"
OUTPUT_FILE = "watdiv/watdiv.10M/code/main/run_all_scripts.sh"


def get_sorted_python_commands(root):
    files = []

    for dirpath, dirnames, filenames in os.walk(root):

        # Exclude the folder "other"
        dirnames[:] = [d for d in dirnames if d not in EXCLUDE_FOLDERS]

        for f in filenames:
            if f.endswith(".py"):
                files.append(os.path.join(dirpath, f))

    files.sort()
    return [f"python3 \"{path}\"" for path in files]


if __name__ == "__main__":
    commands = get_sorted_python_commands(ROOT)

    with open(OUTPUT_FILE, "w", encoding="utf-8") as f:
        f.write("#!/bin/bash\n\n")
        f.write('OUTPUT_FILE="watdiv/watdiv.10M/code/log/scripts_execution_times.txt"\n\n')
        f.write("# Clear previous output\n")
        f.write('> \"$OUTPUT_FILE\"\n\n')

        # High-precision measure_time function (with milliseconds)
        f.write("measure_time () {\n")
        f.write("    CMD=\"$1\"\n")
        f.write("    START=$(date +%s.%N)\n\n")
        f.write("    eval \"$CMD\"\n\n")
        f.write("    END=$(date +%s.%N)\n")
        f.write("    DURATION=$(echo \"$END - $START\" | bc)\n\n")
        f.write("    # Convert seconds → h, m, s, ms\n")
        # f.write("    ms=$(printf \"%.0f\" \"$(echo \\\"$DURATION * 1000\\\" | bc)\")\n")
        # f.write("    ms=$(printf \"%.0f\" \"$(echo \\\"$DURATION * 1000\\\" | bc)\")\n")
        f.write("    ms=$(echo \"$DURATION * 1000\" | bc | cut -d. -f1)\n")
        

        f.write("    hours=$(( ms / 3600000 ))\n")
        f.write("    minutes=$(( (ms % 3600000) / 60000 ))\n")
        f.write("    seconds=$(( (ms % 60000) / 1000 ))\n")
        f.write("    millis=$(( ms % 1000 ))\n\n")
        f.write("    HMSMS=$(printf \"%02dh %02dm %02ds %03dms\" \"$hours\" \"$minutes\" \"$seconds\" \"$millis\")\n\n")
        f.write("    echo \"$CMD : $HMSMS (${DURATION}s)\" >> \"$OUTPUT_FILE\"\n")
        f.write("}\n\n")

        # Insert measure_time lines
        for cmd in commands:
            f.write(f"measure_time '{cmd}'\n")

    # Make script executable
    st = os.stat(OUTPUT_FILE)
    os.chmod(OUTPUT_FILE, st.st_mode | stat.S_IEXEC)

    print(f"Executable script created: {OUTPUT_FILE}")
    print(f"Commands included: {len(commands)}")
