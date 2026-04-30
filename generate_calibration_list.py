import os
import argparse
import numpy as np
from pathlib import Path


def preprocess_and_save(img_path: Path, out_dir: Path) -> Path:
    import cv2
    img = cv2.imread(str(img_path))
    if img is None:
        raise RuntimeError(f"Cannot read {img_path}")
    img = cv2.resize(img, (32, 32))
    img = cv2.cvtColor(img, cv2.COLOR_BGR2RGB)

    # Normalize with CIFAR-10 mean/std (must match C++ preprocessing)
    MEAN = np.array([0.4914, 0.4822, 0.4465], dtype=np.float32)
    STD  = np.array([0.2023, 0.1994, 0.2010], dtype=np.float32)

    img = img.astype(np.float32) / 255.0
    img = img.transpose(2, 0, 1)  # HWC -> CHW
    for c in range(3):
        img[c] = (img[c] - MEAN[c]) / STD[c]

    img = np.ascontiguousarray(img, dtype=np.float32)
    raw_path = out_dir / (img_path.stem + ".raw")
    img.tofile(str(raw_path))
    return raw_path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--images", required=True,
                        help="Directory with CIFAR-10 PNG images")
    parser.add_argument("--out", default="D:/qnn_calib",
                        help="Output dir - use a path WITHOUT spaces!")
    parser.add_argument("--max", type=int, default=50,
                        help="Number of calibration images")
    args = parser.parse_args()

    images_dir = Path(args.images)
    out_dir    = Path(args.out)
    out_dir.mkdir(parents=True, exist_ok=True)

    # To avoid issues with QNN quantizer, warning if output path has spaces
    if " " in str(out_dir.resolve()):
        print(f"WARNING: Output path has spaces: {out_dir}")
        print("QNN quantizer may fail. Use a path without spaces like D:/qnn_calib")

    images = sorted(
        list(images_dir.glob("*.png")) +
        list(images_dir.glob("*.jpg"))
    )[:args.max]

    if not images:
        raise RuntimeError(f"No images found in {images_dir}")

    print(f"Processing {len(images)} calibration images...")

    list_path = out_dir / "input_list.txt"

    with open(list_path, "w", newline="\n") as f:
        for img_path in images:
            raw_path = preprocess_and_save(img_path, out_dir)
            # Just the plain path - no prefix
            f.write(str(raw_path.resolve()) + "\n")
            print(f"  Saved: {raw_path.name}")

    print(f"\nDone! {len(images)} calibration files saved")
    print(f"   Input list: {list_path}")
    print(f"\nRun quantized conversion with:")
    print(f"""
                python qnn-onnx-converter \\
                    --input_network CIFAR10_final.onnx \\
                    --input_dim input 1,3,32,32 \\
                    --input_list {list_path} \\
                    --output_path cifar10_quantized_qnn \\
                    --act_bitwidth 8 \\
                    --weights_bitwidth 8
                """)


if __name__ == "__main__":
    main()