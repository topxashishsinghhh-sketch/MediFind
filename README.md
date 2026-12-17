# MediFind — Online Pharmacy & Batch-Verified Healthcare Platform

A full-stack online pharmacy and inventory platform featuring a **C++17 / Crow** REST API, **SQLite3** ACID persistence, **FEFO (First Expired, First Out)** batch allocation, custom C++ data structures, and a **React 19 + TypeScript + Tailwind CSS v4** storefront.

## Architecture

```
React 19 Frontend (TypeScript + Tailwind CSS v4 + Vite)
    ↓ REST API (JSON + Bearer Auth)
C++17 Backend (Crow + Standalone Asio + nlohmann/json)
    ↓ Controllers → Services (DSA: HashTable, ExpiryBST, MinHeap) → Repository Interfaces
SQLite3 Database (WAL mode, Foreign Keys, CHECK constraints, ACID Transactions)
```

## Technology Stack

| Layer | Technology |
|---|---|
| Frontend | React 19, TypeScript, Tailwind CSS v4, React Router v7, Vite 8 |
| Backend | C++17, Crow (v1.2.1), Standalone Asio, `nlohmann/json`, CMake `FetchContent` |
| Database | SQLite3 (amalgamation 3.49.1) with `I*Repository` interfaces & `ITransactionManager` |
| Security | PBKDF2-HMAC-SHA256 salted password hashing, Bearer session tokens, RBAC middleware |
| Testing | 30 C++ unit tests (`medifind-tests` via CTest) covering DSA, repositories, and services |
| DevOps | Multi-stage Dockerfiles, `docker-compose.yml`, GitHub Actions CI |

## Key Implemented Features

- **FEFO Batch Inventory**: `InventoryService` indexes batches by expiry date using a custom `ExpiryBST` and allocates earliest-expiry active stock first, automatically excluding expired or blocked batches.
- **Atomic Checkout & Stock Reservation**: `OrderService::createOrder` wraps multi-item FEFO batch reservation, order creation, and `order_items` insertion in a SQLite `BEGIN IMMEDIATE` transaction with automatic rollback on insufficient stock or payment failure.
- **Custom C++ Data Structures**:
  - `HashTable<K, V>` (`include/dsa/hash_table.h`): Separate-chaining hash table with dynamic rehashing used for $O(1)$ product lookup caching.
  - `ExpiryBST` (`include/dsa/bst.h`): Binary Search Tree indexing batches by `expiryDate` for chronological FEFO traversal.
  - `MinHeap` (`include/dsa/min_heap.h`): Priority queue powering `ExpiryService` near-expiry and low-stock alerts.
- **Authentication & RBAC**:
  - `PasswordHasher`: PBKDF2-HMAC-SHA256 with per-user random salt and constant-time comparison.
  - `AuthMiddleware`: Enforces authentication and `customer` / `employee` / `admin` role checks across orders, addresses, inventory alerts, catalog/batch creation, and audit logs.
- **Storefront & Operations UI**:
  - Customer flows: live catalogue search/filtering, product batch transparency table, cart, address management, simulated checkout (including failure-rollback toggle), and order tracking.
  - Staff/Admin console (`/operations`): KPI metrics, Min-Heap expiry/low-stock alerts, order fulfillment queue, product/batch creation, and security audit log.

## Build & Run

### Backend (CMake + C++17)

CMake automatically fetches Crow, Standalone Asio, and the SQLite3 amalgamation via `FetchContent`.

```bash
cd backend
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
ctest --test-dir build --output-on-failure
```

Start the API server (listens on `http://localhost:8080`):

```bash
./build/bin/medifind-server
```

### Frontend (React + Vite)

```bash
cd frontend
npm ci
npm run lint
npm run build
npm run dev   # http://localhost:5173 (proxies /api -> localhost:8080)
```

### Demo Accounts (Seeded on First Run)

| Role | Email | Password |
|---|---|---|
| Customer | `customer@medifind.demo` | `Cust123!` |
| Employee | `employee@medifind.demo` | `Emp123!` |
| Admin | `admin@medifind.demo` | `Admin123!` |

## Disclaimer

Fictional demonstration data is used throughout. MediFind is a software engineering portfolio project, not a licensed pharmacy or medical advice provider. Simulated payments are for demonstration only.
