"""build_mod.py -- the imported-levels mod, from the player's own discs.

    py -3 tools/levels/build_mod.py --xxx <BMX XXX folder> [--ai <AI folder>]
                                    [--dm2 <BMX 2 folder>] [--out mods/imported-levels]
                                    [--only FOLDER,...]

Each level is converted (ai_to_xxx.py, dm2_to_xxx.py) into
<out>/media/assets/levels/<FOLDER>/, with the files every BMX XXX level has
that the other games lack (anims, cutscene, models: Rampage's, the smallest;
an objectives file with none in it). <out>/media/Scene.txt is BMX XXX's own
with a "local.<FOLDER>" scene added for each, and <out>/levels.txt names them
for the level select (recomp_manual.c). Nothing of either game is changed.
"""
import argparse, os, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
# (game, source folder, our folder, name on the level select)
LEVELS = [
    ('ai', 'MOVIE', 'AI_MOVIE', 'MOVIE LOT (AI)'),
    ('ai', 'INDUST', 'AI_INDUST', 'INDUSTRIAL (AI)'),
    ('ai', 'CIVIC', 'AI_CIVIC', 'CIVIC CENTER (AI)'),
    ('ai', 'BRDWLK', 'AI_BRDWLK', 'BOARDWALK (AI)'),
    ('ai', 'CANNERY', 'AI_CANNERY', 'CANNERY (AI)'),
    ('ai', 'HANGER', 'AI_HANGER', 'AIRFIELD (AI)'),
    ('ai', 'TUT', 'AI_TUT', 'TUTORIAL (AI)'),
    ('ai', 'MUSEUM', 'AI_MUSEUM', 'MUSEUM (AI)'),
    ('ai', 'ZOO', 'AI_ZOO', 'ZOO (AI)'),
    ('dm2', 'WOODWARD', 'DM2_WOODWARD', 'WOODWARD (BMX 2)'),
    ('dm2', 'AIRPORT', 'DM2_AIRPORT', 'AIRPORT (BMX 2)'),
    ('dm2', 'CLOVERLE', 'DM2_CLOVERLE', 'CLOVERLEAF (BMX 2)'),
    ('dm2', 'DEVILSPE', 'DM2_DEVILSPE', 'DEVILS PEAK (BMX 2)'),
    ('dm2', 'GALLOON', 'DM2_GALLOON', 'GALLOON (BMX 2)'),
    ('dm2', 'TRAINYAR', 'DM2_TRAINYAR', 'TRAIN YARD (BMX 2)'),
    ('dm2', 'COMMERCI', 'DM2_COMMERCI', 'COMMERCIAL (BMX 2)'),
    ('dm2', 'GREENVIL', 'DM2_GREENVIL', 'GREENVILLE (BMX 2)'),
    ('dm2', 'SWAMPYTR', 'DM2_SWAMPYTR', 'SWAMP TRAIL (BMX 2)'),
    ('dm2', 'Venice', 'DM2_VENICE', 'VENICE BEACH (BMX 2)'),
]
EXTRAS = ('anims.zal', 'cutcomp.zal', 'cutscene.zal', 'models.zal')
OBJECTIVES = "/*\n *\tImported level: free riding, no objectives.\n */\n"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--xxx', required=True)
    ap.add_argument('--ai')
    ap.add_argument('--dm2')
    ap.add_argument('--out', default=os.path.join(HERE, '..', '..', 'mods', 'imported-levels'))
    ap.add_argument('--only')
    a = ap.parse_args()
    only = set(a.only.split(',')) if a.only else None
    xlev = os.path.join(a.xxx, 'media', 'assets', 'levels')
    made = []
    for game, src, folder, name in LEVELS:
        if only and folder not in only:
            continue
        root = {'ai': a.ai, 'dm2': a.dm2}[game]
        if not root:
            continue
        sdir = os.path.join(root, 'media', 'assets', 'levels', src)
        if not os.path.isdir(sdir):
            print('skip', folder, '(no', sdir + ')')
            continue
        odir = os.path.join(a.out, 'media', 'assets', 'levels', folder)
        if os.path.isdir(odir):
            shutil.rmtree(odir)
        conv = 'ai_to_xxx.py' if game == 'ai' else 'dm2_to_xxx.py'
        args = [sys.executable, os.path.join(HERE, conv), sdir] + \
               (['-', odir, folder] if game == 'ai' else [odir, folder])
        subprocess.run(args, check=True, env=dict(os.environ, BAD_XXX_LEVELS=xlev))
        for f in EXTRAS:
            shutil.copyfile(os.path.join(xlev, 'CMP_RMPG', f), os.path.join(odir, f))
        open(os.path.join(odir, 'objctv.txt'), 'w', newline='\r\n').write(OBJECTIVES)
        made.append((folder, name))
    scene = open(os.path.join(a.xxx, 'media', 'Scene.txt'), 'rb').read().decode('latin1')
    end = scene.rstrip().rfind('END')
    blocks = ''.join('SCENE\r\n{\r\n\tNAME\t"local.%s"\r\n\tFILE\t"assets\levels\%s\%s.zit"\r\n}\r\n'
                     % (f, f, f) for f, _ in made)
    os.makedirs(os.path.join(a.out, 'media'), exist_ok=True)
    open(os.path.join(a.out, 'media', 'Scene.txt'), 'wb').write(
        (scene[:end] + '// imported levels\r\n' + blocks + '\r\n' + scene[end:]).encode('latin1'))
    with open(os.path.join(a.out, 'levels.txt'), 'w') as f:
        f.write('# name on the level select | folder\n')
        for folder, name in made:
            f.write('%s | %s\n' % (name, folder))
    print(len(made), 'levels ->', os.path.abspath(a.out))


if __name__ == '__main__':
    main()
