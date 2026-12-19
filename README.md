# MediFind — Online Pharmacy & Healthcare Platform

A modern, full-stack online pharmacy and healthcare e-commerce platform inspired by PharmEasy, hardened for production deployment on Kubernetes.

## Architecture

```
┌─────────────────────────────────────────────────────────────────┐
│                      React 19 Frontend                          │
│   (TypeScript, Tailwind v4, React Router v7, Vite)              │
└──────────────────────────┬──────────────────────────────────────┘
                           │ REST API (JSON) + JWT Auth
                           ▼
┌─────────────────────────────────────────────────────────────────┐
│                    C++17 Crow Backend                           │
│  Controllers → Services → Repositories → CSV Files              │
│  Custom DSA: Hash Table, BST (Expiry), Min Heap (Alerts)       │
│  Security: Argon2id, JWT (HS256), Rate Limiting, CORS, CSP     │
└─────────────────────────────────────────────────────────────────┘
                           │
                           ▼
              ┌────────────────────────┐
              │   Kubernetes (EKS/GKE) │
              │  Ingress + Cert-Manager │
              │  HPA + PDB + NetPol     │
              └────────────────────────┘
```

## Technology Stack

| Layer | Technology | Version/Notes |
|-------|------------|---------------|
| **Frontend** | React | 19.3.1 |
| | TypeScript | ~7.0.2 |
| | Tailwind CSS | 4.3.5 (v4) |
| | React Router | 7.18.5 |
| | Build Tool | Vite 8.3.6 |
| | Linting | oxlint 1.90.0 |
| **Backend** | Language | C++17 |
| | HTTP Framework | Crow (header-only) |
| | JSON | nlohmann/json (header-only) |
| | Async I/O | ASIO (standalone) |
| | Crypto | OpenSSL (HMAC-SHA256), Argon2id |
| | Build | CMake 3.20+ |
| | Testing | Google Test |
| **Storage** | CSV/Text files | Atomic writes, transaction journal |
| | Repository Pattern | SQLite-migration-ready interfaces |
| **Security** | Password Hashing | Argon2id (OWASP 2024 params) |
| | Auth Tokens | JWT HS256 (15m access, 7d refresh) |
| | Rate Limiting | Sliding window, per-IP/user |
| | CORS | Configurable origins, credentials |
| | Headers | CSP, HSTS, X-Frame-Options, etc. |
| **DevOps** | Container | Multi-stage Docker (distroless runtime) |
| | Orchestration | Kubernetes (Kustomize overlays) |
| | TLS | cert-manager + Let's Encrypt |
| | CI/CD | GitHub Actions |
| | Observability | Structured JSON logging, health checks |

## Directory Structure

```
MediFind/
├── backend/                    # C++17 Crow backend
│   ├── include/                # Headers
│   │   ├── security/           # JWT, Argon2, Rate Limiter, CORS, CSP, Logging
│   │   ├── dsa/               # Hash Table, Min Heap
│   │   ├── middleware/        # Auth middleware
│   │   ├── repositories/      # CSV repository interfaces
│   │   └── vendor/            # Vendored: crow, asio, nlohmann-json
│   ├── src/
│   │   ├── controllers/       # HTTP handlers
│   │   ├── dsa/               # DSA implementations
│   │   ├── models/            # Data models
│   │   ├── repositories/      # CSV persistence
│   │   ├── security/          # Security implementations
│   │   └── services/          # Business logic
│   ├── tests/                 # Google Test unit tests
│   ├── CMakeLists.txt
│   └── Dockerfile
├── frontend/                   # React 19 + TS frontend
│   ├── src/
│   │   ├── components/        # Reusable UI components
│   │   ├── pages/             # Page components
│   │   ├── hooks/             # Custom React hooks
│   │   ├── services/          # API client (auto token refresh)
│   │   ├── context/           # AuthContext, CartContext
│   │   ├── types/             # TypeScript types
│   │   └── assets/
│   ├── nginx.conf             # Production nginx config
│   ├── package.json
│   └── Dockerfile
├── k8s/                        # Kubernetes manifests (Kustomize)
│   ├── base/                   # Base resources
│   ├── overlays/
│   │   ├── staging/            # Staging environment
│   │   └── production/         # Production environment
│   └── kustomization.yaml
├── .github/workflows/          # CI/CD pipeline
├── docker-compose.yml          # Local development
├── Dockerfile.backend / Dockerfile.frontend
└── README.md
```

## Security Hardening (Production-Ready)

### Authentication & Authorization
- **Argon2id** password hashing (memory=19MB, iterations=2, parallelism=1)
- **JWT HS256** tokens: 15-min access + 7-day refresh with rotation
- **Token revocation** via JTI blacklist (logout, password change)
- **Role-based access**: Admin > Employee > Customer

