# MediFind — Online Pharmacy & Healthcare Platform

A full-stack online pharmacy platform with a C++17 Crow backend, SQLite database, and React 19 frontend.

## Architecture

```
React 19 Frontend (port 5173)
        │ REST API (JSON) + JWT Auth
        ▼
C++17 Crow Backend (port 8080)
  Controllers → Services → Repositories → SQLite
  Security: Argon2id, JWT, Rate Limiting, CORS
```

## Technology Stack

| Layer | Technology |
|-------|------------|
| Frontend | React 19, TypeScript, Tailwind CSS v4, Vite 8 |
| Backend | C++17, Crow, SQLite3, OpenSSL, Argon2id |
| Auth | JWT HS256 (15m access, 7d refresh) |
| Password hashing | Argon2id |

## Directory Structure

```
MediFind/
├── backend/          # C++17 Crow backend (src, include, CMakeLists.txt)
├── frontend/         # React 19 + TypeScript frontend (src, vite.config.ts)
├── k8s/              # Kubernetes manifests
├── docs/             # Documentation
├── docker-compose.yml
├── Dockerfile.backend
├── Dockerfile.frontend
└── README.md
```

## Quick Start (Local Development)

### Backend
```bash
cd backend
# Build (requires GCC/Clang with SQLite3, OpenSSL, Argon2 dev libraries)
g++ -std=c++17 -O2 -DCROW_USE_BOOST -Iinclude -Iinclude/vendor \
  -Iinclude/vendor/crow/include src/*.cpp -o bin/medifind-server \
  -lsqlite3 -lssl -lcrypto -largon2 -lws2_32 -lpthread
./bin/medifind-server
# Server runs at http://localhost:8080
```

### Frontend
```bash
cd frontend
npm install
npm run dev      # Dev server at http://localhost:5173
npm run build    # Production build
npm test         # Run vitest
```

### Using Docker Compose
```bash
docker-compose up --build
# Backend: http://localhost:8080
# Frontend: http://localhost:5173
```

## Demo Accounts (Seeded on First Run)

| Role | Email | Password |
|------|-------|----------|
| Admin | admin@medifind.demo | Admin@123! |
| Employee | employee@medifind.demo | Emp@123! |
| Customer | customer@medifind.demo | Cust@123! |

## API Endpoints

### Authentication
- `POST /api/auth/register` — Register user
- `POST /api/auth/login` — Login (returns tokens)
- `POST /api/auth/refresh` — Refresh access token
- `GET /api/auth/me` — Current user
- `POST /api/auth/logout` — Logout

### Products
- `GET /api/products` — List products (filters: `?category=`, `?search=`, `?prescriptionRequired=`)
- `GET /api/products/:id` — Product details with batches
- `POST /api/products` — Create product (Admin)
- `POST /api/batches` — Create batch (Employee+)

### Orders
- `GET /api/orders` — List orders
- `GET /api/orders/:id` — Order details
- `POST /api/orders` — Create order
- `POST /api/orders/:id/cancel` — Cancel order

### Prescriptions
- `GET /api/prescriptions` — List prescriptions
- `POST /api/prescriptions/upload` — Upload prescription
- `POST /api/prescriptions` — Submit prescription
- `GET /api/prescriptions/:id/file` — Get prescription file
- `POST /api/prescriptions/:id/calculate-supply` — Calculate days supply
- `POST /api/prescriptions/:id/review` — Review prescription (Employee+)

### Health
- `GET /api/health` — Health check
- `GET /api/ready` — Readiness check

## Environment Variables

### Backend
| Variable | Default |
|----------|---------|
| `PORT` | `8080` |
| `JWT_SECRET` | `dev-secret-change-in-production-min-32-chars` |
| `JWT_ISSUER` | `medifind` |
| `ACCESS_TOKEN_TTL` | `900` |
| `REFRESH_TOKEN_TTL` | `604800` |
| `DB_PATH` | `data/medifind.db` |
| `ENVIRONMENT` | `development` |

### Frontend
| Variable | Default |
|----------|---------|
| `VITE_API_BASE` | `http://localhost:8080/api` |

## License

Portfolio project — educational use only. Not a licensed pharmacy. Simulated payments are demonstrations only.
