"""threads_cpu.py [exe name] [seconds] - each thread's CPU use over a window,
busiest first: how much headroom a running game has, per thread."""
import ctypes, ctypes.wintypes as w, sys, time, subprocess
exe = sys.argv[1] if len(sys.argv) > 1 else "bmx_after_dark.exe"
secs = float(sys.argv[2]) if len(sys.argv) > 2 else 5.0
k = ctypes.WinDLL("kernel32")
o = subprocess.run(["tasklist", "/FI", "IMAGENAME eq " + exe, "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
pid = int(o.split('","')[1])
class TE(ctypes.Structure):
    _fields_ = [("dwSize", w.DWORD), ("cntUsage", w.DWORD), ("th32ThreadID", w.DWORD),
                ("th32OwnerProcessID", w.DWORD), ("tpBasePri", w.LONG), ("tpDeltaPri", w.LONG), ("dwFlags", w.DWORD)]
def tids():
    snap = k.CreateToolhelp32Snapshot(4, 0); te = TE(); te.dwSize = ctypes.sizeof(TE); out = []
    if k.Thread32First(snap, ctypes.byref(te)):
        while True:
            if te.th32OwnerProcessID == pid: out.append(te.th32ThreadID)
            if not k.Thread32Next(snap, ctypes.byref(te)): break
    k.CloseHandle(snap); return out
k.OpenThread.restype = w.HANDLE
def times():
    t = {}
    for tid in tids():
        h = k.OpenThread(0x0800, False, tid)            # THREAD_QUERY_LIMITED_INFORMATION
        if not h: continue
        c, e, kt, ut = w.FILETIME(), w.FILETIME(), w.FILETIME(), w.FILETIME()
        if k.GetThreadTimes(h, ctypes.byref(c), ctypes.byref(e), ctypes.byref(kt), ctypes.byref(ut)):
            f = lambda x: (x.dwHighDateTime << 32) | x.dwLowDateTime
            t[tid] = f(kt) + f(ut)
        k.CloseHandle(h)
    return t
a = times(); time.sleep(secs); b = times()
use = sorted(((b[t] - a.get(t, 0)) / (secs * 1e7) * 100, t) for t in b)[::-1]
print("total %.0f%% of one core; busiest threads:" % sum(u for u, _ in use))
for u, t in use[:8]: print("  tid %6d  %5.1f%%" % (t, u))
