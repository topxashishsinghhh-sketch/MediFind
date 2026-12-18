export type UserRole = 'customer' | 'employee' | 'admin';

export interface User {
  id: number;
  email: string;
  role: UserRole;
  fullName: string;
  phone: string;
  createdAt: string;
}

export interface Product {
  id: number;
  name: string;
  brand: string;
  category: 'medicine' | 'healthcare';
  manufacturer: string;
  strength: string;
  dosageForm: string;
  prescriptionRequired: boolean;
  description: string;
  imageUrl: string;
  whereToUse?: string;
  howWhenToUse?: string;
  safeAgeGroup?: string;
  restrictedAgeGroup?: string;
  restrictionLevel?: 'otc' | 'rx' | 'extreme_rx';
  isArchived: boolean;
  createdAt: string;
  availableStock?: number;
  minPrice?: number;
}

export interface Batch {
  id: number;
  productId: number;
  manufacturingDate: string;
  expiryDate: string;
  purchasePrice: number;
  sellingPrice: number;
  physicalQuantity: number;
  reservedQuantity: number;
  blockedQuantity: number;
  supplierId: number;
  isExpired: boolean;
  isBlocked: boolean;
  availableStock: number;
}

export interface ProductWithBatches extends Product {
  batches: Batch[];
}

export interface CartItem {
  productId: number;
  quantity: number;
}

export interface OrderItem {
  id: number;
  orderId: number;
  productId: number;
  batchId: number;
  quantity: number;
  unitPrice: number;
  totalPrice: number;
}

export interface Order {
  id: number;
  customerId: number;
  status: string;
  totalAmount: number;
  paymentStatus: string;
  createdAt: string;
  updatedAt: string;
  deliveryAddress: string;
  items: OrderItem[];
}

export interface Address {
  id: number;
  customerId: number;
  label: string;
  street: string;
  city: string;
  state: string;
  postalCode: string;
  phone: string;
  isDefault: boolean;
}

export interface InventoryAlert {
  priority: number;
  batchId: number;
  productId: number;
  type: 'expiry' | 'low_stock';
  message: string;
}

export interface StaffStats {
  productCount: number;
  orderCount: number;
  activeOrders: number;
  inventoryValue: number;
  revenue: number;
  expiryAlertCount: number;
  lowStockAlertCount: number;
}

export interface AuditLog {
  id: number;
  userId: number;
  action: string;
  entityType: string;
  entityId: number;
  details: string;
  createdAt: string;
}

export interface PrescriptionItem {
  id: number;
  prescriptionId: number;
  productId: number;
  dosePerIntake: number;
  intakesPerDay: number;
  maxDays: number;
}

export interface Prescription {
  id: number;
  customerId: number;
  orderId: number;
  doctorName: string;
  notes: string;
  filePath: string;
  fileName?: string;
  mimeType?: string;
  hasFile?: boolean;
  consentGiven: boolean;
  consentTimestamp: string;
  status: 'pending' | 'approved' | 'rejected';
  reviewerId: number;
  decisionReason: string;
  createdAt: string;
  reviewedAt: string;
  items: PrescriptionItem[];
}

export interface SupplyCalculation {
  prescriptionId: number;
  productId: number;
  productName: string;
  days: number;
  dosePerIntake: number;
  intakesPerDay: number;
  maxDays: number;
  unitsNeeded: number;
  availableStock: number;
  canFulfill: boolean;
}

export interface ApiResponse<T> {
  data?: T;
  error?: string;
  message?: string;
  status?: number;
}

const API_BASE =
  (import.meta.env.VITE_API_BASE as string | undefined) ??
  (import.meta.env.DEV ? '/api' : 'http://localhost:8080/api');

async function request<T>(path: string, options: RequestInit = {}): Promise<ApiResponse<T>> {
  const token = localStorage.getItem('token');
  const headers: Record<string, string> = {
    'Content-Type': 'application/json',
    ...(options.headers as Record<string, string>),
  };
  if (token) {
    headers['Authorization'] = `Bearer ${token}`;
  }

  try {
    const res = await fetch(`${API_BASE}${path}`, {
      ...options,
      headers,
    });
    const body = await res.json().catch(() => ({}));
    if (!res.ok) {
      return {
        error: body.error || `Request failed (${res.status})`,
        status: res.status,
      };
    }
    return { data: body as T, message: body.message, status: res.status };
  } catch (err) {
    return { error: err instanceof Error ? err.message : 'Unable to reach MediFind server' };
  }
}

export const api = {
  get: <T>(path: string) => request<T>(path, { method: 'GET' }),
  post: <T>(path: string, body?: unknown) =>
    request<T>(path, { method: 'POST', body: body !== undefined ? JSON.stringify(body) : undefined }),
  put: <T>(path: string, body?: unknown) =>
    request<T>(path, { method: 'PUT', body: body !== undefined ? JSON.stringify(body) : undefined }),
  delete: <T>(path: string) => request<T>(path, { method: 'DELETE' }),
};

export const authApi = {
  register: (data: { email: string; password: string; fullName: string; phone: string }) =>
    api.post<{ token: string; user: User }>('/auth/register', data),
  login: (data: { email: string; password: string }) =>
    api.post<{ token: string; user: User }>('/auth/login', data),
  me: () => api.get<{ user: User }>('/auth/me'),
  logout: () => api.post<{ message: string }>('/auth/logout'),
};

