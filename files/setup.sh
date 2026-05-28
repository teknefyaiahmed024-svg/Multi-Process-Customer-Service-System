#!/bin/bash
# ─────────────────────────────────────────────────────────────
#  setup.sh  –  One-click setup for WSL (Ubuntu)
#  Run once:   bash setup.sh
#  Then run:   make run
# ─────────────────────────────────────────────────────────────

set -e

echo ""
echo "============================================"
echo "  OS Project – Setup Script"
echo "============================================"
echo ""

# ── 1. Install system packages ────────────────────────────────
echo "[1/3] Installing dependencies..."
sudo apt-get update -qq
sudo apt-get install -y \
    g++ \
    make \
    git \
    libsdl2-dev \
    libgl1-mesa-dev \
    libgles2-mesa-dev \
    pkg-config

echo "      Dependencies installed ✓"

# ── 2. Clone ImGui ────────────────────────────────────────────
echo ""
echo "[2/3] Downloading ImGui library..."
if [ -d "imgui" ]; then
    echo "      imgui/ already exists, skipping clone."
else
    git clone --depth=1 https://github.com/ocornut/imgui.git
    echo "      ImGui downloaded ✓"
fi

# ── 3. Build the project ──────────────────────────────────────
echo ""
echo "[3/3] Building project..."
make
echo "      Build successful ✓"

echo ""
echo "============================================"
echo "  SETUP COMPLETE!"
echo "  Run the project with:"
echo "      make run"
echo "  OR:"
echo "      ./customer_service"
echo "============================================"
echo ""
