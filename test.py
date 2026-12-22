"""Run after preparation from a Visual Studio x64 developer shell."""
from pathlib import Path
import subprocess
subprocess.run(['cl','/nologo','/O2','/std:c++17','/EHsc','/I.','../../test.cpp','/Fecheck.exe'],cwd='build/pin',check=True)
subprocess.run([str(Path('build/pin/check.exe').resolve())], cwd='build/pin',check=True)