### Transport & Network Security
- **TLS 1.3** via cert-manager (Let's Encrypt)
- **HSTS** with preload, **CSP** strict policy
- **CORS** locked to explicit origins, credentials enabled
- **NetworkPolicy**: ingress-only from nginx, egress restricted

### Application Security
- **Rate limiting**: Sliding window per endpoint (auth: 5/15min, API: 100/min)
- **Input validation**: Strict JSON parsing, field allowlists
- **Security headers**: X-Frame-Options: DENY, X-Content-Type-Options: nosniff, Referrer-Policy, Permissions-Policy
- **Structured audit logging**: All sensitive operations logged with trace IDs

### Infrastructure Security
- **Non-root containers** (UID 1000/101)
- **Read-only root filesystem** (where possible)
- **Drop all capabilities**, no privilege escalation
- **Secrets** via Kubernetes Secrets (JWT secret, DB passwords)
- **PodDisruptionBudgets** for HA during maintenance

## User Roles

### Customer
- Registration/login with JWT, browse medicines, search/filter, cart, checkout
- Prescription upload, address management, order history, tracking
- Auto token refresh, secure logout with revocation

### Employee
- Login, dashboard, product search, inventory, order processing
- Prescription review (approve/reject/clarify), expiry alerts, restock requests
- Elevated API access for inventory operations

### Admin
- Full dashboard, analytics, employee/product/batch management
- Inventory control, purchase approvals, reports, audit logs, backup
- User management, system configuration

## Key Features

- **Role-based access control** enforced in backend middleware
- **Custom DSA implementations**: Hash Table (O(1) lookup), BST (expiry indexing), Min Heap (alerts)
- **FEFO inventory** (First Expired, First Out) batch allocation with atomic reservation
- **Prescription workflow** with review queue (pending/approved/rejected/clarification)
- **Simulated payment** (demo only, clearly marked, no real card data)
- **Stock reservation** with automatic release on failure/cancellation
- **CSV persistence** with atomic writes, transaction journal, thread-safe
- **Audit logs** for all sensitive operations with trace correlation
- **Health/readiness/startup probes** for Kubernetes
- **Horizontal Pod Autoscaling** based on CPU/memory
- **Multi-environment Kustomize** (staging/production)

## Quick Start (Local Development)

### Prerequisites
- Docker + Docker Compose
- Node.js 20+ (for frontend dev)
- CMake 3.20+, GCC 13+ (for backend dev)

### Using Docker Compose
```bash
# Build and start all services
docker-compose up --build

# Backend: http://localhost:8080
# Frontend: http://localhost:5173
```

### Manual Backend Build (Linux/macOS)
```bash
cd backend
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j$(nproc)
./build/bin/medifind-server
```

### Manual Frontend Build
```bash
cd frontend
npm install
npm run dev      # Dev server at http://localhost:5173
npm run build    # Production build in dist/
```

## Demo Accounts (Seeded on First Run)

| Role | Email | Password |
|------|-------|----------|
| Admin | admin@medifind.demo | Admin@123! |
| Employee | employee@medifind.demo | Emp@123! |
| Customer | customer@medifind.demo | Cust@123! |

## Configuration (Environment Variables)

### Backend
| Variable | Description | Default |
|----------|-------------|---------|
| `JWT_SECRET` | **Required** 32+ char secret for JWT signing | (dev only) |
| `JWT_ISSUER` | JWT issuer claim | `medifind` |
| `ACCESS_TOKEN_TTL` | Access token lifetime (seconds) | `900` (15m) |
| `REFRESH_TOKEN_TTL` | Refresh token lifetime (seconds) | `604800` (7d) |
| `CORS_ORIGINS` | Comma-separated allowed origins | `*` (dev) |
| `ENVIRONMENT` | `production` enables HSTS, strict CSP | `development` |
| `LOG_LEVEL` | `trace`, `debug`, `info`, `warn`, `error` | `info` |
| `PORT` | HTTP server port | `8080` |

### Frontend
| Variable | Description | Default |
|----------|-------------|---------|
| `VITE_API_BASE` | Backend API base URL | `http://localhost:8080/api` |

## Kubernetes Deployment

### Prerequisites
- Kubernetes cluster (EKS/GKE/AKS) v1.28+
- `kubectl` configured
- `kustomize` installed
- Ingress controller (NGINX)
- cert-manager for TLS

### Install cert-manager
```bash
kubectl apply -f https://github.com/cert-manager/cert-manager/releases/download/v1.13.0/cert-manager.yaml
kubectl apply -f - <<EOF
apiVersion: cert-manager.io/v1
kind: ClusterIssuer
metadata:
  name: letsencrypt-prod
spec:
  acme:
    server: https://acme-v02.api.letsencrypt.org/directory
    email: admin@example.com
    privateKeySecretRef:
      name: letsencrypt-prod-key
    solvers:
    - http01:
        ingress:
          class: nginx
EOF
```

### Deploy Staging
```bash
# Update image tags in k8s/overlays/staging/kustomization.yaml
kustomize build k8s/overlays/staging | kubectl apply -f -
```

### Deploy Production
```bash
# Update image tags in k8s/overlays/production/kustomization.yaml
kustomize build k8s/overlays/production | kubectl apply -f -
```

### Verify Deployment
```bash
kubectl get pods -n medifind
kubectl get ingress -n medifind
kubectl logs -n medifind -l app=medifind-backend --tail=100
```

### Secrets Management
```bash
# Generate JWT secret
openssl rand -base64 32

# Create secret (replace with your values)
kubectl create secret generic medifind-secrets -n medifind \
  --from-literal=JWT_SECRET="your-generated-secret" \
  --dry-run=client -o yaml | kubectl apply -f -
```

## CI/CD Pipeline (GitHub Actions)

The workflow (`.github/workflows/ci-cd.yaml`) handles:

1. **Backend**: Build → Test (Google Test) → Security scan
2. **Frontend**: Lint → Type-check → Build → Test
3. **Docker**: Multi-arch build → Push to GHCR with cache
4. **Deploy Staging**: Auto-deploy `develop` branch
5. **Deploy Production**: Tag-triggered (`v*.*.*`) with approval
6. **Release**: Auto-generate changelog on tag

### Required GitHub Secrets
| Secret | Description |
|--------|-------------|
| `STAGING_KUBECONFIG` | Base64-encoded kubeconfig for staging cluster |
| `PRODUCTION_KUBECONFIG` | Base64-encoded kubeconfig for production cluster |

## Monitoring & Observability

### Health Endpoints
- `GET /api/health` — Liveness probe (always returns 200 if process alive)
- `GET /api/ready` — Readiness probe (checks dependencies)

### Structured Logging
All logs are JSON with fields:
```json
{
  "timestamp": "2026-12-18T12:00:00.000Z",
  "level": "INFO",
  "service": "medifind-backend",
  "logger": "http",
  "message": "GET /api/products 200",
  "fields": { "http_method": "GET", "http_path": "/api/products", "http_status": 200, "latency_ms": 15 },
  "trace_id": "abc123...",
  "span_id": "def456..."
}
```

### Metrics (Prometheus)
- `/metrics` endpoint (add prometheus-cpp for custom metrics)
- Standard process metrics via kube-state-metrics

### Distributed Tracing
- `X-Trace-ID` and `X-Span-ID` headers propagated through all requests
- Correlate frontend → ingress → backend logs

## API Reference

### Authentication
| Method | Endpoint | Description |
|--------|----------|-------------|
| POST | `/api/auth/register` | Register new user |
| POST | `/api/auth/login` | Login, returns access+refresh tokens |
| POST | `/api/auth/refresh` | Refresh access token |
| GET | `/api/auth/me` | Get current user |
| POST | `/api/auth/logout` | Revoke tokens |

### Products
| Method | Endpoint | Auth | Description |
|--------|----------|------|-------------|
| GET | `/api/products` | Optional | List products (filter: `?category=medicine`) |
| GET | `/api/products/:id` | Optional | Product details with batches |
| POST | `/api/products` | Admin | Create product |
| POST | `/api/batches` | Employee+ | Create batch |

### Inventory
| Method | Endpoint | Auth | Description |
|--------|----------|------|-------------|
| GET | `/api/inventory/stock/:id` | Optional | Available stock for product |
| POST | `/api/inventory/reserve` | Customer+ | FEFO reserve stock |
| GET | `/api/inventory/expiry-alerts` | Employee+ | Expired batch alerts |
| GET | `/api/inventory/low-stock` | Employee+ | Low stock alerts |

### Orders
| Method | Endpoint | Auth | Description |
|--------|----------|------|-------------|
| GET | `/api/orders` | Customer+ | List orders (own or all for admin) |
| GET | `/api/orders/:id` | Customer+ | Order details |
| POST | `/api/orders` | Customer | Create order with FEFO |
| POST | `/api/orders/:id/cancel` | Customer+ | Cancel order (releases stock) |
| POST | `/api/orders/:id/pay` | Customer+ | Simulated payment (deducts stock) |
| POST | `/api/orders/:id/processing` | Employee+ | Mark processing |
| POST | `/api/orders/:id/dispatched` | Employee+ | Mark dispatched |
| POST | `/api/orders/:id/delivered` | Employee+ | Mark delivered |

## Development Phases

| Phase | Focus | Status |
|-------|-------|--------|
| 1 | Project structure, CMake, Vite, design system | ✅ |
| 2 | Customer frontend with sample data | ✅ |
| 3 | Backend foundation: models, repos, auth | ✅ |
| 4 | Products, batches, inventory, DSA, FEFO | ✅ |
| 5 | Cart, checkout, orders, prescriptions, payments | ✅ |
| 6 | Admin/Employee dashboards, suppliers, reports | 🔄 Partial |
| 7 | **Security hardening, K8s, CI/CD, observability** | ✅ **Complete** |

## License

Portfolio project — educational use only. Not a licensed pharmacy. Simulated payments are demonstrations only.

## Contributing

1. Fork the repository
2. Create a feature branch
3. Run tests: `ctest` (backend), `npm test` (frontend)
4. Ensure linting passes: `oxlint` (frontend), `cmake --build build --target medifind-tests` (backend)
5. Submit a pull request

---

**Security Note**: This project implements production-grade security patterns. For actual production use, conduct a professional penetration test and compliance review (HIPAA, GDPR, PCI-DSS as applicable).