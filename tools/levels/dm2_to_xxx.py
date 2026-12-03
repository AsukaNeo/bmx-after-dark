"""Experiment: a Dave Mirra 2 level into BMX XXX's terms.
dm2_to_xxx.py <DM2 level dir> <out dir> <xxx scene>"""
import sys, os, struct, shutil
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))   # zaxis_port.py, from Aggro Royale
import zaxis_port as z
src, out, scene = sys.argv[1:4]
os.makedirs(out, exist_ok=True)

def mati(tag, body):
    # DM2 156 bytes -> AI/XXX 160: first stage's texture id at word 1; stages
    # rewritten AI's way (XXX's layout); surfaces stay (XXX numbers as DM2).
    if tag != b'MATI' or len(body) != 156: return None
    w = list(struct.unpack('<39I', body))
    for k in range(min(w[10], 4)):
        w[11 + 7 * k: 18 + 7 * k] = z.stage_dm2(w[11 + 7 * k: 18 + 7 * k])
    return struct.pack('<40I', w[0], w[15], *w[1:])

def leaf(tag, body):
    for f in (mati, z.tgih, z.tgci):
        r = f(tag, body)
        if r is not None: return r
    return None

def path(tag, body):
    if tag == b'SDPT' and len(body) == 100 and struct.unpack_from('<I', body, 4)[0] == z.SDPT_PATH:
        return body + b'\0\0\0\0'
    return None

XXX_KINDS = {0x005846BE, 0x01A62423, 0x020F5896, 0x0320F5B6, 0x037B56C5, 0x0422B9CE,
             0x0468D10E, 0x06E53984, 0x06E6932A, 0x0C136653, 0x0D9A3A22, 0x0E482A04}


def keep_known(chunks):
    """Data points of a kind no BMX XXX level has are dropped (some of AI's
    crash it as a ride starts)."""
    return [(t, b) for t, b in chunks
            if not (t == b'SDPT' and len(b) >= 8 and struct.unpack_from('<I', b, 4)[0] not in XXX_KINDS)]


files = {os.path.splitext(f)[1].upper(): f for f in os.listdir(src)}
for ext in ('.GEO', '.INS', '.DAT'):
    ch, tail = z.read_form(os.path.join(src, files[ext]))
    if ext == '.GEO': print("water", z.mark_water(ch, False))
    ch = z.drop(ch, {b'ZPVS'})
    if ext == '.DAT':
        ch = keep_known(ch)
    n = z.walk(ch, leaf) + (z.walk(ch, path) if ext == '.DAT' else 0)
    print(ext, n, "records")
    z.write_form(os.path.join(out, files[ext]), ch, tail)
shutil.copyfile(os.path.join(src, files['.TXR']), os.path.join(out, files['.TXR']))
shutil.copyfile(os.path.join(src, files['.ZIT']), os.path.join(out, scene + '.ZIT'))
print("done", sorted(os.listdir(out)))
