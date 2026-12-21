#!/bin/bash
set -e

echo "🚀 Setting up MediFind development environment..."

# Backend setup
echo "📦 Building backend..."
cd /workspaces/MediFind/backend
if [ ! -d "build" ]; then
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
fi
cmake --build build --config Debug -j$(nproc)

# Frontend setup
echo "📦 Setting up frontend..."
cd /workspaces/MediFind/frontend
if [ ! -d "node_modules" ]; then
    npm install
fi

# Create development database if not exists
echo "🗄️  Initializing development database..."
cd /workspaces/MediFind
mkdir -p data
if [ ! -f "data/medifind.db" ]; then
    # Database will be created automatically on first run
    echo "Database will be created on first backend run"
fi

echo "✅ Setup complete!"
echo ""
echo "To start backend:"
echo "  cd /workspaces/MediFind/backend && ./build/bin/medifind-server"
echo ""
echo "To start frontend (in another terminal):"
echo "  cd /workspaces/MediFind/frontend && npm run dev"
echo ""
echo "Backend API: http://localhost:8080"
echo "Frontend:    http://localhost:5173"
