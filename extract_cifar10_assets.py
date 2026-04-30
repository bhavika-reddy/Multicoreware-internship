import os
import numpy as np
from PIL import Image
import torchvision.datasets as datasets
import torchvision.transforms as transforms

# CIFAR-10 class names
CLASS_NAMES = [
    'airplane', 'automobile', 'bird', 'cat', 'deer',
    'dog', 'frog', 'horse', 'ship', 'truck'
]

def extract_cifar10_test_assets(output_dir='data', num_samples=100):
    """
    Extract CIFAR-10 test images and labels (default: 100 samples)
    """
    # Create output directories
    images_dir = os.path.join(output_dir, 'images')
    os.makedirs(images_dir, exist_ok=True)
    
    # Load CIFAR-10 test dataset
    print("Loading CIFAR-10 test dataset...")
    transform = transforms.ToTensor()
    test_dataset = datasets.CIFAR10(
        root='./cifar10_data',
        train=False,
        download=True,
        transform=transform
    )
    
    print(f"Extracting {num_samples} test images...")
    labels = []
    
    for i in range(num_samples):
        img_tensor, label = test_dataset[i]
        
        # Convert tensor to PIL Image (C,H,W -> H,W,C)
        img_np = img_tensor.numpy().transpose(1, 2, 0)
        img_np = (img_np * 255).astype(np.uint8)  # Denormalize
        
        # Save image
        img_path = os.path.join(images_dir, f'test_{i:03d}.png')
        img_pil = Image.fromarray(img_np)
        img_pil.save(img_path)
        
        # Store label
        labels.append(label)
        
        print(f"  [{i+1}/{num_samples}] Saved: test_{i:03d}.png -> Class: {CLASS_NAMES[label]} ({label})")
    
    # Save labels.txt
    labels_path = os.path.join(output_dir, 'labels.txt')
    with open(labels_path, 'w') as f:
        for label in labels:
            f.write(f"{label}\n")
    
    print(f"Assets created successfully!")
    print(f"   Images: {images_dir}/")
    print(f"   Labels: {labels_path}")
    print(f"\nClass distribution:")
    for cls in range(10):
        count = labels.count(cls)
        if count > 0:
            print(f"   {CLASS_NAMES[cls]} ({cls}): {count}")

if __name__ == '__main__':
    extract_cifar10_test_assets(num_samples=1000)  