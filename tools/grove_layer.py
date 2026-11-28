#!/usr/bin/env python3
"""
tools/grove_layer.py: cut a generated grove depth layer (a giant tree
or a hanging tendril cluster) out of its background, as an RGBA PNG at two sizes.

Run with ComfyUI's Python:
    ~/ai/ComfyUI/.venv/bin/python -I grove_layer.py tree|tendril GENERATED.png MASTER_X4.png OUT_1024.png OUT_2048.png

tree:    BiRefNet foreground mask (on the CPU, as tools/cutout.py) of the generated
         image on flat light grey; colour from the 4x master. Trimmed to the object
         with a small margin on the left, right and top, and NO margin at the bottom:
         the lowest opaque row becomes the image's bottom edge (the game anchors
         the trunk at the bottom of the screen).
tendril: alpha from brightness (as tools/process_sprite.py: the image is glow on
         pure black), straight colour. Trimmed with no margin at the top (the strands
         must touch the top edge, the game hangs them there) and a margin elsewhere.
Output longest side 1024 and 2048 (Lanczos on straight colour and alpha, as
tools/cutout.py); the game premultiplies on load.
"""
import os
import sys
import subprocess
import numpy as np
from PIL import Image

COMFYUI_DIR = os.environ.get("COMFYUI_DIR", os.path.expanduser("~/ai/ComfyUI"))
BIREFNET = os.path.join(COMFYUI_DIR, "models/background_removal/birefnet.safetensors")
NOISE_FLOOR = 0.06     # tendrils: brightness treated as black (the generated "black" reaches ~0.04)
MARGIN = 0.03


def load16(path):
    w, h = (int(v) for v in subprocess.run(["magick", "identify", "-format", "%w %h", path],
                                           check=True, capture_output=True, text=True).stdout.split())
    raw = subprocess.run(["magick", path, "-depth", "16", "-endian", "MSB", "rgb:-"], check=True, capture_output=True).stdout
    return np.frombuffer(raw, dtype=">u2").reshape(h, w, 3).astype(np.float32) / 65535.0


def birefnet_mask(rgb):
    sys.path.insert(0, COMFYUI_DIR)
    import comfy.cli_args
    comfy.cli_args.args.cpu = True
    import torch
    import comfy.bg_removal_model
    model = comfy.bg_removal_model.load(BIREFNET)
    with torch.no_grad():
        m = model.encode_image(torch.from_numpy(np.ascontiguousarray(rgb))[None])[0]
    m = m.float().cpu().numpy()
    while m.ndim > 2:
        m = m[..., 0] if m.shape[-1] in (1, 3) else m[0]
    h, w = m.shape
    # The mask must mark the trunk (centre column, lower half) as foreground, not the top corners.
    if m[h // 2:h - h // 8, w // 2 - 8:w // 2 + 8].mean() < m[:16, :16].mean():
        m = 1.0 - m
    if m.shape != rgb.shape[:2]:
        m = np.asarray(Image.fromarray(m.astype(np.float32), mode="F").resize((rgb.shape[1], rgb.shape[0]), Image.BILINEAR))
    return np.clip(m, 0.0, 1.0)


def resize_f(a, size):
    return np.asarray(Image.fromarray(a.astype(np.float32), mode="F").resize(size, Image.LANCZOS))


def main():
    kind, src, master, out1, out2 = sys.argv[1:6]
    small = load16(src)
    big = load16(master)
    H, W = big.shape[:2]
    if kind == "tree":
        a_small = birefnet_mask(small)
        corners = float(max(a_small[:32, :32].mean(), a_small[:32, -32:].mean()))
        cover = float((a_small > 0.5).mean())
        print(f"mask: covers {cover * 100:.1f}%, top corners {corners:.3f}")
        if not (0.02 < cover < 0.95) or corners > 0.1:
            print("mask looks wrong: refusing", file=sys.stderr)
            sys.exit(1)
        alpha = np.clip(resize_f(a_small, (W, H)), 0.0, 1.0)
        colour = big
    elif kind == "tendril":
        peak = big.max(axis=2)
        alpha = np.clip((peak - NOISE_FLOOR) / (1.0 - NOISE_FLOOR), 0.0, 1.0)
        colour = big / np.maximum(peak, 1e-4)[..., None]
    else:
        sys.exit("kind must be tree or tendril")

    ys, xs = np.nonzero(alpha > 0.05)
    y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
    m = int(max(y1 - y0, x1 - x0) * MARGIN)
    if kind == "tree":
        y0, x0, x1 = y0 - m, x0 - m, x1 + m          # bottom: no margin
        if y1 < H - H // 50:
            print(f"warning: lowest opaque row {y1} of {H}: the generated base did not reach the bottom", file=sys.stderr)
    else:
        if y0 > H // 100:
            print(f"warning: top content starts at row {y0} of {H}", file=sys.stderr)
        y0 = 0                                        # top: anchored, no margin
        y1, x0, x1 = y1 + m, x0 - m, x1 + m
    pad = max(0, -y0, -x0, x1 - W, y1 - H)
    if pad:
        alpha = np.pad(alpha, pad)
        colour = np.pad(colour, ((pad, pad), (pad, pad), (0, 0)))
        y0, y1, x0, x1 = y0 + pad, y1 + pad, x0 + pad, x1 + pad
    rgba = np.dstack([colour, alpha])[y0:y1, x0:x1]
    h, w = rgba.shape[:2]
    for longest, out in ((2048, out2), (1024, out1)):
        s = longest / max(h, w)
        size = (max(1, round(w * s)), max(1, round(h * s)))
        img = np.clip(np.stack([resize_f(rgba[..., c], size) for c in range(4)], axis=-1), 0.0, 1.0)
        img[img[..., 3] < 0.5 / 255.0] = 0.0     # fully transparent: black (smaller file, no hidden colour noise)
        Image.fromarray((img * 255.0 + 0.5).astype(np.uint8), mode="RGBA").save(out, optimize=True)
        print(f"{out}: {size[0]}x{size[1]}")


if __name__ == "__main__":
    main()
