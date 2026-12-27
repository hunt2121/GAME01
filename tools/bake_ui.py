"""Іконки SVG і шрифт інтерфейсу: assets/icons, assets/fonts. Потрібні вихідні файли з архіву interfeis.zip."""
import os,sys,re
UI=os.environ.get('GAME_ART','/home/claude/ui'); R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); R=os.path.abspath(R)
sys.path.insert(0,UI); os.chdir(UI)
from export import ICONS
from smooth import BONE,DIM,K
from fontTools.ttLib import TTFont
def save(n,body,v=34):
    body=re.sub(r' paint-order="stroke"','',body); body=re.sub(r' filter="[^"]*"','',body)
    body=re.sub(r'<(linear|radial)Gradient[^>]*>',lambda m:re.sub(r' (x1|y1|x2|y2|cx|cy|r)="([-\d.]+)"',lambda q:f' {q[1]}="{float(q[2])*100:g}%"',m[0]),body)
    open(f'{R}/assets/icons/{n}.svg','w').write(f'<svg xmlns="http://www.w3.org/2000/svg" width="{2*v}" height="{2*v}" viewBox="{-v} {-v} {2*v} {2*v}">{body}</svg>\n')
for f,n,fn in ICONS:
    if f.startswith('sertse'):
        import smooth; b=smooth.heart(1 if f=='sertse' else 0); m=re.search(r'<path d="(M0 8\.5[^"]*)"[^>]*/>',b); d=m[1]
        fill=re.search(r'fill="(url[^"]*)"',m[0])[1]; b=b.replace(m[0],f'<path d="{d}" fill="{K}" stroke="{K}" stroke-width="2.2" stroke-linejoin="round"/><path d="{d}" fill="{fill}"/>'); save(f,b,14)
    else: save(f,fn())
W='#ffffff'
L=lambda d,w:f'<path d="{d}" fill="none" stroke="{W}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>'
save('strilka',L('M-6.5 3.25L0 -3.25L6.5 3.25',3.6),12)
save('ryvok1',L('M-9 -8.5L-1 0L-9 8.5',3.8),14); save('ryvok2',L('M1.5 -8.5L9.5 0L1.5 8.5',3.8),14)
save('khrest',L('M-7.5 -7.5L7.5 7.5M7.5 -7.5L-7.5 7.5',3.4),12)
save('pauza',f'<rect x="-7.6" y="-8.5" width="5.6" height="17" rx="1.8" fill="{W}"/><rect x="2" y="-8.5" width="5.6" height="17" rx="1.8" fill="{W}"/>',12)
save('misiats','<circle cx="0" cy="0" r="9" fill="#38415f"/><path d="M3.5 -8.3A9 9 0 1 0 8.3 3.5A7.6 7.6 0 0 1 3.5 -8.3Z" fill="#f3ecdc"/>',12)
save('sontse','<circle r="5.4" fill="#ffd58a"/>'+''.join(f'<path d="M0 -8.2V-10" stroke="#ffd58a" stroke-width="2" stroke-linecap="round" transform="rotate({a})"/>' for a in range(0,360,45)),12)
P=f'{UI}/f/node_modules/@fontsource/alegreya-sans'
for w in(500,700):
    for s in('latin','cyrillic'):
        f=TTFont(f'{P}/files/alegreya-sans-{s}-{w}-normal.woff2'); f.flavor=None
        g=f['GSUB'].table if 'GSUB' in f else None; mp={}
        if g:
            for fr in g.FeatureList.FeatureRecord:
                if fr.FeatureTag=='lnum':
                    for li in fr.Feature.LookupListIndex:
                        for st in g.LookupList.Lookup[li].SubTable: st=getattr(st,'ExtSubTable',st); mp.update(getattr(st,'mapping',{}))
        c=0
        for t in f['cmap'].tables:
            for cp,gn in list(t.cmap.items()):
                if 48<=cp<=57 and gn in mp: t.cmap[cp]=mp[gn]; c+=1
        f.save(f'{R}/assets/fonts/ui-{s}-{w}.ttf'); print(s,w,'рівних цифр',c,os.path.getsize(f'{R}/assets/fonts/ui-{s}-{w}.ttf')//1024,'КБ')
import shutil; shutil.copy(f'{P}/LICENSE',f'{R}/assets/fonts/OFL.txt')
