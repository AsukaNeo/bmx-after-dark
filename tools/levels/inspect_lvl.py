import sys, os, struct, collections, glob
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))   # zaxis_port.py, from Aggro Royale
import zaxis_port as z
def stats(path):
    ch, tail = z.read_form(path)
    ch = z.unwrap_lzo(ch)
    top = collections.Counter(t.decode() for t, b in ch)
    sizes = collections.defaultdict(collections.Counter)
    def fn(tag, body):
        t = tag.decode()
        if t in ("MATI", "TGIH"): sizes[t][len(body)] += 1
        if t == "SDPT":
            typ = struct.unpack_from("<I", body, 4)[0]
            sizes["SDPT %08X" % typ][len(body)] += 1
        return None
    z.walk(ch, fn)
    return top, sizes
def lvl(d):
    out = {}
    for f in sorted(os.listdir(d)):
        ext = f.rsplit(".", 1)[-1].upper()
        if ext in ("GEO", "TXR", "INS", "DAT", "ZIT", "ZIX"):
            try: out[ext] = stats(os.path.join(d, f))
            except Exception as e: out[ext] = ("ERR %s" % e, {})
    return out
a = lvl(sys.argv[1]); b = lvl(sys.argv[2])
for ext in sorted(set(a) | set(b)):
    print("=====", ext)
    ta, sa = a.get(ext, ({}, {})); tb, sb = b.get(ext, ({}, {}))
    if isinstance(ta, str) or isinstance(tb, str): print(" ", ta if isinstance(ta,str) else "", tb if isinstance(tb,str) else ""); 
    if isinstance(ta, dict) and isinstance(tb, dict):
        for t in sorted(set(ta) | set(tb)): print("  %-5s AI %5s  XXX %5s" % (t, ta.get(t, "-"), tb.get(t, "-")))
    for k in sorted(set(sa) | set(sb)):
        print("  rec %-14s AI %s  XXX %s" % (k, dict(sa.get(k, {})), dict(sb.get(k, {}))))
