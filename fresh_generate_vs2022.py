import subprocess

p = subprocess.Popen(["start", "cmd", "/k", "cmake", "--fresh", "-G", "Visual Studio 17 2022", "-A", "x64", "-B", "build_ms/"], shell=True)
p.wait()
