"""Run the exe of link.py under the debugger and say where it stops.

    python -I tools/run.py [--seconds=N] [--shots=N] [ARGUMENTS OF THE GAME...]

Runs in build/exe/run, which needs a copy of the game data. Without arguments: -window. Prints the debug output and, after a crash, the registers
and the call stack with the names of our functions and their files. Pictures of the window: build/exe/shot_N.png. Ends the game after N seconds (30).
"""
import bisect, ctypes, pathlib, re, shutil, struct, subprocess, sys, time, zlib
from ctypes import wintypes as W

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT, RUN = ROOT / "build/exe", ROOT / "build/exe/run"
CDB = r"C:\Program Files (x86)\Windows Kits\10\Debuggers\x86\cdb.exe"
user, gdi = ctypes.WinDLL("user32"), ctypes.WinDLL("gdi32")
for dll, name, result, args in (
        (user, "GetWindowDC", W.HDC, [W.HWND]), (user, "ReleaseDC", ctypes.c_int, [W.HWND, W.HDC]), (user, "PrintWindow", W.BOOL, [W.HWND, W.HDC, W.UINT]),
        (gdi, "CreateCompatibleDC", W.HDC, [W.HDC]), (gdi, "CreateCompatibleBitmap", W.HBITMAP, [W.HDC, ctypes.c_int, ctypes.c_int]),
        (gdi, "SelectObject", W.HGDIOBJ, [W.HDC, W.HGDIOBJ]), (gdi, "DeleteObject", W.BOOL, [W.HGDIOBJ]), (gdi, "DeleteDC", W.BOOL, [W.HDC]),
        (gdi, "GetDIBits", ctypes.c_int, [W.HDC, W.HBITMAP, W.UINT, W.UINT, ctypes.c_void_p, ctypes.c_void_p, W.UINT])):
    f = getattr(dll, name)
    f.restype, f.argtypes = result, args


def symbols():
    """Addresses, names and files of the map."""
    found = []
    for line in (OUT / "mc2_ours.map").read_text(errors="replace").splitlines():
        m = re.match(r"\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+(?:f\s+)?(?:i\s+)?(\S+)", line)
        if m:
            found.append((int(m[2], 16), m[1], m[3]))
    return sorted(found)


def window(pid):
    found = []

    @ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
    def each(hwnd, _):
        owner = W.DWORD()
        user.GetWindowThreadProcessId(W.HWND(hwnd), ctypes.byref(owner))
        rect = W.RECT()
        user.GetClientRect(W.HWND(hwnd), ctypes.byref(rect))
        if owner.value == pid and user.IsWindowVisible(W.HWND(hwnd)) and rect.right > 100:
            found.append(hwnd)
        return True
    user.EnumWindows(each, 0)
    return found


def shot(hwnd, path):
    """A picture of this window only."""
    rect = W.RECT()
    user.GetWindowRect(W.HWND(hwnd), ctypes.byref(rect))
    w, h = rect.right - rect.left, rect.bottom - rect.top
    dc = user.GetWindowDC(hwnd)
    mem, bitmap = gdi.CreateCompatibleDC(dc), gdi.CreateCompatibleBitmap(dc, w, h)
    old = gdi.SelectObject(mem, bitmap)
    user.PrintWindow(hwnd, mem, 2)
    data, info = ctypes.create_string_buffer(w * h * 4), struct.pack("<IiiHHIIiiII", 40, w, -h, 1, 32, 0, 0, 0, 0, 0, 0) + bytes(12)
    gdi.SelectObject(mem, old)
    gdi.GetDIBits(mem, bitmap, 0, h, data, ctypes.create_string_buffer(info, len(info)), 0)
    gdi.DeleteObject(bitmap), gdi.DeleteDC(mem), user.ReleaseDC(hwnd, dc)
    raw, rows = data.raw, bytearray()
    for y in range(h):
        row = raw[y * w * 4:(y + 1) * w * 4]
        line = bytearray(w * 3)
        line[0::3], line[1::3], line[2::3] = row[2::4], row[1::4], row[0::4]
        rows += b"\0" + line
    chunk = lambda kind, body: struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(bytes(rows), 6)) + chunk(b"IEND", b""))


def game_pid(debugger):
    """The process that the debugger has started, no other one of the same name."""
    done = subprocess.run(["powershell", "-NoProfile", "-Command", f"(Get-CimInstance Win32_Process -Filter 'ParentProcessId={debugger}').ProcessId"],
                          capture_output=True, text=True).stdout.split()
    return int(done[0]) if done else 0


def main():
    user.SetProcessDPIAware()
    args, seconds, shots = [], 30, 1
    for a in sys.argv[1:]:
        if a.startswith("--seconds="):
            seconds = int(a[10:])
        elif a.startswith("--shots="):
            shots = int(a[8:])
        else:
            args.append(a)
    shutil.copy(OUT / "mc2_ours.exe", RUN / "mc2_ours.exe")
    log = OUT / "run.txt"
    with open(log, "w") as f:
        p = subprocess.Popen([CDB, "-g", "-G", "-hd", "-c", ".echo STOPPED; .lastevent; r; kb 50; dds esp L100; q", str(RUN / "mc2_ours.exe"), *(args or ["-window"])],
                             cwd=RUN, stdout=f, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL)
        start, pid, taken = time.time(), 0, 0
        while p.poll() is None and time.time() - start < seconds:
            time.sleep(0.25)
            pid = pid or game_pid(p.pid)
            if pid and taken < shots and time.time() - start > seconds * (taken + 1) / (shots + 1):
                taken += 1
                for hwnd in window(pid)[:1]:
                    shot(hwnd, OUT / f"shot_{taken}.png")
        running = p.poll() is None
        if running:
            if pid:
                subprocess.run(["taskkill", "/F", "/PID", str(pid)], capture_output=True)
            p.kill()
    table = symbols()
    starts = [t[0] for t in table]

    def name(m):
        va = int(m[0], 16)
        if not starts[0] <= va < starts[-1] + 0x1000:
            return m[0]
        at = table[bisect.bisect_right(starts, va) - 1]
        return f"{m[0]}<{at[1]}+{va - at[0]:X} {at[2].split(':')[-1]}>"
    text = log.read_text(errors="replace")
    head, _, stop = text.partition("STOPPED\n")
    print("\n".join(l for l in head.splitlines() if not re.match(r"ModLoad|NatVis|\s+(Extension|Use|Allow|NonInter|Enable|--)|>>>|\.$|Response|Deferred|Microsoft|Copyright|\*|CommandLine|Symbol|Executable|\s*$", l))[-6000:])
    if stop:
        text = re.sub(r"\b00[4-9a-f][0-9a-f]{5}\b", name, stop)
        # of the words on the stack only those that can be return addresses
        print("STOPPED\n" + "\n".join(l for l in text.splitlines() if not re.match(r"[0-9a-f]{8}  ", l) or ("<?" in l and "@@3" not in l and "??_C" not in l))[:7000])
    print(f"still running after {seconds} s, ended it" if running else f"ended by itself after {time.time() - start:.0f} s")


if __name__ == "__main__":
    main()
