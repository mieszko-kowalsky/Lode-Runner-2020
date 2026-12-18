import shutil, os
from PIL import Image

src = "assets/textures/NES - Lode Runner - Characters.png"
bak = "assets/textures/NES - Lode Runner - Characters_orig.png"
if not os.path.exists(bak):
    shutil.copy2(src, bak)

im = Image.open(bak).convert("RGBA")
w, h = im.size
# Skalujemy 2x (np. z 192x96 do 384x192, czyli 32x32 na kafel)
nw, nh = w * 2, h * 2
up = im.resize((nw, nh), Image.NEAREST)
px = up.load()
orig_px = im.load()

# 1. Cieniowanie 16-bit (gorny/lewy piksel w bloku 2x2 jasniejszy, dolny/prawy ciemniejszy)
for y in range(h):
    for x in range(w):
        r, g, b, a = orig_px[x, y]
        if a == 0: continue
        # Zachowaj dokladnie kolor munduru straznika (112, 224, 144) w glownych pikselach!
        is_guard_cloth = (abs(r - 112) <= 10 and abs(g - 224) <= 10 and abs(b - 144) <= 10)
        if is_guard_cloth:
            hi = (112, 224, 144, a)
            mid = (112, 224, 144, a)
            lo = (76, 175, 110, a)
        else:
            hi = (min(255, int(r * 1.18 + 12)), min(255, int(g * 1.18 + 12)), min(255, int(b * 1.18 + 12)), a)
            mid = (r, g, b, a)
            lo = (max(0, int(r * 0.78)), max(0, int(g * 0.78)), max(0, int(b * 0.78)), a)
        px[x*2, y*2] = hi
        px[x*2+1, y*2] = mid
        px[x*2, y*2+1] = mid
        px[x*2+1, y*2+1] = lo

# 2. Ciemny kontur 1px wokol postaci (z zachowaniem granic kafelkow 32x32)
cw, ch = nw // 12, nh // 6
out = up.copy()
out_px = out.load()
for gy in range(6):
    for gx in range(12):
        x0, y0 = gx * cw, gy * ch
        for y in range(ch):
            for x in range(cw):
                if px[x0 + x, y0 + y][3] == 0:
                    # Sprawdz czy sasiad wewnatrz tego samego kafelka jest nieprzezroczysty
                    has_neighbor = False
                    for dx, dy in [(-1,0),(1,0),(0,-1),(0,1)]:
                        nx, ny = x + dx, y + dy
                        if 0 <= nx < cw and 0 <= ny < ch and px[x0 + nx, y0 + ny][3] > 128:
                            has_neighbor = True
                            break
                    if has_neighbor:
                        out_px[x0 + x, y0 + y] = (28, 22, 36, 255)

out.save(src)
print(f"Odswiezono {src} -> {nw}x{nh} (16-bit pixel-art z obrysem i cieniowaniem)")
