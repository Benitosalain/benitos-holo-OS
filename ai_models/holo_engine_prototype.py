import torch
import torch.nn as nn
import math

class SimpleNeRF(nn.Module):
    """
    Simple neural network for 3D coordinate input.
    Outputs density and intensity (for monochromatic display).
    """
    def __init__(self):
        super().__init__()
        self.layers = nn.Sequential(
            nn.Linear(3, 128),
            nn.ReLU(),
            nn.Linear(128, 128),
            nn.ReLU(),
            nn.Linear(128, 2)  # Output: 1 density + 1 intensity
        )

    def forward(self, x):
        return self.layers(x)

def train_model(model, optimizer, criterion, train_coords, train_targets, val_coords, val_targets, epochs=100):
    train_losses = []
    val_losses = []
    for epoch in range(epochs):
        model.train()
        optimizer.zero_grad()
        output = model(train_coords)
        loss = criterion(output, train_targets)
        loss.backward()
        optimizer.step()
        train_losses.append(loss.item())

        # Validation
        model.eval()
        with torch.no_grad():
            val_output = model(val_coords)
            val_loss = criterion(val_output, val_targets)
            val_losses.append(val_loss.item())

        if epoch % 10 == 0:
            print(f"Epoch {epoch}, Train Loss: {loss.item():.4f}, Val Loss: {val_loss.item():.4f}")
    return train_losses, val_losses

def load_real_data():
    num_points = 200
    coords = []
    targets = []
    # Example: Torus
    R, r = 1.0, 0.3
    for i in range(num_points):
        theta = torch.rand(1) * 2 * math.pi
        phi = torch.rand(1) * 2 * math.pi
        x = (R + r * torch.cos(theta)) * torch.cos(phi)
        y = (R + r * torch.cos(theta)) * torch.sin(phi)
        z = r * torch.sin(theta)
        coords.append(torch.tensor([x, y, z]))
        density = 0.8 + 0.2 * torch.rand(1)
        intensity = (z + R + r) / (2 * (R + r))
        targets.append(torch.tensor([density, intensity]))
    coords_tensor = torch.stack(coords).squeeze()
    targets_tensor = torch.stack(targets).squeeze()
    return coords_tensor, targets_tensor

def chameleon_prototype(ambient_light, intensity):
    """
    Simulate Chameleon AI: Given ambient light (float, 0=dark, 1=bright)
    and intensity (float, 0-1), select a monochromatic hue (wavelength in nm).
    For demo: brighter ambient light shifts hue towards blue, dimmer towards red.
    """
    # Example: 620nm (red) to 470nm (blue)
    min_hue = 620  # nm
    max_hue = 470  # nm
    hue = min_hue + (max_hue - min_hue) * ambient_light
    return hue, intensity

if __name__ == "__main__":
    model = SimpleNeRF()
    optimizer = torch.optim.Adam(model.parameters(), lr=1e-3)
    criterion = nn.MSELoss()

    coords, targets = load_real_data()
    split = int(len(coords) * 0.8)
    train_coords, val_coords = coords[:split], coords[split:]
    train_targets, val_targets = targets[:split], targets[split:]

    train_losses, val_losses = train_model(
        model, optimizer, criterion,
        train_coords, train_targets,
        val_coords, val_targets,
        epochs=100
    )

    torch.save(model.state_dict(), "simple_nerf.pth")
    print("Model saved as simple_nerf.pth")

    ambient_light = 0.3
    test_coord = torch.tensor([[0.5, 0.5, 0.5]])
    with torch.no_grad():
        density, intensity = model(test_coord).squeeze().tolist()
    hue, final_intensity = chameleon_prototype(ambient_light, intensity)
    print(f"Chameleon AI: For ambient {ambient_light}, intensity {intensity:.2f} -> hue {hue:.1f}nm")

    # Optional: Visualize loss curves if matplotlib is available
    try:
        import matplotlib.pyplot as plt
        plt.plot(train_losses, label="Train Loss")
        plt.plot(val_losses, label="Val Loss")
        plt.xlabel("Epoch")
        plt.ylabel("Loss")
        plt.legend()
        plt.title("Training and Validation Loss")
        plt.show()
    except ImportError:
        print("matplotlib not installed, skipping loss plot.")