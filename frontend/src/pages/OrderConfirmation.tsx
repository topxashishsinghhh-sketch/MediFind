import { useState, useEffect } from 'react';
import { useParams, Link } from 'react-router-dom';
import { orderApi } from '../services/api';
import type { Order, OrderItem } from '../services/api';
import { CheckCircleIcon, XCircleIcon } from '../components/Icons';

export default function OrderConfirmation() {
  const { id } = useParams<{ id: string }>();
  const orderId = parseInt(id || '1', 10);
  const [order, setOrder] = useState<Order | null>(null);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<string | null>(null);

  useEffect(() => {
    let mounted = true;
    orderApi.get(orderId).then((res) => {
      if (!mounted) return;
      if (res.error || !res.data) {
        setError(res.error || 'Order not found');
      } else {
        setOrder(res.data);
      }
      setLoading(false);
    });
    return () => {
      mounted = false;
    };
  }, [orderId]);

  if (loading) {
    return (
      <div className="max-w-lg mx-auto px-4 py-12">
        <div className="bg-white rounded-xl border border-navy-200 p-8 h-56 animate-pulse" />
      </div>
    );
  }

  if (error || !order) {
    return (
      <div className="max-w-lg mx-auto px-4 py-12">
        <div className="bg-white rounded-xl border border-navy-200 p-8 text-center space-y-4">
          <XCircleIcon className="w-10 h-10 text-rose-600 mx-auto" />
          <h1 className="text-xl font-bold text-navy">Unable to Load Order</h1>
          <p className="text-sm text-navy-600">{error || 'Order not found'}</p>
          <Link to="/medicines" className="inline-block px-5 py-2.5 rounded-lg bg-teal text-white text-sm font-semibold">
            Browse Medicines
          </Link>
        </div>
      </div>
    );
  }

  return (
    <div className="max-w-xl mx-auto px-4 py-10">
      <div className="bg-white rounded-xl border border-navy-200 p-7 space-y-6">
        <div className="flex items-start gap-3.5 pb-5 border-b border-navy-100">
          <CheckCircleIcon className="w-8 h-8 text-emerald-600 shrink-0 mt-0.5" />
          <div>
            <span className="text-xs font-mono uppercase tracking-wider text-navy-500">
              Order #{order.id}
            </span>
            <h1 className="text-2xl font-bold text-navy">Order Confirmed</h1>
            <p className="text-sm text-navy-600 mt-1">
              Batches have been allocated using FEFO and recorded in our pharmacy ledger.
            </p>
          </div>
        </div>

        <dl className="grid grid-cols-2 gap-4 text-xs">
          <div>
            <dt className="text-navy-500 uppercase font-mono">Order Status</dt>
            <dd className="mt-1 font-semibold capitalize text-navy">{order.status}</dd>
          </div>
          <div>
            <dt className="text-navy-500 uppercase font-mono">Payment Status</dt>
            <dd className="mt-1 font-semibold capitalize text-navy">{order.paymentStatus}</dd>
          </div>
          <div className="col-span-2">
            <dt className="text-navy-500 uppercase font-mono">Delivery Address</dt>
            <dd className="mt-1 font-medium text-navy-700">{order.deliveryAddress}</dd>
          </div>
        </dl>

        {order.items && order.items.length > 0 && (
          <div className="border-t border-navy-100 pt-4">
            <h2 className="text-xs font-mono uppercase tracking-wider text-navy-500 mb-3">
              Allocated Items &amp; Batches
            </h2>
            <div className="space-y-2">
              {order.items.map((item: OrderItem) => (
                <div key={item.id} className="flex justify-between text-xs text-navy-700">
                  <span>
                    Product #{item.productId} × {item.quantity}{' '}
                    <span className="font-mono text-navy-500">(Batch #{item.batchId})</span>
                  </span>
                  <span className="tabular-nums font-semibold text-navy">₹{item.totalPrice.toFixed(2)}</span>
                </div>
              ))}
            </div>
          </div>
        )}

        <div className="border-t border-navy-100 pt-4 flex justify-between items-baseline">
          <span className="text-sm font-bold text-navy">Total Amount</span>
          <span className="text-xl font-bold text-navy tabular-nums">₹{order.totalAmount.toFixed(2)}</span>
        </div>

        <div className="flex flex-col sm:flex-row gap-3 pt-2">
          <Link
            to="/orders"
            className="flex-1 text-center py-2.5 rounded-lg bg-teal text-white text-sm font-semibold hover:bg-teal-900 transition"
          >
            Track in My Orders
          </Link>
          <Link
            to="/medicines"
            className="flex-1 text-center py-2.5 rounded-lg border border-navy-200 text-navy text-sm font-semibold hover:bg-soft-grey transition"
          >
            Continue Shopping
          </Link>
        </div>
      </div>
    </div>
  );
}
