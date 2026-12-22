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
  isArchived: boolean;
  createdAt: string;
  ecoScore?: number;
  packaging?: 'recyclable' | 'biodegradable' | 'plastic-free' | 'minimal';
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

export interface Prescription {
  id: number;
  customerId: number;
  orderId: number | null;
  filePath: string;
  status: 'pending' | 'approved' | 'rejected' | 'clarification_required';
  reviewerId: string | null;
  decisionReason: string | null;
  createdAt: string;
  reviewedAt: string | null;
}

export interface AuthTokens {
  accessToken: string;
  refreshToken: string;
  user: User;
}

export interface ApiResponse<T> {
  data?: T;
  error?: string;
  message?: string;
}

export interface SupplyCalculation {
  prescriptionId: number;
  productId: number;
  days: number;
  productName: string;
  dosePerIntake: number;
  intakesPerDay: number;
  maxDays: number;
  unitsNeeded: number;
  availableStock: number;
  canFulfill: boolean;
  success: boolean;
  error?: string;
}

const API_BASE = (import.meta.env.VITE_API_BASE as string | undefined) ?? 'http://localhost:8080/api';

// Token storage keys
const ACCESS_TOKEN_KEY = 'access_token';
const REFRESH_TOKEN_KEY = 'refresh_token';

function getAccessToken(): string | null {
  return localStorage.getItem(ACCESS_TOKEN_KEY);
}

function getRefreshToken(): string | null {
  return localStorage.getItem(REFRESH_TOKEN_KEY);
}

function setTokens(tokens: AuthTokens): void {
  localStorage.setItem(ACCESS_TOKEN_KEY, tokens.accessToken);
  localStorage.setItem(REFRESH_TOKEN_KEY, tokens.refreshToken);
}

function clearTokens(): void {
  localStorage.removeItem(ACCESS_TOKEN_KEY);
  localStorage.removeItem(REFRESH_TOKEN_KEY);
}

async function refreshAccessToken(): Promise<boolean> {
  const refreshToken = getRefreshToken();
  if (!refreshToken) return false;

  try {
    const res = await fetch(`${API_BASE}/auth/refresh`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ refreshToken }),
    });
    const body = await res.json();
    if (res.ok && body.accessToken && body.refreshToken && body.user) {
      setTokens({ accessToken: body.accessToken, refreshToken: body.refreshToken, user: body.user });
      return true;
    }
  } catch {
    // Ignore
  }
  clearTokens();
  return false;
}

async function request<T>(
  path: string,
  options: RequestInit = {},
  retry = true
): Promise<ApiResponse<T>> {
  const headers: Record<string, string> = {
    'Content-Type': 'application/json',
    ...(options.headers as Record<string, string>),
  };

  const accessToken = getAccessToken();
  if (accessToken) {
    headers['Authorization'] = `Bearer ${accessToken}`;
  }

  try {
    const res = await fetch(`${API_BASE}${path}`, {
      ...options,
      headers,
    });

    // Handle 401 with token refresh
    if (res.status === 401 && retry && path !== '/auth/refresh' && path !== '/auth/login' && path !== '/auth/register') {
      const refreshed = await refreshAccessToken();
      if (refreshed) {
        // Retry with new token
        const newHeaders = { ...headers, 'Authorization': `Bearer ${getAccessToken()}` };
        const retryRes = await fetch(`${API_BASE}${path}`, { ...options, headers: newHeaders });
        const retryBody = await retryRes.json().catch(() => ({}));
        if (!retryRes.ok) {
          return { error: retryBody.error || `Request failed with status ${retryRes.status}` };
        }
        return { data: retryBody as T, message: retryBody.message };
      }
    }

    const body = await res.json().catch(() => ({}));
    if (!res.ok) {
      return { error: body.error || `Request failed with status ${res.status}` };
    }
    return { data: body as T, message: body.message };
  } catch (err) {
    return { error: err instanceof Error ? err.message : 'Network error' };
  }
}

export const api = {
  get: <T>(path: string) => request<T>(path, { method: 'GET' }),
  post: <T>(path: string, body?: unknown) =>
    request<T>(path, { method: 'POST', body: body ? JSON.stringify(body) : undefined }),
  put: <T>(path: string, body?: unknown) =>
    request<T>(path, { method: 'PUT', body: body ? JSON.stringify(body) : undefined }),
  delete: <T>(path: string) => request<T>(path, { method: 'DELETE' }),
};

export const authApi = {
  register: async (data: { email: string; password: string; fullName: string; phone: string; role?: UserRole }) => {
    const res = await api.post<AuthTokens>('/auth/register', data);
    if (res.data) setTokens(res.data);
    return res;
  },
  login: async (data: { email: string; password: string }) => {
    const res = await api.post<AuthTokens>('/auth/login', data);
    if (res.data) setTokens(res.data);
    return res;
  },
  logout: async () => {
    const refreshToken = getRefreshToken();
    const accessToken = getAccessToken();
    try {
      await fetch(`${API_BASE}/auth/logout`, {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
          'Authorization': `Bearer ${accessToken}`,
        },
        body: JSON.stringify({ refreshToken }),
      });
    } catch {
      // Ignore network errors on logout
    }
    clearTokens();
    return { data: undefined, message: 'Logged out' } as ApiResponse<void>;
  },
  me: () => api.get<User>('/auth/me'),
  refresh: async () => {
    const res = await api.post<AuthTokens>('/auth/refresh', { refreshToken: getRefreshToken() });
    if (res.data) setTokens(res.data);
    return res;
  },
  getAccessToken,
  getRefreshToken,
  isAuthenticated: () => !!getAccessToken(),
};

