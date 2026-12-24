"""Draws the overlay menus' pictures into assets/menu/<game>/: each game's frame and cursor, and the value arrows.

They are our own drawings after each game's pause menu: Spyro 1's dark green glass in a thin gold line, Spyro 2's linen page
in a wooden frame with gold corners, Spyro 3's dark rounded box. Run: uv run --with pillow python tools/art/menu_art.py
"""
import math
import random
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter

OUT = Path(__file__).resolve().parents[2] / "assets/menu"
SS = 4  # supersampling
SIZE = 384
EDGE = (20, 12, 6, 255)


def canvas(size: int) -> tuple[Image.Image, ImageDraw.ImageDraw]:
    image = Image.new("RGBA", (size * SS, size * SS))
    return image, ImageDraw.Draw(image)


def shrink(image: Image.Image) -> Image.Image:
    return image.resize((image.width // SS, image.height // SS), Image.LANCZOS)


def scaled(points):
    return [(x * SS, y * SS) for x, y in points]


def rounded(draw, lo: float, hi: float, radius: float, **style) -> None:
    if "width" in style:
        style["width"] = round(style["width"] * SS)
    draw.rounded_rectangle((lo * SS, lo * SS, hi * SS, hi * SS), radius * SS, **style)


def mix(a, b, t: float):
    return tuple(round(x + (y - x) * t) for x, y in zip(a, b))


def spyro1_frame() -> Image.Image:
    """Green glass with cut corners; the gold line is lit from the upper left and carries a stud at each corner."""
    lo, hi, cut = 20, SIZE - 20, 26
    outline = [(lo + cut, lo), (hi - cut, lo), (hi, lo + cut), (hi, hi - cut), (hi - cut, hi), (lo + cut, hi), (lo, hi - cut),
               (lo, lo + cut)]
    image, draw = canvas(SIZE)
    draw.polygon(scaled(outline), fill=(12, 40, 18, 226))
    closed = scaled(outline + outline[:1])
    draw.line(closed, fill=EDGE, width=9 * SS, joint="curve")
    lit, shade = (255, 214, 74, 255), (176, 112, 14, 255)
    for i in range(len(outline)):
        (x0, y0), (x1, y1) = outline[i], outline[(i + 1) % len(outline)]
        nx, ny = y0 - y1, x1 - x0  # inward
        toward = (nx + ny) / math.hypot(nx, ny) / math.sqrt(2)
        draw.line(scaled([(x0, y0), (x1, y1)]), fill=mix(shade, lit, (toward + 1) / 2), width=5 * SS)
    for x, y in ((lo + cut / 2, lo + cut / 2), (hi - cut / 2, lo + cut / 2), (lo + cut / 2, hi - cut / 2),
                 (hi - cut / 2, hi - cut / 2)):
        gem(draw, x, y, 15, ((255, 226, 110), (226, 160, 30), (150, 90, 10)))
    return shrink(image)


def gem(draw, x: float, y: float, r: float, colors) -> None:
    """A faceted stone: a light, a middle and a dark side round a bright table."""
    light, middle, dark = colors
    rim = [(x, y - r), (x + r * 0.8, y - r * 0.3), (x + r * 0.62, y + r * 0.55), (x, y + r), (x - r * 0.62, y + r * 0.55),
           (x - r * 0.8, y - r * 0.3)]
    table = [(x + (px - x) * 0.5, y + (py - y) * 0.5) for px, py in rim]
    big = [(x + (px - x) * 1.22, y + (py - y) * 1.22) for px, py in rim]
    draw.polygon(scaled(big), fill=EDGE)
    for i, color in enumerate((middle, dark, dark, middle, light, light)):
        j = (i + 1) % 6
        draw.polygon(scaled([rim[i], rim[j], table[j], table[i]]), fill=color + (255,))
    draw.polygon(scaled(table), fill=mix(light, (255, 255, 255), 0.35) + (255,))


def linen(size: int, color) -> Image.Image:
    random.seed(2)
    noise = Image.new("L", (size, size))
    noise.putdata([random.randrange(256) for _ in range(size * size)])
    across = noise.resize((size, size * 5)).crop((0, 0, size, size)).resize((size // 5, size)).resize((size, size))
    weave = ImageChops.add(across, across.rotate(90), 2)
    cloth = Image.new("RGBA", (size, size))
    cloth.putdata([tuple(max(0, min(255, c + (w - 128) // 5)) for c in color) + (240,) for w in weave.getdata()])
    return cloth


def spyro2_frame() -> Image.Image:
    lo, hi = 18, SIZE - 18
    cloth = linen(SIZE, (88, 104, 118)).resize((SIZE * SS, SIZE * SS), Image.BICUBIC)
    mask, cut = Image.new("L", cloth.size), 10
    ImageDraw.Draw(mask).rounded_rectangle((lo * SS, lo * SS, hi * SS, hi * SS), cut * SS, fill=255)
    image = Image.new("RGBA", cloth.size)
    image.paste(cloth, (0, 0), mask)
    draw = ImageDraw.Draw(image)
    # the wood: a dark edge, the plank, a lit line on its inner lip
    rounded(draw, lo, hi, cut, outline=EDGE, width=18)
    rounded(draw, lo + 2.5, hi - 2.5, cut - 2, outline=(94, 42, 50, 255), width=13)
    rounded(draw, lo + 4, hi - 4, cut - 3, outline=(136, 72, 76, 255), width=4)
    rounded(draw, lo + 14, hi - 14, 4, outline=(58, 24, 32, 255), width=3)
    corner = spyro2_corner()
    for turn, at in ((0, (0, 0)), (270, (1, 0)), (180, (1, 1)), (90, (0, 1))):
        piece = corner.rotate(turn)
        image.alpha_composite(piece, tuple((image.width - piece.width) * a for a in at))
    return shrink(image)


def spyro2_corner() -> Image.Image:
    """A brass corner plate: an ell with a scooped inner edge and a stud."""
    size = 92
    image, draw = canvas(size)
    lo, hi = 10, size - 6
    scoop = []
    for i in range(31):
        a = math.pi / 2 * i / 30
        scoop.append((hi - 22 - 36 * math.sin(a) + 6, lo + 24 + 36 * (1 - math.cos(a)) + 0))
    shape = [(lo + 6, lo), (hi, lo), (hi, lo + 20), (hi - 14, lo + 24)] + scoop + [(lo + 24, hi - 14), (lo + 20, hi), (lo, hi),
                                                                                (lo, lo + 6)]
    solid = Image.new("L", image.size)
    ImageDraw.Draw(solid).polygon(scaled(shape), fill=255)
    solid = solid.filter(ImageFilter.GaussianBlur(2 * SS)).point(lambda v: 255 if v > 127 else 0)
    inner = solid.filter(ImageFilter.MinFilter(4 * SS + 1))
    face = Image.new("RGBA", image.size)
    pixels = ImageDraw.Draw(face)
    for i in range(image.width * 2):  # brass, paler toward the outer corner
        t = min(1.0, i / (image.width * 1.3))
        pixels.line([(i, 0), (0, i)], fill=mix((250, 224, 150), (160, 110, 40), t) + (255,), width=2)
    image.paste(EDGE, (0, 0), solid)
    image.paste(face, (0, 0), inner)
    bevel = inner.filter(ImageFilter.MinFilter(3 * SS + 1))
    image.paste(Image.blend(face, Image.new("RGBA", image.size, (120, 76, 24, 255)), 0.35), (0, 0), bevel)
    ball(draw, 27, 27, 9, ((255, 240, 180), (190, 130, 40)))
    return image


def ball(draw, x: float, y: float, r: float, colors) -> None:
    light, dark = colors
    draw.ellipse(scaled([(x - r - 2, y - r - 2), (x + r + 2, y + r + 2)])[0] + scaled([(0, 0), (x + r + 2, y + r + 2)])[1],
                 fill=EDGE)
    steps = 24
    for i in range(steps):
        t = i / (steps - 1)
        rr, off = r * (1 - t), r * 0.35 * t
        draw.ellipse(((x - off - rr) * SS, (y - off - rr) * SS, (x - off + rr) * SS, (y - off + rr) * SS),
                     fill=mix(dark, light, t) + (255,))


def spyro3_frame() -> Image.Image:
    lo, hi = 20, SIZE - 20
    image, draw = canvas(SIZE)
    rounded(draw, lo, hi, 44, fill=(26, 20, 18, 214))
    rounded(draw, lo, hi, 44, outline=(255, 226, 120, 60), width=2.5)
    return shrink(image)


def spyro1_cursor() -> Image.Image:
    image, draw = canvas(128)
    gem(draw, 64, 64, 40, ((120, 240, 130), (28, 170, 60), (8, 92, 34)))
    return shrink(image)


def spyro2_cursor() -> Image.Image:
    """A green orb held in brass."""
    image, draw = canvas(128)
    ball(draw, 64, 64, 38, ((190, 255, 190), (10, 104, 50)))
    bands = Image.new("RGBA", image.size)
    pen = ImageDraw.Draw(bands)
    for width, color in ((13, EDGE), (7, (232, 186, 84, 255))):
        for tilt in (-1, 1):
            points = [(64 + tilt * (t - 0.5) * 76, 64 + (t - 0.5) * 70 + 13 * math.sin(t * math.pi))
                      for t in (i / 30 for i in range(-3, 34))]
            pen.line(scaled(points), fill=color, width=width * SS, joint="curve")
    inside = Image.new("L", image.size)
    ImageDraw.Draw(inside).ellipse((26 * SS, 26 * SS, 102 * SS, 102 * SS), fill=255)
    image.paste(Image.composite(bands, Image.new("RGBA", image.size), inside), (0, 0), ImageChops.multiply(bands.getchannel("A"), inside))
    return shrink(image)


def spyro3_cursor() -> Image.Image:
    """A dragonfly that flies right: two pairs of wings over a bent golden body."""
    image, draw = canvas(128)
    body = [(18 + 74 * t, 84 - 22 * t + 10 * math.sin(t * math.pi)) for t in (i / 24 for i in range(25))]
    wings = Image.new("RGBA", image.size)
    for angle, length, x, y in ((-112, 50, 74, 64), (-66, 46, 80, 62), (104, 34, 72, 72), (62, 32, 80, 70)):
        wing = Image.new("RGBA", image.size)
        pen = ImageDraw.Draw(wing)
        a = math.radians(angle)
        for r, color in ((12.5, EDGE), (10, (224, 170, 240, 235)), (5, (252, 226, 255, 245))):
            points = []
            for i in range(49):
                t = i / 48 * 2 * math.pi
                along, side = length * (0.5 - 0.5 * math.cos(t)), r * math.sin(t) * (0.5 + 0.5 * (0.5 - 0.5 * math.cos(t)))
                grow = (r - 10) * -math.cos(t) if r > 10 else 0
                points.append((x + (along + grow) * math.cos(a) - side * math.sin(a),
                               y + (along + grow) * math.sin(a) + side * math.cos(a)))
            pen.polygon(scaled(points), fill=color)
        wings.alpha_composite(wing)
    image.alpha_composite(wings)
    for grow, color in ((3, EDGE), (0, (240, 176, 20, 255)), (-2.6, (255, 232, 110, 255))):
        for i, (x, y) in enumerate(body):
            r = 4.2 + 4.2 * i / len(body) + grow
            draw.ellipse(((x - r) * SS, (y - r) * SS, (x + r) * SS, (y + r) * SS), fill=color)
    ball(draw, 98, 62, 12, ((255, 240, 130), (222, 150, 10)))
    ball(draw, 102, 57, 4.5, ((255, 90, 70), (150, 10, 10)))
    return shrink(image)


def arrow(left: bool, light, dark) -> Image.Image:
    image, draw = canvas(64)
    points = [(16, 32), (44, 14), (44, 50)]
    if not left:
        points = [(64 - x, y) for x, y in points]
    closed = scaled(points + points[:1])
    draw.line(closed, fill=EDGE, width=11 * SS, joint="curve")
    for x, y in points:
        draw.ellipse(((x - 5.5) * SS, (y - 5.5) * SS, (x + 5.5) * SS, (y + 5.5) * SS), fill=EDGE)
    draw.polygon(scaled(points), fill=dark + (255,))
    tip, top, _ = points
    draw.polygon(scaled([tip, top, (top[0], 32)]), fill=light + (255,))
    return shrink(image)


def main() -> None:
    games = {
        "spyro1": (spyro1_frame(), spyro1_cursor(), (255, 230, 90), (224, 150, 20)),
        "spyro2": (spyro2_frame(), spyro2_cursor(), (255, 232, 130), (226, 166, 40)),
        "spyro3": (spyro3_frame(), spyro3_cursor(), (255, 255, 255), (255, 226, 80)),
    }
    for game, (frame, cursor, light, dark) in games.items():
        folder = OUT / game
        folder.mkdir(parents=True, exist_ok=True)
        pictures = {"frame": frame, "cursor": cursor, "arrow_left": arrow(True, light, dark), "arrow_right": arrow(False, light, dark)}
        for name, picture in pictures.items():
            picture.save(folder / f"{name}.png", optimize=True)


if __name__ == "__main__":
    main()
