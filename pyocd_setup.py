# UNTESTED script to automatically install pyocd and supporting files
# if not alread present. Use this and change platforio.ini to call this
# if we have to fall back to SWD programming to avoid disconnecting and
# reconnecting the board after each debug session. Several reasons I'm not
# going this route immediately:
# 1) It requires a manual command to re-flash the chip.
# 2) Students will have to remember to rebuild their code after each change,
#    because that won' happen automatically when starting a debug session
# 3) The students may still need to press the reset button after re-flashing
#    because the code may have already passed breakpoints and prints by
#    the time the debugger attaches. Pressing the reset button restarts
#    the code from scratch.
# See notes at the end, for other steps and info.
#
# VB - 2026/10/24
#

Import("env")
from SCons.Script import COMMAND_LINE_TARGETS
import subprocess

PY = env.subst("$PYTHONEXE")
TARGET = "r7fa4m1ab"

def pyocd(*args):
    return subprocess.run([PY, "-m", "pyocd", *args],
                          capture_output=True, text=True)

def fail(msg):
    print("\n*** SETUP PROBLEM: " + msg + "\n")
    env.Exit(1)

if "upload" in COMMAND_LINE_TARGETS:
    if pyocd("--version").returncode != 0:
        print("Installing pyOCD (one time)...")
        r = subprocess.run([PY, "-m", "pip", "install", "pyocd"],
                           capture_output=True, text=True)
        if r.returncode != 0:
            fail("could not install pyOCD. Check your internet connection.\n" + r.stderr[-500:])

    if TARGET not in pyocd("list", "--targets").stdout.lower():
        print("Installing the RA4M1 chip pack (one time, large download)...")
        r = pyocd("pack", "install", TARGET)
        if r.returncode != 0:
            fail("could not install the chip pack. Check your internet connection.\n" + r.stderr[-500:])

    '''
    From claude, this needs to be tested before releasing to students:

    The probe check at the end matches on text I’m guessing at. 
    Run pyocd list once and replace those strings with something 
    from your board’s actual line, such as its name.
    '''
    if "cmsis-dap" not in pyocd("list").stdout.lower() and "uno" not in pyocd("list").stdout.lower():
        fail("no debug probe found. Is the board plugged in? Try another cable or USB port.")


'''
From the text of the Claude Chat:

Good news on the stuck-state flash. Your worry about student setup is fair, and it can 
be mostly automated: an extra_scripts file can install pyOCD into PlatformIO’s own Python, 
install the chip pack, and check that the probe is visible. It runs only when someone 
uploads, and it prints plain-English messages when something is missing, so students 
never use pip themselves. I haven’t tested this script, so run it on a clean machine, 
or after uninstalling pyOCD, before handing it out.
'''
