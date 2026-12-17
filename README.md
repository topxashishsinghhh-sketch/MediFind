# MediFind — Online Pharmacy, FEFO Inventory & Consensual Rx Platform

**MediFind** is a full-stack online pharmacy and clinical inventory management platform engineered with a **C++17 / Crow** REST backend, **SQLite3** ACID persistence, custom C++ data structures, **Three.js** interactive 3D product inspection, and a **React 19 + TypeScript + Tailwind CSS v4** storefront.

---

## Interconnected System Architecture & Workflow

```mermaid
flowchart LR
    subgraph Client["React 19 + TypeScript + Three.js Frontend"]
        UI_Catalog["Storefront & Catalogue\n(Home / Medicines / Healthcare)"]
        UI_3D["Product Details & 3D Viewer\n(Three.js OrbitControls)"]
        UI_Rx["Consensual Rx Planner\n(1d / 2d / 1w Supply)"]
        UI_Cart["Cart & Checkout\n(Address + Simulated Payment)"]
        UI_Ops["Staff / Admin Console\n(Alerts, Fulfillment, Audit)"]
        API["Typed API Client\n(Bearer Token + Vite Proxy)"]
    end

    subgraph Security["Crow HTTP Middleware"]
        CORS["CORS Handler"]
        RBAC["AuthMiddleware & RBAC\n(Customer / Employee / Admin)"]
    end

    subgraph Controllers["REST Controllers (nlohmann/json)"]
        C_Auth["auth_controller\n(/auth, /addresses, /audit-logs)"]
        C_Prod["product_controller\n(/products, /batches, /inventory)"]
        C_Order["order_controller\n(/orders, /staff/stats)"]
        C_Rx["prescription_controller\n(/prescriptions, /calculate-supply)"]
    end

    subgraph Services["Business Logic & Custom DSA"]
        S_Auth["AuthService\n(PBKDF2-SHA256 + Sessions)"]
        S_Prod["ProductService\n(HashTable O(1) Cache)"]
        S_Inv["InventoryService\n(ExpiryBST -> FEFO Allocation)"]
        S_Exp["ExpiryService\n(MinHeap Priority Alerts)"]
        S_Ord["OrderService\n(Atomic Stock Reservation)"]
        S_Rx["PrescriptionService\n(Consent & Exact-Rx Math)"]
    end

    subgraph Persistence["SQLite3 ACID Storage (WAL + Foreign Keys + CHECK)"]
        DB[("medifind.db\nusers, sessions, products, batches,\norders, order_items, addresses,\nprescriptions, prescription_items, audit_logs")]
    end

    UI_Catalog & UI_3D & UI_Rx & UI_Cart & UI_Ops --> API
    API --> CORS --> RBAC
    RBAC --> C_Auth & C_Prod & C_Order & C_Rx
    C_Auth --> S_Auth
    C_Prod --> S_Prod & S_Inv & S_Exp
    C_Order --> S_Ord & S_Inv
    C_Rx --> S_Rx & S_Inv
    S_Auth & S_Prod & S_Inv & S_Exp & S_Ord & S_Rx --> DB
```

### Checkout, FEFO Allocation & Consensual Rx Flow

```mermaid
flowchart TD
    Start(["Customer Action"]) --> Choice{"Flow"}
    Choice -->|Upload Prescription| Consent{"Explicit Consent\nChecked?"}
    Consent -->|No| RejectConsent["400 Bad Request\n(Consent Required)"]
    Consent -->|Yes| PharmReview["Pharmacist Review\n(/operations)"]
    PharmReview -->|Approved| Calc["Calculate 1d / 2d / 7d Supply\n(Exact Rx Match Only, No Substitution)"]
    Calc --> AddCart["Add Exact Units to Cart"]

    Choice -->|Direct Browse| AddCart
    AddCart --> Checkout["POST /api/orders\n(Authenticated)"]
    Checkout --> TxBegin["SQLite BEGIN IMMEDIATE"]
    TxBegin --> FEFO["ExpiryBST In-Order Traversal\n(Skip Expired & Blocked Batches)"]
    FEFO --> StockOK{"Sufficient\nStock?"}
    StockOK -->|No| TxRollback["ROLLBACK\n(Zero Partial Reservations)"]
    StockOK -->|Yes| Reserve["Reserve Batch Stock &\nInsert Order + OrderItems"]
    Reserve --> TxCommit["COMMIT"]
    TxCommit --> Pay{"Simulated Payment"}
    Pay -->|Success| Deduct["Deduct Physical Stock\n& Log Audit Event"]
    Pay -->|Declined / Cancelled| Release["Release Reserved Stock\n& Mark Failed / Refunded"]
```

---

## Key Features Provided