export const addressApi = {
  list: async (): Promise<ApiResponse<Address[]>> => {
    const res = await api.get<{ addresses: Address[] }>('/addresses');
    return res.data ? { data: res.data.addresses } : { error: res.error };
  },
  create: (data: {
    label: string;
    street: string;
    city: string;
    state: string;
    postalCode: string;
    phone?: string;
    isDefault?: boolean;
  }) => api.post<{ address: Address }>('/addresses', data),
  remove: (id: number) => api.delete(`/addresses/${id}`),
};

export const productApi = {
  list: async (params?: {
    category?: string;
    search?: string;
    prescriptionRequired?: boolean;
  }): Promise<ApiResponse<Product[]>> => {
    const qs = new URLSearchParams();
    if (params?.category) qs.set('category', params.category);
    if (params?.search) qs.set('search', params.search);
    if (params?.prescriptionRequired !== undefined) {
      qs.set('prescriptionRequired', String(params.prescriptionRequired));
    }
    const query = qs.toString();
    const res = await api.get<{ products?: Product[] } | Product[]>(`/products${query ? `?${query}` : ''}`);
    if (res.data) {
      const items = Array.isArray(res.data) ? res.data : (res.data.products ?? []);
      return { data: items, message: res.message };
    }
    return { error: res.error };
  },
  get: (id: number) => api.get<ProductWithBatches>(`/products/${id}`),
  create: (data: {
    name: string;
    brand: string;
    category: 'medicine' | 'healthcare';
    manufacturer: string;
    strength?: string;
    dosageForm?: string;
    prescriptionRequired: boolean;
    description: string;
  }) => api.post<{ id: number; message: string }>('/products', data),
  createBatch: (data: {
    productId: number;
    manufacturingDate: string;
    expiryDate: string;
    purchasePrice: number;
    sellingPrice: number;
    physicalQuantity: number;
    supplierId?: number;
  }) => api.post<{ id: number; message: string }>('/batches', data),
};

export const orderApi = {
  list: async (): Promise<ApiResponse<Order[]>> => {
    const res = await api.get<{ orders: Order[] }>('/orders');
    return res.data ? { data: res.data.orders } : { error: res.error };
  },
  get: (id: number) => api.get<Order>(`/orders/${id}`),
  create: (data: { items: { productId: number; quantity: number }[]; deliveryAddress: string }) =>
    api.post<{ id: number; order: Order; message: string }>('/orders', data),
  pay: (id: number, simulateFailure = false) =>
    api.post<{ message?: string; status: string }>(`/orders/${id}/pay`, { simulateFailure }),
  cancel: (id: number) => api.post<{ message: string }>(`/orders/${id}/cancel`),
  markProcessing: (id: number) => api.post<{ message: string }>(`/orders/${id}/processing`),
  markDispatched: (id: number) => api.post<{ message: string }>(`/orders/${id}/dispatched`),
  markDelivered: (id: number) => api.post<{ message: string }>(`/orders/${id}/delivered`),
};

export const staffApi = {
  stats: () => api.get<StaffStats>('/staff/stats'),
  expiryAlerts: async (days = 90): Promise<ApiResponse<InventoryAlert[]>> => {
    const res = await api.get<{ alerts: InventoryAlert[] }>(`/inventory/expiry-alerts?days=${days}`);
    return res.data ? { data: res.data.alerts } : { error: res.error };
  },
  lowStockAlerts: async (threshold = 10): Promise<ApiResponse<InventoryAlert[]>> => {
    const res = await api.get<{ alerts: InventoryAlert[] }>(`/inventory/low-stock?threshold=${threshold}`);
    return res.data ? { data: res.data.alerts } : { error: res.error };
  },
  auditLogs: async (): Promise<ApiResponse<AuditLog[]>> => {
    const res = await api.get<{ logs: AuditLog[] }>('/audit-logs');
    return res.data ? { data: res.data.logs } : { error: res.error };
  },
};


export const prescriptionApi = {
  list: async (status?: string): Promise<ApiResponse<Prescription[]>> => {
    const qs = status ? `?status=${encodeURIComponent(status)}` : '';
    const res = await api.get<{ prescriptions: Prescription[] }>(`/prescriptions${qs}`);
    return res.data ? { data: res.data.prescriptions } : { error: res.error };
  },
  submit: (data: {
    doctorName: string;
    notes: string;
    filePath: string;
    fileName?: string;
    mimeType?: string;
    fileData?: string;
    consentGiven: boolean;
    items: { productId: number; dosePerIntake: number; intakesPerDay: number; maxDays: number }[];
  }) => api.post<{ id: number; prescription: Prescription; message: string }>('/prescriptions', data),
  review: (id: number, status: 'approved' | 'rejected', decisionReason: string) =>
    api.post<{ message: string }>(`/prescriptions/${id}/review`, { status, decisionReason }),
  calculateSupply: (id: number, productId: number, days: number) =>
    api.post<SupplyCalculation>(`/prescriptions/${id}/calculate-supply`, { productId, days }),
  getFile: (id: number) =>
    api.get<{ prescriptionId: number; fileName: string; mimeType: string; fileData: string }>(
      `/prescriptions/${id}/file`
    ),
};
