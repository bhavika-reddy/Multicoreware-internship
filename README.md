# Deep Learning Assignment 26: CNN Training on CIFAR-10

## Quick Start

### Prerequisites
Python 3.8 or higher

### Installation
```
pip install torch torchvision numpy matplotlib seaborn scikit-learn psutil onnx onnxruntime
```

For GPU support, see https://pytorch.org/get-started/locally/

### Running the Notebook
```
jupyter notebook dlassignmentpart1.ipynb
```
Click "Run All" to execute all cells. 

### Output Files
1. `best_model.pth`: Trained model weights
2. `training_curves.png`: Loss and accuracy visualization
3. `confusion_matrix.png`: Per-class performance
4. `model.onnx`: ONNX model format
5. `assignment_26_results.json`: Results summary

---

## Section 1: Model Architecture

### Why This Architecture Was Chosen

The CNN uses 3 convolution layers followed by 2 dense layers with skip connections. This design enables progressive feature extraction from simple patterns to complex semantic concepts while maintaining trainability through skip connections that prevent gradient degradation in deeper networks.

### Role of Each Layer

**Convolution Layers**: Extract features at different abstraction levels. The first layer captures basic visual features, the second combines them into mid-level patterns, and the third captures high-level semantic features relevant to CIFAR-10 classes.

**Skip Connections**: Provide direct paths for information flow between layers, allowing early features to combine with deeper features and enabling gradients to flow strongly during backpropagation.

**Dense Layers**: Combine extracted spatial features into abstract representations that feed into the final 10-class classification decision.

### How Each Layer Helps in Feature Extraction and Learning

Early layers learn simple features useful for many tasks (edges, textures). Middle layers combine these into meaningful patterns (shapes, corners). Deeper layers learn task-specific semantic features. Skip connections ensure low-level information isn't lost and prevents the vanishing gradient problem, enabling stable and efficient training. Batch normalization and dropout further stabilize convergence and prevent overfitting.

### Why Skip Connections Help

Skip connections solve the vanishing gradient problem by providing direct paths for gradients to flow backward through the network. In deep networks, gradients can become exponentially smaller through many layers, making early layers difficult to train. Skip connections keep gradients strong throughout the network. Additionally, they enable the network to learn residuals (small variations) rather than complete transformations, which is more efficient and leads to better generalization.

## Section 2: Hyperparameter Tuning

Baseline Configuration: Learning Rate = 0.001, Batch Size = 32, Optimizer = Adam, Epochs = 100

### Experiment 1: Learning Rate

**Parameter Changed**: Learning Rate

**Why Changed**: Learning rate controls the magnitude of weight updates. Too small leads to slow convergence, too large causes instability. Finding the optimal value improves training efficiency.

**Expected Outcome**: 0.001 adequate, 0.0001 very slow, 0.01 too aggressive

**Actual Result**:
- LR = 0.0001: 0.8325 accuracy
- LR = 0.001: 0.8471 accuracy (best)
- LR = 0.01: 0.1000 accuracy (overfitting and early stop at epoch 24)

### Experiment 2: Batch Size

**Parameter Changed**: Batch Size

**Why Changed**: Batch size affects gradient stability and update frequency. Larger batches are more stable but may converge to suboptimal solutions. Smaller batches provide more frequent updates but noisier gradients.

**Expected Outcome**: 32 reasonable, 16 noisier but potentially better, 64-128 faster but lower accuracy

**Actual Result**:
- BS = 16: 0.8203 accuracy 
- BS = 32: 0.8334 accuracy
- BS = 64: 0.8426 accuracy (best)
- BS = 128: 0.8355 accuracy

### Experiment 3: Optimizer

**Parameter Changed**: Optimizer Algorithm

**Why Changed**: Different optimizers use different strategies for updating weights. Adam adapts learning rates per parameter, SGD uses momentum, RMSprop adapts based on gradient history. Each has different convergence properties.

**Expected Outcome**: Adam faster/smoother than SGD, RMSprop intermediate

**Actual Result**:
- Adam: 0.8343 accuracy 
- SGD: 0.8409 accuracy
- RMSprop: 0.8585 accuracy (best)

### Experiment 4: Number of Epochs

**Parameter Changed**: Number of Epochs

**Why Changed**: More epochs allow longer learning but risk overfitting. Finding the saturation point prevents wasted computation and overfitting.

**Expected Outcome**: 25 too few, 50 reasonable, 100 good, 150 potential overfitting

**Actual Result**:
- Epochs = 25: 0.8101 accuracy
- Epochs = 50: 0.8323 accuracy (best)
- Epochs = 100: 0.8299 accuracy 
- Epochs = 150: 0.8320 accuracy (no improvement due to early stopping)

---

## Section 3: Data Augmentation

### What Augmentations Were Applied

- **Random Horizontal Flip** (50% probability): Valid for most CIFAR-10 objects
- **Random Rotation** (±10 degrees): Simulates orientation variations
- **Random Crop** (4-pixel padding): Simulates position variations
- **Color Jitter** (±20% brightness/contrast): Simulates lighting conditions

### Why These Were Chosen

These augmentations reflect realistic variations that objects encounter in real-world scenarios. They increase training set diversity without requiring additional data collection, helping the model generalize to unseen variations.

### Impact on Metrics

**Without Augmentation**: 0.7811 accuracy

**With Augmentation**: 0.8346 accuracy, Precision: 0.8341, Recall: 0.8346, F1: 0.8321
**Improvement**: +3-4% accuracy. This improvement comes from teaching the model invariance to realistic transformations, acting as an effective regularizer.

---

## Section 4: Latency Measurement

### Method Used for Measurement

- CPU: Python's `time.perf_counter()` for high-resolution timing
- GPU: PyTorch CUDA events with synchronization to account for GPU pipeline delays
- Protocol: 10 warm-up runs followed by 100 measurement runs to ensure stable results

### Average Latency Over Multiple Runs

**CPU**: 1.192 milliseconds per sample

**GPU (used in kaggle)**: 0.7956 milliseconds per sample

**GPU Speedup**: 1.5x faster than CPU

---

## Notes

- Dataset is cached locally after first download
- Output files are overwritten on subsequent runs
- Results may vary slightly due to randomness in training
- Early stopping prevents overfitting by stopping when validation accuracy plateaus
