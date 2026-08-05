"""Assemble slideshow GIF — fixed BGR→RGB conversion, all sizes unified."""
import struct, os, sys, glob, numpy as np
from PIL import Image
import imageio.v2 as iio

W, H = 400, 400
HOLD_SECS, TRANS_SECS = 2.0, 0.5
FPS, FRAME_MS = 25, 40
HOLD_FRAMES = int(HOLD_SECS * FPS)
TRANS_FRAMES = int(TRANS_SECS * FPS)

def load_first_frame(path):
    with open(path, 'rb') as f:
        nf = struct.unpack('<I', f.read(4))[0]
        w = struct.unpack('<I', f.read(4))[0]
        h = struct.unpack('<I', f.read(4))[0]
        # Use middle frame
        mid_idx = nf // 2
        frame_size = 4 + w * h * 4
        f.seek(4 + 8 + mid_idx * frame_size)
        ms = struct.unpack('<I', f.read(4))[0]
        data = f.read(w * h * 4)
    # DXGI outputs BGRA, convert to RGB
    arr = np.frombuffer(data, dtype=np.uint8).reshape(h, w, 4)
    rgb = arr[:, :, 2::-1].copy()  # B,G,R,A → R,G,B
    img = Image.fromarray(rgb)
    if w != W or h != H:
        img = img.resize((W, H), Image.LANCZOS)
    return np.array(img)

def main():
    raw_dir = sys.argv[1] if len(sys.argv) > 1 else 'gallery_real'
    output = sys.argv[2] if len(sys.argv) > 2 else 'thorvg_slideshow.gif'

    files = sorted(glob.glob(os.path.join(raw_dir, '*.raw')))
    print(f"Found {len(files)} files → {W}x{H}")

    snapshots = [load_first_frame(fp) for fp in files]

    # Quick diagnostic: check if colors look right
    for i, (fp, img) in enumerate(zip(files, snapshots)):
        name = os.path.basename(fp).replace('.raw', '')
        r, g, b = img[:,:,0].mean(), img[:,:,1].mean(), img[:,:,2].mean()
        nonzero = (img.max(axis=2) > 20).sum()
        # Classify: is it likely correct?
        tag = "OK" if nonzero > 1000 else "DARK"
        if i < 5 or i % 10 == 0:
            print(f"  {name:30s} R={r:.0f} G={g:.0f} B={b:.0f} nz={nonzero} {tag}")

    # Build slideshow with cross-fade
    gif_frames = []
    prev = snapshots[0]

    for ei in range(len(snapshots)):
        if ei == 0:
            for _ in range(HOLD_FRAMES):
                gif_frames.append(prev.copy())
        else:
            nxt = snapshots[ei]
            for fi in range(TRANS_FRAMES):
                t = (fi + 1) / TRANS_FRAMES
                blended = (prev.astype(float) * (1 - t) + nxt.astype(float) * t).astype(np.uint8)
                gif_frames.append(blended)
            for _ in range(HOLD_FRAMES):
                gif_frames.append(nxt.copy())
            prev = nxt

    print(f"{len(gif_frames)} frames, ~{len(gif_frames)*FRAME_MS/1000:.0f}s")
    iio.mimsave(output, gif_frames, format='GIF', duration=FRAME_MS/1000, loop=0)
    sz = os.path.getsize(output) / 1024
    print(f"{output} ({sz:.0f} KB)")

    # Save a sample frame as PNG for verification
    sample = snapshots[min(5, len(snapshots)-1)]
    png = os.path.join(os.path.dirname(output), '_sample_frame.png')
    Image.fromarray(sample).save(png)
    print(f"Sample: {png}")

if __name__ == '__main__':
    main()