export const productApi = {
  list: async (params?: { category?: string; search?: string; prescriptionRequired?: boolean }): Promise<ApiResponse<Product[]>> => {
    const qs = new URLSearchParams();
    if (params?.category) qs.set('category', params.category);
    if (params?.search) qs.set('search', params.search);
    if (params?.prescriptionRequired !== undefined) qs.set('prescriptionRequired', String(params.prescriptionRequired));
    const res = await api.get<{ products?: Product[] } | Product[]>(`/products?${qs.toString()}`);
    if (res.data) {
      const items = Array.isArray(res.data) ? res.data : (res.data.products ?? []);
      return { data: items, message: res.message, error: res.error };
    }
    return { error: res.error, message: res.message };
  },
  get: (id: number) => api.get<ProductWithBatches>(`/products/${id}`),
  search: (q: string) => api.get<Product[]>(`/products/search?q=${encodeURIComponent(q)}`),
  create: (data: {
    name: string; brand: string; category: 'medicine' | 'healthcare'; manufacturer: string;
    strength: string; dosageForm: string; prescriptionRequired: boolean; description: string;
    imageUrl: string; whereToUse?: string; howWhenToUse?: string; safeAgeGroup?: string;
    restrictedAgeGroup?: string; restrictionLevel?: string;
  }) => api.post<{ id: number; message: string }>('/products', data),
  createBatch: (data: {
    productId: number; manufacturingDate: string; expiryDate: string; purchasePrice: number;
    sellingPrice: number; physicalQuantity: number; supplierId?: number;
  }) => api.post<{ id: number; message: string }>('/batches', data),
};

export const cartApi = {
  get: () => api.get<{ items: CartItem[] }>('/cart'),
  add: (item: CartItem) => api.post('/cart/items', item),
  update: (productId: number, quantity: number) =>
    api.put(`/cart/items/${productId}`, { quantity }),
  remove: (productId: number) => api.delete(`/cart/items/${productId}`),
  clear: () => api.delete('/cart'),
};

export const orderApi = {
  list: () => api.get<Order[]>(`/orders`),
  get: (id: number) => api.get<Order>(`/orders/${id}`),
  create: (data: { customerId: number; items: { productId: number; quantity: number }[]; deliveryAddress: string }) =>
    api.post<{ id: number; message: string }>('/orders', data),
  cancel: (id: number) => api.post(`/orders/${id}/cancel`),
};

export const prescriptionApi = {
  list: () => api.get<Prescription[]>(`/prescriptions`),
  upload: (data: { orderId?: number; file: File }) => {
    const form = new FormData();
    if (data.orderId) form.append('orderId', String(data.orderId));
    form.append('file', data.file);
    return request<Prescription>('/prescriptions/upload', {
      method: 'POST',
      headers: {} as Record<string, string>,
      body: form,
    });
  },
  submit: (data: {
    doctorName: string; notes: string; filePath: string; fileName?: string;
    mimeType?: string; fileData?: string; consentGiven: boolean;
    items: { productId: number; dosePerIntake: number; intakesPerDay: number; maxDays: number }[];
  }) => api.post<{ id: number; prescription?: Prescription; message: string }>('/prescriptions', data),
  getFile: (rxId: number) => api.get<{
    prescriptionId: number; fileName: string; mimeType: string; fileData: string;
  }>(`/prescriptions/${rxId}/file`),
  calculateSupply: (rxId: number, productId: number, days: number) =>
    api.post<SupplyCalculation>(`/prescriptions/${rxId}/calculate-supply`, { productId, days }),
  review: (rxId: number, status: 'approved' | 'rejected', decisionReason: string) =>
    api.post<{ message: string }>(`/prescriptions/${rxId}/review`, { status, decisionReason }),
};

export const addressApi = {
  list: () => api.get<Address[]>(`/addresses`),
  add: (data: Omit<Address, 'id' | 'customerId'>) => api.post<Address>(`/addresses`, data),
  update: (id: number, data: Partial<Address>) => api.put<Address>(`/addresses/${id}`, data),
  delete: (id: number) => api.delete(`/addresses/${id}`),
  setDefault: (id: number) => api.post<Address>(`/addresses/${id}/default`, {}),
};

export const staffApi = {
  getStats: () => api.get<{ totalOrders: number; totalRevenue: number; totalUsers: number; pendingPrescriptions: number }>(`/staff/stats`),
  getOrders: () => api.get<Order[]>(`/staff/orders`),
  updateOrderStatus: (orderId: number, status: string) => api.put<Order>(`/staff/orders/${orderId}/status`, { status }),
  getInventoryAlerts: () => api.get<{ lowStock: Product[]; expiringSoon: Product[] }>(`/staff/inventory/alerts`),
  getAuditLogs: () => api.get<any[]>(`/staff/audit-logs`),
};
