import { useState, useEffect, useCallback } from 'react';
import { Link } from 'react-router-dom';
import { useAuth } from '../context/AuthContext';
import { orderApi, prescriptionApi, productApi, staffApi } from '../services/api';
import type { AuditLog, InventoryAlert, Order, Prescription, Product, StaffStats } from '../services/api';
import { AlertTriangleIcon, LeafIcon } from '../components/Icons';

export default function Dashboard() {
  const { user, isAuthenticated, loading: authLoading } = useAuth();
  const isStaff = user?.role === 'employee' || user?.role === 'admin';
  const isAdmin = user?.role === 'admin';

  const [stats, setStats] = useState<StaffStats | null>(null);
  const [expiryAlerts, setExpiryAlerts] = useState<InventoryAlert[]>([]);
  const [lowStockAlerts, setLowStockAlerts] = useState<InventoryAlert[]>([]);
  const [orders, setOrders] = useState<Order[]>([]);
  const [prescriptions, setPrescriptions] = useState<Prescription[]>([]);
  const [products, setProducts] = useState<Product[]>([]);
  const [auditLogs, setAuditLogs] = useState<AuditLog[]>([]);
  const [message, setMessage] = useState<string | null>(null);
  const [error, setError] = useState<string | null>(null);

  const [newProduct, setNewProduct] = useState({
    name: '',
    brand: '',
    category: 'medicine' as 'medicine' | 'healthcare',
    manufacturer: '',
    strength: '',
    dosageForm: '',
    prescriptionRequired: false,
    description: '',
  });

  const [newBatch, setNewBatch] = useState({
    productId: 1,
    manufacturingDate: '2026-01-01',
    expiryDate: '2028-06-01',
    purchasePrice: 5,
    sellingPrice: 12,
    physicalQuantity: 50,
  });

  const loadAll = useCallback(async () => {
    const [stRes, expRes, lowRes, ordRes, prodRes, rxRes] = await Promise.all([
      staffApi.stats(),
      staffApi.expiryAlerts(90),
      staffApi.lowStockAlerts(10),
      orderApi.list(),
      productApi.list(),
      prescriptionApi.list(),
    ]);
    if (stRes.data) setStats(stRes.data);
    if (expRes.data) setExpiryAlerts(expRes.data);
    if (lowRes.data) setLowStockAlerts(lowRes.data);
    if (ordRes.data) setOrders(ordRes.data);
    if (rxRes.data) setPrescriptions(rxRes.data);
    if (prodRes.data) {
      setProducts(prodRes.data);
      if (prodRes.data.length > 0) {
        setNewBatch((b) => ({ ...b, productId: prodRes.data![0].id }));
      }
    }
    if (isAdmin) {
      const audRes = await staffApi.auditLogs();
      if (audRes.data) setAuditLogs(audRes.data);
    }
  }, [isAdmin]);

  useEffect(() => {
    if (isAuthenticated && isStaff) {
      loadAll();
    }
  }, [isAuthenticated, isStaff, loadAll]);

  const advanceOrder = async (orderId: number, action: 'processing' | 'dispatched' | 'delivered') => {
    setError(null);
    setMessage(null);
    const fn =
      action === 'processing'
        ? orderApi.markProcessing
        : action === 'dispatched'
        ? orderApi.markDispatched
        : orderApi.markDelivered;
    const res = await fn(orderId);
    if (res.error) setError(res.error);
    else {
      setMessage(`Order #${orderId} updated to ${action}.`);
      loadAll();
    }
  };

  const reviewRx = async (rxId: number, status: 'approved' | 'rejected') => {
    setError(null);
    setMessage(null);
    const res = await prescriptionApi.review(
      rxId,
      status,
      status === 'approved' ? 'Pharmacist verified schedule' : 'Clarification required'
    );
    if (res.error) setError(res.error);
    else {
      setMessage(`Prescription #${rxId} ${status}.`);
      loadAll();
    }
  };

  const openRxFile = async (rxId: number) => {
    setError(null);
    const res = await prescriptionApi.getFile(rxId);
    if (res.error || !res.data) {
      setError(res.error || 'No medical file attached.');
      return;
    }
    const dataUrl = `data:${res.data.mimeType};base64,${res.data.fileData}`;
    const win = window.open();
    if (win) {
      win.document.write(
        `<title>${res.data.fileName}</title><iframe src="${dataUrl}" style="border:0;width:100%;height:100vh;"></iframe>`
      );
    }
  };

  const handleCreateProduct = async (e: React.FormEvent) => {
    e.preventDefault();
    setError(null);
    setMessage(null);
    const res = await productApi.create(newProduct);
    if (res.error) setError(res.error);
    else {
      setMessage(`Product #${res.data?.id} created.`);
      setNewProduct({
        name: '',
        brand: '',
        category: 'medicine',
        manufacturer: '',
        strength: '',
        dosageForm: '',
        prescriptionRequired: false,
        description: '',
      });
      loadAll();
    }
  };

  const handleCreateBatch = async (e: React.FormEvent) => {
    e.preventDefault();
    setError(null);
    setMessage(null);
    const res = await productApi.createBatch(newBatch);
    if (res.error) setError(res.error);
    else {
      setMessage(`Batch #${res.data?.id} added to FEFO inventory.`);
      loadAll();
    }
  };

  if (authLoading) {
    return (
      <div className="max-w-7xl mx-auto px-4 py-10">
        <div className="bg-white rounded-xl border border-navy-200 p-8 h-56 animate-pulse" />
      </div>
    );
  }

  if (!isAuthenticated || !isStaff) {
    return (
      <div className="max-w-lg mx-auto px-4 py-16 text-center">
        <div className="bg-white rounded-xl border border-navy-200 p-8 space-y-4">
          <h1 className="text-xl font-bold text-navy">Staff or Admin Access Required</h1>
          <p className="text-sm text-navy-600">
            Sign in with an Employee or Administrator account to view operations, Min-Heap alerts, and order fulfillment.
          </p>
          <Link to="/login" className="inline-block px-5 py-2.5 rounded-lg bg-teal text-white text-sm font-semibold">
            Go to Sign In
          </Link>
        </div>
      </div>
    );
  }

  return (
    <div className="max-w-7xl mx-auto px-4 sm:px-6 py-8 space-y-8">
      <div className="flex flex-wrap items-baseline justify-between gap-4 pb-4 border-b border-navy-200">
        <div>
          <span className="text-xs font-mono uppercase tracking-wider text-teal-900">
            {isAdmin ? 'Admin Console' : 'Pharmacist Console'}
          </span>
          <h1 className="text-2xl sm:text-3xl font-bold text-navy mt-1">Pharmacy Operations</h1>
        </div>
        <button
          onClick={loadAll}
          className="px-4 py-2 rounded-lg border border-navy-200 bg-white text-xs font-semibold text-navy hover:bg-soft-grey cursor-pointer"
        >
          Refresh Telemetry
        </button>
      </div>

      {message && (
        <div className="px-4 py-2.5 rounded-lg bg-emerald-50 border border-emerald-200 text-emerald-800 text-xs font-medium">
          {message}
        </div>
      )}
      {error && (
        <div className="px-4 py-2.5 rounded-lg bg-rose-50 border border-rose-200 text-rose-700 text-xs font-medium">
          {error}
        </div>
      )}

      {/* KPI Row */}
      {stats && (
        <div className="grid grid-cols-2 md:grid-cols-3 lg:grid-cols-6 gap-4">
          {[
            { label: 'Active SKUs', value: stats.productCount },
            { label: 'Total Orders', value: stats.orderCount },
            { label: 'Active Queue', value: stats.activeOrders },
            { label: 'Inventory Value', value: `₹${stats.inventoryValue.toFixed(0)}` },
            { label: 'Revenue (Paid)', value: `₹${stats.revenue.toFixed(2)}` },
            { label: 'Urgent Alerts', value: stats.expiryAlertCount + stats.lowStockAlertCount },
            {
              label: 'Avg Eco Score',
              value: products.length
                ? Math.round(
                    products.reduce((sum, p) => sum + (p.ecoScore ?? 50), 0) / products.length
                  ).toString()
                : '—',
            },
          ].map((kpi) => (
            <div key={kpi.label} className="bg-white rounded-xl border border-navy-200 p-4">
              <div className="text-[11px] font-mono uppercase text-navy-500">{kpi.label}</div>
              <div className="text-2xl font-bold text-navy tabular-nums mt-1">{kpi.value}</div>
            </div>
          ))}
        </div>
      )}

      {/* Eco / Sustainability Summary */}
      {products.length > 0 && (
        <div className="bg-white rounded-xl border border-navy-200 p-5 space-y-4">
          <div className="flex items-center justify-between border-b border-navy-100 pb-3">
            <h2 className="text-sm font-bold text-navy flex items-center gap-2">
              <LeafIcon className="w-4 h-4 text-emerald-600" />
              Sustainable Packaging &amp; Eco Summary
            </h2>
          </div>
          <div className="grid grid-cols-2 sm:grid-cols-3 gap-4 text-xs">
            {[
              { label: 'Recyclable', key: 'recyclable' },
              { label: 'Biodegradable', key: 'biodegradable' },
              { label: 'Plastic-Free', key: 'plastic-free' },
              { label: 'Minimal', key: 'minimal' },
              { label: 'Standard', key: 'standard' },
              { label: 'Unspecified', key: 'unspecified' },
            ].map((pkg) => {
              const count = products.filter(
                (p) => (p.packaging ?? 'unspecified') === pkg.key
              ).length;
              const pct = products.length ? Math.round((count / products.length) * 100) : 0;
              return (
                <div key={pkg.key} className="p-3 rounded-lg bg-soft-grey border border-navy-100">
                  <div className="font-mono text-[10px] text-navy-500 uppercase">{pkg.label}</div>
                  <div className="text-sm font-bold text-navy tabular-nums">{count}</div>
                  <div className="text-[10px] text-navy-500">{pct}%</div>
                </div>
              );
            })}
          </div>
        </div>
      )}

      {/* Min-Heap Alerts */}
      <div className="grid grid-cols-1 lg:grid-cols-2 gap-6">
        <div className="bg-white rounded-xl border border-navy-200 p-5 space-y-3">
          <div className="flex items-center justify-between border-b border-navy-100 pb-3">
            <h2 className="text-sm font-bold text-navy flex items-center gap-2">
              <AlertTriangleIcon className="w-4 h-4 text-amber-600" />
              Near-Expiry Alerts (Min-Heap Priority)
            </h2>
            <span className="text-xs font-mono text-navy-500">&le; 90 days</span>
          </div>
          {expiryAlerts.length === 0 ? (
            <p className="text-xs text-navy-500">No expired or near-expiry batches.</p>
          ) : (
            <div className="space-y-2 max-h-60 overflow-y-auto">
              {expiryAlerts.map((a) => (
                <div
                  key={`${a.type}-${a.batchId}`}
                  className="px-3 py-2 rounded-lg bg-amber-50 border border-amber-200 text-xs text-amber-900 flex justify-between gap-2"
                >
                  <span>{a.message}</span>
                  <span className="font-mono shrink-0">{a.priority}d</span>
                </div>
              ))}
            </div>
          )}
        </div>

        <div className="bg-white rounded-xl border border-navy-200 p-5 space-y-3">
          <div className="flex items-center justify-between border-b border-navy-100 pb-3">
            <h2 className="text-sm font-bold text-navy flex items-center gap-2">
              <AlertTriangleIcon className="w-4 h-4 text-rose-600" />
              Low-Stock Alerts (Min-Heap Priority)
            </h2>
            <span className="text-xs font-mono text-navy-500">&le; 10 units</span>
          </div>
          {lowStockAlerts.length === 0 ? (
            <p className="text-xs text-navy-500">All active batches are sufficiently stocked.</p>
          ) : (
            <div className="space-y-2 max-h-60 overflow-y-auto">
              {lowStockAlerts.map((a) => (
                <div
                  key={`${a.type}-${a.batchId}`}
                  className="px-3 py-2 rounded-lg bg-rose-50 border border-rose-200 text-xs text-rose-900 flex justify-between gap-2"
                >
                  <span>{a.message}</span>
                  <span className="font-mono shrink-0">{a.priority} left</span>
                </div>
              ))}
            </div>
          )}
        </div>
      </div>

      {/* Order Fulfillment Queue */}
      <div className="bg-white rounded-xl border border-navy-200 overflow-hidden">
        <div className="px-5 py-4 border-b border-navy-100 flex items-center justify-between">
          <h2 className="text-sm font-bold text-navy">Order Fulfillment Queue</h2>
          <span className="text-xs font-mono text-navy-500">{orders.length} total</span>
        </div>
        {orders.length === 0 ? (
          <div className="p-6 text-xs text-navy-500">No customer orders yet.</div>
        ) : (
          <div className="overflow-x-auto">
            <table className="w-full text-left text-xs">
              <thead className="bg-soft-grey text-navy-500 font-mono uppercase">
                <tr>
                  <th className="px-4 py-2.5">Order</th>
                  <th className="px-4 py-2.5">Customer</th>
                  <th className="px-4 py-2.5">Status</th>
                  <th className="px-4 py-2.5">Payment</th>
                  <th className="px-4 py-2.5">Total</th>
                  <th className="px-4 py-2.5">Actions</th>
                </tr>
              </thead>
              <tbody className="divide-y divide-navy-100">
                {orders.map((o) => (
                  <tr key={o.id} className="hover:bg-soft-grey/60">
                    <td className="px-4 py-2.5 font-mono font-semibold text-navy">#{o.id}</td>
                    <td className="px-4 py-2.5 text-navy-600">User #{o.customerId}</td>
                    <td className="px-4 py-2.5 capitalize font-medium text-navy">{o.status}</td>
                    <td className="px-4 py-2.5 capitalize text-navy-600">{o.paymentStatus}</td>
                    <td className="px-4 py-2.5 font-semibold tabular-nums">₹{o.totalAmount.toFixed(2)}</td>
                    <td className="px-4 py-2.5 space-x-2">
                      {o.status === 'paid' && (
                        <button
                          onClick={() => advanceOrder(o.id, 'processing')}
                          className="px-2.5 py-1 rounded bg-navy text-white font-medium hover:bg-navy-700 cursor-pointer"
                        >
                          Mark Processing
                        </button>
                      )}
                      {o.status === 'processing' && (
                        <button
                          onClick={() => advanceOrder(o.id, 'dispatched')}
                          className="px-2.5 py-1 rounded bg-teal text-white font-medium hover:bg-teal-900 cursor-pointer"
                        >
                          Dispatch
                        </button>
                      )}
                      {o.status === 'dispatched' && (
                        <button
                          onClick={() => advanceOrder(o.id, 'delivered')}
                          className="px-2.5 py-1 rounded bg-emerald-600 text-white font-medium hover:bg-emerald-700 cursor-pointer"
                        >
                          Mark Delivered
                        </button>
                      )}
                    </td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        )}
      </div>

      {/* Prescription Verification Queue */}
      <div className="bg-white rounded-xl border border-navy-200 overflow-hidden">
        <div className="px-5 py-4 border-b border-navy-100 flex items-center justify-between">
          <h2 className="text-sm font-bold text-navy">Pharmacist Prescription Verification Queue</h2>
          <span className="text-xs font-mono text-navy-500">{prescriptions.length} total</span>
        </div>
        {prescriptions.length === 0 ? (
          <div className="p-6 text-xs text-navy-500">No prescriptions submitted.</div>
        ) : (
          <div className="overflow-x-auto">
            <table className="w-full text-left text-xs">
              <thead className="bg-soft-grey text-navy-500 font-mono uppercase">
                <tr>
                  <th className="px-4 py-2.5">Rx</th>
                  <th className="px-4 py-2.5">Patient</th>
                  <th className="px-4 py-2.5">Doctor</th>
                  <th className="px-4 py-2.5">Consent</th>
                  <th className="px-4 py-2.5">Status</th>
                  <th className="px-4 py-2.5">Actions</th>
                </tr>
              </thead>
              <tbody className="divide-y divide-navy-100">
                {prescriptions.map((rx) => (
                  <tr key={rx.id} className="hover:bg-soft-grey/60">
                    <td className="px-4 py-2.5 font-mono font-semibold text-navy">#{rx.id}</td>
                    <td className="px-4 py-2.5 text-navy-600">User #{rx.customerId}</td>
                    <td className="px-4 py-2.5 text-navy-700">{rx.doctorName}</td>
                    <td className="px-4 py-2.5 font-mono text-emerald-700">{rx.consentGiven ? 'Yes' : 'No'}</td>
                    <td className="px-4 py-2.5 capitalize font-medium text-navy">{rx.status}</td>
                    <td className="px-4 py-2.5 space-x-2">
                      {rx.hasFile && (
                        <button
                          onClick={() => openRxFile(rx.id)}
                          className="px-2.5 py-1 rounded border border-navy-200 text-navy font-medium hover:border-teal cursor-pointer"
                        >
                          View File
                        </button>
                      )}
                      {rx.status === 'pending' && (
                        <>
                          <button
                            onClick={() => reviewRx(rx.id, 'approved')}
                            className="px-2.5 py-1 rounded bg-teal text-white font-medium hover:bg-teal-900 cursor-pointer"
                          >
                            Approve
                          </button>
                          <button
                            onClick={() => reviewRx(rx.id, 'rejected')}
                            className="px-2.5 py-1 rounded border border-rose-200 text-rose-700 font-medium hover:bg-rose-50 cursor-pointer"
                          >
                            Reject
                          </button>
                        </>
                      )}
                    </td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        )}
      </div>

      {/* Admin Analytics */}
      {isAdmin && (
        <div className="bg-white rounded-xl border border-navy-200 p-5 mb-6">
          <div className="flex items-center justify-between">
            <h2 className="text-sm font-bold text-navy flex items-center gap-2">
              <LeafIcon className="w-4 h-4 text-emerald-600" />
              Sustainability & Operations Analytics
            </h2>
            <Link
              to="/admin/analytics"
              className="text-xs font-semibold text-teal-900 hover:underline"
            >
              View Dashboard →
            </Link>
          </div>
          <p className="text-sm text-navy-600 mt-1">
            View eco scores, packaging distribution, prescription queue, and order status metrics.
          </p>
        </div>
      )}

      {/* Admin Catalog & Batch Forms */}
      {isAdmin && (
        <div className="grid grid-cols-1 lg:grid-cols-2 gap-6">
          <form onSubmit={handleCreateProduct} className="bg-white rounded-xl border border-navy-200 p-5 space-y-3">
            <h2 className="text-sm font-bold text-navy border-b border-navy-100 pb-2">Add New Product (Admin)</h2>
            <div className="grid grid-cols-2 gap-3">
              <input
                type="text"
                required
                placeholder="Product Name"
                value={newProduct.name}
                onChange={(e) => setNewProduct({ ...newProduct, name: e.target.value })}
                className="px-3 py-2 rounded-lg border border-navy-200 text-xs"
              />
              <input
                type="text"
                required
                placeholder="Brand"
                value={newProduct.brand}
                onChange={(e) => setNewProduct({ ...newProduct, brand: e.target.value })}
                className="px-3 py-2 rounded-lg border border-navy-200 text-xs"
              />
              <select
                value={newProduct.category}
                onChange={(e) =>
                  setNewProduct({ ...newProduct, category: e.target.value as 'medicine' | 'healthcare' })
                }
                className="px-3 py-2 rounded-lg border border-navy-200 text-xs bg-white"
              >
                <option value="medicine">Medicine</option>
                <option value="healthcare">Healthcare</option>
              </select>
              <input
                type="text"
                required
                placeholder="Manufacturer"
                value={newProduct.manufacturer}
                onChange={(e) => setNewProduct({ ...newProduct, manufacturer: e.target.value })}
                className="px-3 py-2 rounded-lg border border-navy-200 text-xs"
              />
              <input
                type="text"
                placeholder="Strength (e.g. 500mg)"
                value={newProduct.strength}
                onChange={(e) => setNewProduct({ ...newProduct, strength: e.target.value })}
                className="px-3 py-2 rounded-lg border border-navy-200 text-xs"
              />
              <input
                type="text"
                placeholder="Dosage Form (e.g. Tablet)"
                value={newProduct.dosageForm}
                onChange={(e) => setNewProduct({ ...newProduct, dosageForm: e.target.value })}
                className="px-3 py-2 rounded-lg border border-navy-200 text-xs"
              />
            </div>
            <input
              type="text"
              placeholder="Clinical description"
              value={newProduct.description}
              onChange={(e) => setNewProduct({ ...newProduct, description: e.target.value })}
              className="w-full px-3 py-2 rounded-lg border border-navy-200 text-xs"
            />
            <label className="flex items-center gap-2 text-xs text-navy-700">
              <input
                type="checkbox"
                checked={newProduct.prescriptionRequired}
                onChange={(e) => setNewProduct({ ...newProduct, prescriptionRequired: e.target.checked })}
              />
              Prescription Required (Rx)
            </label>
            <button type="submit" className="px-4 py-2 rounded-lg bg-teal text-white text-xs font-semibold hover:bg-teal-900 cursor-pointer">
              Create Product
            </button>
          </form>

          <form onSubmit={handleCreateBatch} className="bg-white rounded-xl border border-navy-200 p-5 space-y-3">
            <h2 className="text-sm font-bold text-navy border-b border-navy-100 pb-2">Receive Inventory Batch (Admin)</h2>
            <select
              value={newBatch.productId}
              onChange={(e) => setNewBatch({ ...newBatch, productId: Number(e.target.value) })}
              className="w-full px-3 py-2 rounded-lg border border-navy-200 text-xs bg-white"
            >
              {products.map((p) => (
                <option key={p.id} value={p.id}>
                  #{p.id} — {p.name} ({p.brand})
                </option>
              ))}
            </select>
            <div className="grid grid-cols-2 gap-3">
              <div>
                <label className="block text-[11px] text-navy-500 mb-1">Mfg Date</label>
                <input
                  type="date"
                  required
                  value={newBatch.manufacturingDate}
                  onChange={(e) => setNewBatch({ ...newBatch, manufacturingDate: e.target.value })}
                  className="w-full px-3 py-2 rounded-lg border border-navy-200 text-xs"
                />
              </div>
              <div>
                <label className="block text-[11px] text-navy-500 mb-1">Expiry Date</label>
                <input
                  type="date"
                  required
                  value={newBatch.expiryDate}
                  onChange={(e) => setNewBatch({ ...newBatch, expiryDate: e.target.value })}
                  className="w-full px-3 py-2 rounded-lg border border-navy-200 text-xs"
                />
              </div>
              <div>
                <label className="block text-[11px] text-navy-500 mb-1">Purchase Price (₹)</label>
                <input
                  type="number"
                  step="0.01"
                  required
                  value={newBatch.purchasePrice}
                  onChange={(e) => setNewBatch({ ...newBatch, purchasePrice: Number(e.target.value) })}
                  className="w-full px-3 py-2 rounded-lg border border-navy-200 text-xs"
                />
              </div>
              <div>
                <label className="block text-[11px] text-navy-500 mb-1">Selling Price (₹)</label>
                <input
                  type="number"
                  step="0.01"
                  required
                  value={newBatch.sellingPrice}
                  onChange={(e) => setNewBatch({ ...newBatch, sellingPrice: Number(e.target.value) })}
                  className="w-full px-3 py-2 rounded-lg border border-navy-200 text-xs"
                />
              </div>
            </div>
            <div>
              <label className="block text-[11px] text-navy-500 mb-1">Physical Quantity</label>
              <input
                type="number"
                required
                min={1}
                value={newBatch.physicalQuantity}
                onChange={(e) => setNewBatch({ ...newBatch, physicalQuantity: Number(e.target.value) })}
                className="w-full px-3 py-2 rounded-lg border border-navy-200 text-xs"
              />
            </div>
            <button type="submit" className="px-4 py-2 rounded-lg bg-navy text-white text-xs font-semibold hover:bg-navy-700 cursor-pointer">
              Add Batch to FEFO Pool
            </button>
          </form>
        </div>
      )}

      {/* Audit Trail */}
      {isAdmin && auditLogs.length > 0 && (
        <div className="bg-white rounded-xl border border-navy-200 overflow-hidden">
          <div className="px-5 py-4 border-b border-navy-100">
            <h2 className="text-sm font-bold text-navy">Security &amp; Inventory Audit Log</h2>
          </div>
          <div className="overflow-x-auto max-h-72">
            <table className="w-full text-left text-xs">
              <thead className="bg-soft-grey text-navy-500 font-mono uppercase">
                <tr>
                  <th className="px-4 py-2">Time</th>
                  <th className="px-4 py-2">Actor</th>
                  <th className="px-4 py-2">Action</th>
                  <th className="px-4 py-2">Entity</th>
                  <th className="px-4 py-2">Details</th>
                </tr>
              </thead>
              <tbody className="divide-y divide-navy-100 font-mono">
                {auditLogs.map((l) => (
                  <tr key={l.id}>
                    <td className="px-4 py-2 text-navy-500">{l.createdAt}</td>
                    <td className="px-4 py-2 text-navy">User #{l.userId}</td>
                    <td className="px-4 py-2 text-teal-900 font-semibold">{l.action}</td>
                    <td className="px-4 py-2 text-navy-700">
                      {l.entityType} #{l.entityId}
                    </td>
                    <td className="px-4 py-2 font-sans text-navy-600">{l.details}</td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        </div>
      )}
    </div>
  );
}
