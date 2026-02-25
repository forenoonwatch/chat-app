import subprocess
import os
import glob
import sys
import ctypes, sys

def is_admin():
    try:
        return ctypes.windll.shell32.IsUserAnAdmin()
    except:
        return False

if is_admin():
    subprocess.run(["cmake", "-G", "Visual Studio 17 2022", "-A", "x64", "-B", "build_ms/"], stdout=sys.stdout)

    for solution in glob.glob("build_ms/*.sln"):
        print("Creating symlink for " + solution)
        os.symlink(solution, os.path.basename(solution))

else:
    # Re-run the program with admin rights
    ctypes.windll.shell32.ShellExecuteW(None, "runas", sys.executable, " ".join(sys.argv), None, 1)
