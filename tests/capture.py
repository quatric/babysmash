"""Run a macOS emulator and screenshot its window every second or so.

The app is started through `open -n -F` (a fresh instance, no window restoring) and found
by the unique file path on its command line, so other running copies are left alone.
A plain binary path is run directly instead.
Needs screen recording permission for the terminal.
"""

import os
import shutil
import signal
import subprocess
import sys
import time

# the window ids of one process, biggest first
WINDOW_LIST = """import CoreGraphics
let pid = Int(CommandLine.arguments[1])!
let all = CGWindowListCopyWindowInfo([.optionOnScreenOnly], kCGNullWindowID) as! [[String: Any]]
func area(_ w: [String: Any]) -> Double {
    let b = w["kCGWindowBounds"] as! [String: Any]
    return (b["Width"] as! Double) * (b["Height"] as! Double)
}
for w in all.filter({ ($0["kCGWindowOwnerPID"] as? Int) == pid }).sorted(by: { area($0) > area($1) }) {
    print(w["kCGWindowNumber"]!)
}
"""


def fresh_dir(out):
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)


def capture(app, args, marker, out, seconds):
    """Screenshot `app` run with `args` into out/tSSS.S.png; `marker` is one of the args."""
    helper = os.path.join(out, "windows")
    with open(helper + ".swift", "w") as f:
        f.write(WINDOW_LIST)
    subprocess.run(["swiftc", "-o", helper, helper + ".swift"], check=True)
    if app.endswith(".app"):
        subprocess.run(["open", "-n", "-F", "-a", app, "--args", *args], check=True, timeout=90)
        time.sleep(2)
        found = subprocess.run(["pgrep", "-f", marker], capture_output=True, text=True).stdout.split()
        if not found:
            sys.exit("FAIL %s did not start" % app)
        pid = int(found[0])
    else:  # an emulator binary, run directly
        log = open(os.path.join(out, "emulator.log"), "w")
        pid = subprocess.Popen([app, *args], stdout=log, stderr=subprocess.STDOUT).pid
    shots = 0
    try:
        start = time.time()
        while time.time() - start < seconds:
            ids = subprocess.run([helper, str(pid)], capture_output=True, text=True).stdout.split()
            if ids:
                name = os.path.join(out, "t%05.1f.png" % (time.time() - start))
                if subprocess.run(["screencapture", "-x", "-o", "-l" + ids[0], name]).returncode == 0:
                    shots += 1
            else:
                if subprocess.run(["kill", "-0", str(pid)], capture_output=True).returncode != 0:
                    break  # the emulator closed
            time.sleep(0.5)
    finally:
        try:
            os.kill(pid, signal.SIGTERM)
            time.sleep(3)
            os.kill(pid, signal.SIGKILL)
        except ProcessLookupError:
            pass
    print("%d screenshots in %s" % (shots, out))
    if not shots:
        sys.exit("FAIL no screenshots")