### Customer Experience
- **Live Search & Filtering**: Filter medicines (Rx vs. OTC) and healthcare devices against live batch availability and lowest active FEFO pricing.
- **Interactive 3D Product Inspection**: Rotate and zoom procedural 3D models (amber Rx bottles, blister packs, diagnostic devices, first-aid kits) powered by **Three.js**, with a 2D card toggle and live FEFO batch table.
- **Consensual Prescription Supply Calculator**:
  - Patients explicitly consent before MediFind stores or reads their prescription.
  - Once verified by a pharmacist, customers can compute exact **1-day, 2-day, or 1-week** tablet/capsule counts from their prescribed dosage schedule and add that exact quantity to their cart.
  - **Clinical Safety Guardrail**: Strictly deterministic math on the verified prescription—never substitutes or recommends different medications.
- **Cart, Address Book & Atomic Checkout**: Multi-step checkout with saved SQLite addresses, simulated payment (including a failure-rollback test toggle), and real-time order status tracking.

### Staff & Admin Operations (`/operations`)
- **Min-Heap Priority Alerts**: Surfaces the most urgent near-expiry batches ($\le 90$ days) and low-stock batches ($\le 10$ units) in $O(\log n)$ priority order.
- **Order Fulfillment & Rx Verification**: Advance paid orders (`paid → processing → dispatched → delivered`) and approve/reject customer prescriptions.
- **Catalog, Batch & Audit Management**: Create products, receive new FEFO batches, and inspect the security `audit_logs` trail.

---

## Languages & Technology Stack

| Layer | Languages & Technologies |
|---|---|
| **Backend Core** | **C++17**, **Crow** (v1.2.1), **Standalone Asio**, `nlohmann/json` |
| **Database** | **SQLite3** (C amalgamation 3.49.1, WAL mode, `PRAGMA foreign_keys = ON`, `CHECK` constraints) |
| **Security** | Custom **PBKDF2-HMAC-SHA256** salted password hasher, Bearer session tokens, Crow `AuthMiddleware` RBAC |
| **Frontend** | **TypeScript**, **React 19**, **Tailwind CSS v4**, **React Router v7**, **Three.js**, **Vite 8** |
| **Build & CI/CD** | **CMake** (`FetchContent`), **Docker** multi-stage builds, **GitHub Actions** (`ci.yml`), `oxlint` |

---

## Engineering Effort & Highlights

1. **Zero-to-Production Persistence Migration**: Replaced in-memory CSV file rewrites with normalized **SQLite3** tables behind abstract repository interfaces (`IUserRepository`, `IProductRepository`, `IBatchRepository`, `IOrderRepository`, `IPrescriptionRepository`, `IAddressRepository`, `IAuditRepository`) and `ITransactionManager`.
2. **Real DSA Wired into Production Paths**:
   - `HashTable<K, V>` (`include/dsa/hash_table.h`) provides $O(1)$ product lookup caching in `ProductService`.
   - `ExpiryBST` (`include/dsa/bst.h`) orders product batches chronologically for FEFO allocation in `InventoryService`.
   - `MinHeap` (`include/dsa/min_heap.h`) prioritizes urgent expiry and low-stock alerts in `ExpiryService`.
3. **Security Hardening**: Replaced unauthenticated substring-parsed endpoints with `nlohmann::json::parse`, strict RBAC (`customer` / `employee` / `admin`), customer-scoped address/order/prescription ownership checks, and PBKDF2-HMAC-SHA256 hashing.
4. **Automated Verification**: **31 C++ unit tests** (`medifind-tests` via CTest) covering DSA edge cases, SQLite constraints, FEFO allocation, transactional rollback, and consensual prescription math, plus `oxlint` and `vite build` checks.

---

## Build & Run

### Backend (CMake + C++17)

```bash
cd backend
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
ctest --test-dir build --output-on-failure
./build/bin/medifind-server
```

### Frontend (React 19 + Vite)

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

---

## Future Implications & Roadmap

- **External `.glb` Photorealistic Packaging**: Extend `ProductViewer3D` to load vendor-supplied `.glb` assets with WebXR / AR mobile preview.
- **Encrypted Prescription Document Storage**: Add server-side multipart upload with AES-256 encryption at rest and signed time-limited pharmacist preview URLs.
- **Refill Reminders & Adherence Schedules**: Automated notification jobs when a 7-day or 30-day verified prescription supply is nearing completion.
- **PostgreSQL + Redis Horizontal Scaling**: Swap `Sqlite*Repository` implementations for `libpqxx` behind the existing `I*Repository` interfaces for multi-instance cloud deployments.

---

## Disclaimer

Fictional demonstration data is used throughout. MediFind is a software engineering portfolio project and is not a licensed pharmacy or medical advice provider. Simulated payments are for demonstration only.
