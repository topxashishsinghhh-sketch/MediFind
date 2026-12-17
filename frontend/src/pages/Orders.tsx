import { useState, useEffect, useCallback } from 'react';
import { Link } from 'react-router-dom';
import { orderApi } from '../services/api';
import type { Order } from '../services/api';
import { useAuth } from '../context/AuthContext';

const STEPS = ['pending', 'paid', 'processing', 'dispatched', 'delivered'] as const;

export default function Orders() {
  const { isAuthenticated, loading: authLoading } = useAuth();
  const [orders, setOrders] = useState<Order[]>([]);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<string | null>(null);
  const [busyId, setBusyId] = useState<number | null>(null);

  const loadOrders = useCallback(async () => {
    setLoading(true);
    const res = await orderApi.list();
    if (res.error) setError(res.error);
    else setOrders(res.data ?? []);
    setLoading(false);
  }, []);

  useEffect(() => {
    if (isAuthenticated) {
      loadOrders();
    } else if (!authLoading) {
      setLoading(false);
    }
  }, [isAuthenticated, authLoading, loadOrders]);

  const handleCancel = async (orderId: number) => {
    setBusyId(orderId);
    const res = await orderApi.cancel(orderId);
    setBusyId(null);
    if (res.error) setError(res.error);
    else loadOrders();
  };

  const handlePay = async (orderId: number) => {
    setBusyId(orderId);
    const res = await orderApi.pay(orderId, false);
    setBusyId(null);
    if (res.error) setError(res.error);
    else loadOrders();
  };

  if (authLoading || loading) {
    return (
      <div className="max-w-5xl mx-auto px-4 sm:px-6 py-8">
        <div className="bg-white rounded-xl border border-navy-200 p-8 h-48 animate-pulse" />
      </div>
    );
  }

  if (!isAuthenticated) {
    return (
      <div className="max-w-lg mx-auto px-4 py-16 text-center">
        <div className="bg-white rounded-xl border border-navy-200 p-8 space-y-4">
          <h1 className="text-xl font-bold text-navy">Sign in to view your orders</h1>
          <Link to="/login" className="inline-block px-5 py-2.5 rounded-lg bg-teal text-white text-sm font-semibold">
            Sign In
          </Link>
        </div>
      </div>
    );
  }

  return (
    <div className="max-w-5xl mx-auto px-4 sm:px-6 py-8 space-y-6">
      <div className="flex items-baseline justify-between pb-4 border-b border-navy-200">
        <div>
          <h1 className="text-2xl font-bold text-navy">My Orders</h1>
          <p className="text-sm text-navy-600 mt-0.5">Track FEFO batch allocations and delivery status</p>
        </div>
        <span className="text-xs font-mono text-navy-500">{orders.length} order(s)</span>
      </div>

      {error && (
        <div className="px-4 py-3 rounded-lg bg-rose-50 border border-rose-200 text-rose-700 text-xs font-medium">
          {error}
        </div>
      )}

      {orders.length === 0 ? (
        <div className="bg-white rounded-xl border border-navy-200 p-10 text-center space-y-4">
          <p className="text-sm text-navy-600">You have not placed any orders yet.</p>
          <Link to="/medicines" className="inline-block px-5 py-2.5 rounded-lg bg-teal text-white text-sm font-semibold">
            Browse Medicines
          </Link>
        </div>
      ) : (
        <div className="space-y-4">
          {orders.map((order) => {
            const stepIndex = STEPS.indexOf(order.status as (typeof STEPS)[number]);
            const canCancel = order.status === 'pending' || order.status === 'paid' || order.status === 'processing';
            return (
              <div key={order.id} className="bg-white rounded-xl border border-navy-200 p-5 space-y-4">
                <div className="flex flex-wrap items-center justify-between gap-3 border-b border-navy-100 pb-3">
                  <div>
                    <div className="flex items-center gap-2.5">
                      <span className="text-sm font-bold text-navy font-mono">Order #{order.id}</span>
                      <span
                        className={`px-2 py-0.5 rounded text-[11px] font-semibold capitalize border ${
                          order.status === 'cancelled' || order.status === 'payment_failed'
                            ? 'bg-rose-50 text-rose-700 border-rose-200'
                            : order.status === 'delivered'
                            ? 'bg-emerald-50 text-emerald-700 border-emerald-200'
                            : 'bg-teal-50 text-teal-900 border-teal-200'
                        }`}
                      >
                        {order.status.replace('_', ' ')}
                      </span>
                    </div>
                    <p className="text-xs text-navy-500 mt-0.5">
                      Ship to: {order.deliveryAddress}
                    </p>
                  </div>

                  <div className="text-right">
                    <div className="text-base font-bold text-navy tabular-nums">${order.totalAmount.toFixed(2)}</div>
                    <div className="text-[11px] font-mono text-navy-500 capitalize">
                      Payment: {order.paymentStatus}
                    </div>
                  </div>
                </div>

                {stepIndex >= 0 && (
                  <div className="grid grid-cols-5 gap-1.5">
                    {STEPS.map((s, idx) => (
                      <div key={s} className="space-y-1">
                        <div
                          className={`h-1.5 rounded-full ${
                            idx <= stepIndex ? 'bg-teal' : 'bg-navy-100'
                          }`}
                        />
                        <div
                          className={`text-[10px] font-mono capitalize ${
                            idx <= stepIndex ? 'text-navy font-semibold' : 'text-navy-500'
                          }`}
                        >
                          {s}
                        </div>
                      </div>
                    ))}
                  </div>
                )}

                {order.items && order.items.length > 0 && (
                  <div className="bg-soft-grey rounded-lg p-3 space-y-1.5 text-xs">
                    {order.items.map((it) => (
                      <div key={it.id} className="flex justify-between text-navy-700">
                        <span>
                          Product #{it.productId} × {it.quantity}{' '}
                          <span className="font-mono text-navy-500">(Batch #{it.batchId})</span>
                        </span>
                        <span className="tabular-nums font-medium">${it.totalPrice.toFixed(2)}</span>
                      </div>
                    ))}
                  </div>
                )}

                {(order.status === 'pending' || canCancel) && (
                  <div className="flex flex-wrap justify-end gap-2.5 pt-1">
                    {order.status === 'pending' && (
                      <button
                        onClick={() => handlePay(order.id)}
                        disabled={busyId === order.id}
                        className="px-4 py-1.5 rounded-lg bg-teal text-white text-xs font-semibold hover:bg-teal-900 transition cursor-pointer"
                      >
                        Pay Now
                      </button>
                    )}
                    {canCancel && (
                      <button
                        onClick={() => handleCancel(order.id)}
                        disabled={busyId === order.id}
                        className="px-4 py-1.5 rounded-lg border border-rose-200 text-rose-700 text-xs font-semibold hover:bg-rose-50 transition cursor-pointer"
                      >
                        Cancel &amp; Restock
                      </button>
                    )}
                  </div>
                )}
              </div>
            );
          })}
        </div>
      )}
    </div>
  );
}
