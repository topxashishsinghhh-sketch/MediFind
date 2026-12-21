import { useState, useEffect } from 'react';
import { Link } from 'react-router-dom';
import { useAuth } from '../context/AuthContext';
import { orderApi, prescriptionApi, productApi, staffApi } from '../services/api';
import type { Order, Prescription, Product, StaffStats } from '../services/api';
import { LeafIcon, ShieldCheckIcon, AlertTriangleIcon } from '../components/Icons';

export default function AdminAnalytics() {
  const { user, isAuthenticated, loading: authLoading } = useAuth();
  const isAdmin = user?.role === 'admin';

  const [stats, setStats] = useState<StaffStats | null>(null);
  const [products, setProducts] = useState<Product[]>([]);
  const [orders, setOrders] = useState<Order[]>([]);
  const [prescriptions, setPrescriptions] = useState<Prescription[]>([]);
  const [loading, setLoading] = useState(true);

  const loadAll = async () => {
    const [stRes, prodRes, ordRes, rxRes] = await Promise.all([
      staffApi.stats(),
      productApi.list(),
      orderApi.list(),
      prescriptionApi.list(),
    ]);
    if (stRes.data) setStats(stRes.data);
    if (prodRes.data) setProducts(prodRes.data);
    if (ordRes.data) setOrders(ordRes.data);
    if (rxRes.data) setPrescriptions(rxRes.data);
    setLoading(false);
  };

  useEffect(() => {
    if (isAuthenticated && isAdmin) {
      loadAll();
    } else if (!authLoading) {
      setLoading(false);
    }
  }, [isAuthenticated, isAdmin, authLoading]);

  if (authLoading || loading) {
    return (
      <div className="max-w-6xl mx-auto px-4 sm:px-6 py-8">
        <div className="bg-white rounded-xl border border-navy-200 p-8 h-64 animate-pulse" />
      </div>
    );
  }

  if (!isAuthenticated) {
    return (
      <div className="max-w-lg mx-auto px-4 py-16 text-center">
        <div className="bg-white rounded-xl border border-navy-200 p-8 space-y-4">
          <h1 className="text-xl font-bold text-navy">Sign in required</h1>
          <Link to="/login" className="inline-block px-5 py-2.5 rounded-lg bg-teal text-white text-sm font-semibold">
            Sign In
          </Link>
        </div>
      </div>
    );
  }

  if (!isAdmin) {
    return (
      <div className="max-w-lg mx-auto px-4 py-16 text-center">
        <div className="bg-white rounded-xl border border-rose-200 p-8 text-center space-y-4">
          <ShieldCheckIcon className="w-8 h-8 text-rose-600 mx-auto mb-3" />
          <h1 className="text-xl font-bold text-navy">Admin access required</h1>
          <p className="text-sm text-navy-600">
            Analytics dashboard is restricted to administrators.
          </p>
          <Link to="/operations" className="inline-block px-5 py-2.5 rounded-lg bg-navy text-white text-sm font-semibold hover:bg-navy-700">
            Back to Operations
          </Link>
        </div>
      </div>
    );
  }

  const totalRevenue = orders.reduce((sum, o) => sum + (o.paymentStatus === 'success' ? o.totalAmount : 0), 0);
  const avgEcoScore = products.length
    ? Math.round(products.reduce((sum, p) => sum + (p.ecoScore ?? 50), 0) / products.length)
    : 0;

  const packagingCounts = products.reduce(
    (acc, p) => {
      const key = p.packaging ?? 'unspecified';
      acc[key] = (acc[key] || 0) + 1;
      return acc;
    },
    {} as Record<string, number>
  );

  const pendingRx = prescriptions.filter((r) => r.status === 'pending').length;
  const approvedRx = prescriptions.filter((r) => r.status === 'approved').length;
  const rejectedRx = prescriptions.filter((r) => r.status === 'rejected').length;

  return (
    <div className="max-w-6xl mx-auto px-4 sm:px-6 py-8 space-y-8">
      <div className="flex items-baseline justify-between pb-4 border-b border-navy-200">
        <div>
          <h1 className="text-2xl font-bold text-navy">Admin Analytics</h1>
          <p className="text-sm text-navy-600 mt-0.5">Sustainability, sales, inventory, and prescription metrics</p>
        </div>
        <Link
          to="/operations"
          className="text-xs font-semibold text-teal-900 hover:underline"
        >
          ← Back to Operations
        </Link>
      </div>

      {/* Sustainability KPIs */}
      <div className="grid grid-cols-2 md:grid-cols-4 gap-4">
        <div className="bg-white rounded-xl border border-navy-200 p-5">
          <div className="flex items-center justify-between">
            <div>
              <div className="text-[11px] font-mono uppercase text-navy-500">Avg Eco Score</div>
              <div className="text-3xl font-bold text-navy tabular-nums">{avgEcoScore}/100</div>
            </div>
            <LeafIcon className="w-8 h-8 text-emerald-600" />
          </div>
          <div className="mt-3 text-[10px] text-navy-500">
            Average sustainability score across {products.length} products
          </div>
        </div>

        <div className="bg-white rounded-xl border border-navy-200 p-5">
          <div className="flex items-center justify-between">
            <div>
              <div className="text-[11px] font-mono uppercase text-navy-500">Recyclable Packaging</div>
              <div className="text-3xl font-bold text-navy tabular-nums">
                {packagingCounts.recyclable ?? 0}
              </div>
            </div>
            <ShieldCheckIcon className="w-8 h-8 text-teal-600" />
          </div>
          <div className="mt-3 text-[10px] text-navy-500">
            Products in recyclable packaging
          </div>
        </div>

        <div className="bg-white rounded-xl border border-navy-200 p-5">
          <div className="flex items-center justify-between">
            <div>
              <div className="text-[11px] font-mono uppercase text-navy-500">Total Revenue</div>
              <div className="text-3xl font-bold text-navy tabular-nums">₹{totalRevenue.toFixed(2)}</div>
            </div>
            <ShieldCheckIcon className="w-8 h-8 text-teal-600" />
          </div>
          <div className="mt-3 text-[10px] text-navy-500">
            From paid orders
          </div>
        </div>

        <div className="bg-white rounded-xl border border-navy-200 p-5">
          <div className="flex items-center justify-between">
            <div>
              <div className="text-[11px] font-mono uppercase text-navy-500">Active SKUs</div>
              <div className="text-3xl font-bold text-navy tabular-nums">{stats?.productCount ?? products.length}</div>
            </div>
            <LeafIcon className="w-8 h-8 text-emerald-600" />
          </div>
          <div className="mt-3 text-[10px] text-navy-500">
            Non-archived products
          </div>
        </div>
      </div>

      {/* Packaging Distribution */}
      <div className="bg-white rounded-xl border border-navy-200 p-6">
        <div className="flex items-center justify-between border-b border-navy-100 pb-3 mb-5">
          <h2 className="text-sm font-bold text-navy flex items-center gap-2">
            <LeafIcon className="w-4 h-4 text-emerald-600" />
            Packaging Distribution
          </h2>
        </div>
        <div className="grid grid-cols-2 md:grid-cols-3 gap-4">
          {[
            { key: 'recyclable', label: 'Recyclable', color: 'text-emerald-900' },
            { key: 'biodegradable', label: 'Biodegradable', color: 'text-teal-900' },
            { key: 'plastic-free', label: 'Plastic-Free', color: 'text-emerald-700' },
            { key: 'minimal', label: 'Minimal', color: 'text-teal-700' },
            { key: 'standard', label: 'Standard', color: 'text-navy-600' },
            { key: 'unspecified', label: 'Unspecified', color: 'text-slate-500' },
          ].map((pkg) => {
            const count = packagingCounts[pkg.key] || 0;
            const pct = products.length ? Math.round((count / products.length) * 100) : 0;
            return (
              <div key={pkg.key} className="p-4 rounded-lg bg-soft-grey border border-navy-100">
                <div className="flex items-center justify-between mb-2">
                  <span className={`font-mono text-[10px] font-semibold uppercase ${pkg.color}`}>
                    {pkg.label}
                  </span>
                  <span className="text-xs font-bold text-navy">{count}</span>
                </div>
                <div className="w-full bg-navy-100 rounded-full h-2">
                  <div
                    className={`bg-teal-500 h-2 rounded-full`}
                    style={{ width: `${pct}%` }}
                  />
                </div>
                <div className="text-[10px] text-navy-500 mt-1">{pct}%</div>
              </div>
            );
          })}
        </div>
      </div>

      {/* Prescription Metrics */}
      <div className="grid grid-cols-1 lg:grid-cols-3 gap-6">
        <div className="bg-white rounded-xl border border-navy-200 p-6">
          <h2 className="text-sm font-bold text-navy mb-4">Prescription Queue</h2>
          <div className="space-y-3">
            <div className="flex items-center justify-between p-3 rounded-lg bg-amber-50 border border-amber-200">
              <span className="text-sm text-amber-900">Pending Review</span>
              <span className="text-sm font-bold text-amber-900 tabular-nums">{pendingRx}</span>
            </div>
            <div className="flex items-center justify-between p-3 rounded-lg bg-emerald-50 border border-emerald-200">
              <span className="text-sm text-emerald-900">Approved</span>
              <span className="text-sm font-bold text-emerald-900 tabular-nums">{approvedRx}</span>
            </div>
            <div className="flex items-center justify-between p-3 rounded-lg bg-rose-50 border border-rose-200">
              <span className="text-sm text-rose-900">Rejected</span>
              <span className="text-sm font-bold text-rose-900 tabular-nums">{rejectedRx}</span>
            </div>
          </div>
        </div>

        {/* Order Status */}
        <div className="bg-white rounded-xl border border-navy-200 p-6">
          <h2 className="text-sm font-bold text-navy mb-4">Order Status</h2>
          <div className="space-y-3">
            {[['pending', 'Paid', 'Processing', 'Dispatched', 'Delivered', 'Cancelled'] as const].map((status) => {
              const count = orders.filter((o) => o.status === status).length;
              return (
                <div key={status} className="flex items-center justify-between p-2 text-xs border-b border-navy-50 last:border-0">
                  <span className="text-navy-600 capitalize">{status}</span>
                  <span className="text-navy font-mono tabular-nums">{count}</span>
                </div>
              );
            })}
          </div>
        </div>

        {/* Low Stock / Expiry */}
        <div className="bg-white rounded-xl border border-navy-200 p-6">
          <h2 className="text-sm font-bold text-navy mb-4">Inventory Alerts</h2>
          <AlertTriangleIcon className="w-5 h-5 text-amber-600 mb-3" />
          <div className="space-y-2 text-xs">
            <div className="flex items-center justify-between p-2 rounded-lg bg-amber-50 border border-amber-200">
              <span className="text-amber-900">Near-expiry batches</span>
              <span className="text-amber-900 font-mono tabular-nums">{stats?.expiryAlertCount ?? 0}</span>
            </div>
            <div className="flex items-center justify-between p-2 rounded-lg bg-rose-50 border border-rose-200">
              <span className="text-rose-900">Low-stock batches</span>
              <span className="text-rose-900 font-mono tabular-nums">{stats?.lowStockAlertCount ?? 0}</span>
            </div>
          </div>
        </div>
      </div>
    </div>
  );
}
