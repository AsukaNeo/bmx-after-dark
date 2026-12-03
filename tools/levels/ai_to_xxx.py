"""Experiment: an Aggressive Inline level into BMX XXX's terms.
ai_to_xxx.py <AI level dir> <base> <out dir> <xxx scene>  (e.g. MOVIE Movie out CHL_MULY)"""
import sys, os, struct, shutil
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))   # zaxis_port.py, from Aggro Royale
import zaxis_port as z
src, base, out, scene = sys.argv[1:5]
os.makedirs(out, exist_ok=True)
# The player's BMX XXX levels (for the PLAYERONE template): BAD_XXX_LEVELS, as
# build_mod.py sets it, else the checkout's game folder.
X = os.environ.get("BAD_XXX_LEVELS") or os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "game", "media", "assets", "levels")

# AI surface -> BMX numbering (BMX: 0 general, 1 metal, 2 wood, 3 sheet metal,
# 4 brick, 5 grass, 6 water, 7 shallow/snow ...).
SURF = {0: 0, 1: 2, 2: 1, 3: 3, 4: 5, 5: 6, 0xA: 4, 0xD: 0}
FACE = {0: 0, 1: 1, 2: 2, 3: 3, 0xD: 0}

def geo_leaf(tag, body):
    if tag == b'MATI' and len(body) == 160:
        w = list(struct.unpack('<40I', body)); w[7] = SURF.get(w[7], 0)
        return struct.pack('<40I', *w)
    if tag in (b'TGFE', b'TGFT') and len(body) >= 8:
        head, entries = struct.unpack_from('<II', body, 0)
        kind, width, count = head & 0xF, (head >> 4) & 0x3FF, head >> 14
        if width not in (24, 28): return None
        new_w = 8 if tag == b'TGFE' else 12
        start = 8 + ((2 * entries + 15) & ~15)
        o = bytearray(body[:start]); struct.pack_into('<I', o, 0, kind | (new_w << 4) | (count << 14))
        for r in range(count):
            rec = body[start + r * width: start + (r + 1) * width]
            h = struct.unpack_from('<I', rec, 0)[0]
            if tag == b'TGFE':
                o += struct.pack('<II', h, struct.unpack_from('<I', rec, 8)[0])
            else:
                t = struct.unpack_from('<I', rec, 12)[0]
                t = FACE.get(t, 0)
                o += struct.pack('<IIBBBB', h, 0, t, 0x32, 0, 0)
        return bytes(o)
    return None

def dat_leaf(tag, body):
    if tag != b'SDPT' or len(body) < 0x2C: return None
    kind = struct.unpack_from('<I', body, 4)[0]
    if kind == z.SDPT_ENV and len(body) == 72:
        near, fogs, fogend, far = struct.unpack_from('<4f', body, 56)
        return body[:56] + struct.pack('<2f', fogs, fogend)
    if kind == z.SDPT_PATH and len(body) == 80:
        links = list(struct.unpack_from('<6I', body, 56))
        return body[:56] + struct.pack('<11I', *(links + [0] * 5)) + struct.pack('<I', 0)
    return None

def find_ai_start(ins):
    for tag, body in ins:
        if tag != b'TGIN': continue
        for t, b in body:
            if t == b'TGIH' and struct.unpack_from('<I', b, 60)[0] == z.START_GEO:
                y, x, zz, w = struct.unpack_from('<4f', b, 8)
                return struct.unpack_from('<3f', b, 24), (x, y, zz, w)
    return None

def spawn_template():
    ch, _ = z.read_form(rf"{X}\CHL_MULY\CHL_MULY.DAT"); ch = z.unwrap_lzo(ch)
    want = z.name_hash('PLAYERONE')
    for t, b in ch:
        if t == b'SDPT' and struct.unpack_from('<II', b, 4) == (z.SDPT_SPAWN, want):
            return b

XXX_KINDS = {0x005846BE, 0x01A62423, 0x020F5896, 0x0320F5B6, 0x037B56C5, 0x0422B9CE,
             0x0468D10E, 0x06E53984, 0x06E6932A, 0x0C136653, 0x0D9A3A22, 0x0E482A04}


def keep_known(chunks):
    """Data points of a kind no BMX XXX level has are dropped (some of AI's
    crash it as a ride starts)."""
    return [(t, b) for t, b in chunks
            if not (t == b'SDPT' and len(b) >= 8 and struct.unpack_from('<I', b, 4)[0] not in XXX_KINDS)]


files = {os.path.splitext(f)[1].upper(): f for f in os.listdir(src)}
geo, tail = z.read_form(os.path.join(src, files['.GEO']))
print("GEO", z.walk(geo, geo_leaf), "records changed")
z.write_form(os.path.join(out, files['.GEO']), geo)
ins, _ = z.read_form(os.path.join(src, files['.INS']))
shutil.copyfile(os.path.join(src, files['.INS']), os.path.join(out, files['.INS']))
dat, _ = z.read_form(os.path.join(src, files['.DAT']))
print("DAT", z.walk(dat, dat_leaf), "records changed")
dat = keep_known(dat)
st = find_ai_start(ins)
if st:
    pos, rot = st
    sp = bytearray(spawn_template())
    struct.pack_into('<3f', sp, 0x10, *pos); struct.pack_into('<4f', sp, 0x1C, *rot)
    dat.append((b'SDPT', bytes(sp))); print("PLAYERONE at", pos)
z.write_form(os.path.join(out, files['.DAT']), dat)
shutil.copyfile(os.path.join(src, files['.TXR']), os.path.join(out, files['.TXR']))
shutil.copyfile(os.path.join(src, files['.ZIT']), os.path.join(out, scene + '.ZIT'))
print("done ->", out)
