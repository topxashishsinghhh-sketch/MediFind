import { useState, useEffect } from 'react';
import { Link, useNavigate } from 'react-router-dom';
import { useCart } from '../context/CartContext';
import { productApi } from '../services/api';
import type { ProductWithBatches, CartItem } from '../services/api';
import ProductArtwork from '../components/ProductArtwork';
import { TrashIcon } from '../components/Icons';

export default function Cart() {
  const { items, updateQuantity, removeItem, itemCount } = useCart();
  const navigate = useNavigate();
  const [productDetails, setProductDetails] = useState<Map<number, ProductWithBatches>>(new Map());
  const [loading, setLoading] = useState(false);

  useEffect(() => {
    if (items.length === 0) {
      setProductDetails(new Map());
      setLoading(false);
      return;
    }
    let mounted = true;
    setLoading(true);
    Promise.all(items.map((item) => productApi.get(item.productId))).then((results) => {
      if (!mounted) return;
      const map = new Map<number, ProductWithBatches>();
      results.forEach((res, idx) => {
        if (res.data) map.set(items[idx].productId, res.data);
      });
      setProductDetails(map);
      setLoading(false);
    });
    return () => {
      mounted = false;
    };
  }, [items]);

  const getActivePrice = (p: ProductWithBatches): number => {
    const active = p.batches?.find((b) => !b.isExpired && !b.isBlocked && b.availableStock > 0);
    return active?.sellingPrice ?? p.minPrice ?? p.batches?.[0]?.sellingPrice ?? 0;
  };

  const subtotal = items.reduce((sum, item) => {
    const p = productDetails.get(item.productId);
    if (!p) return sum;
    return sum + getActivePrice(p) * item.quantity;
  }, 0);

  if (loading && productDetails.size === 0) {
    return (
      <div className="max-w-5xl mx-auto px-4 sm:px-6 py-10">
        <h1 className="text-2xl font-bold text-navy mb-6">Shopping Cart</h1>
        <div className="bg-white rounded-xl border border-navy-200 p-8 h-48 animate-pulse" />
      </div>
    );
  }

  if (items.length === 0) {
    return (
      <div className="max-w-3xl mx-auto px-4 sm:px-6 py-16 text-center">
        <div className="bg-white rounded-xl border border-navy-200 p-10">
          <h1 className="text-2xl font-bold text-navy mb-2">Your cart is empty</h1>
          <p className="text-sm text-navy-600 mb-6">
            Browse verified medicines and healthcare essentials to start an order.
          </p>
          <Link
            to="/medicines"
            className="inline-block px-6 py-2.5 rounded-lg bg-teal text-white text-sm font-semibold hover:bg-teal-900 transition"
          >
            Browse Medicines
          </Link>
        </div>
      </div>
    );
  }

  return (
    <div className="max-w-5xl mx-auto px-4 sm:px-6 py-8">
      <div className="flex items-baseline justify-between mb-6 pb-4 border-b border-navy-200">
        <h1 className="text-2xl font-bold text-navy">Shopping Cart</h1>
        <span className="text-xs font-mono text-navy-500">{itemCount} item(s)</span>
      </div>

      <div className="grid grid-cols-1 lg:grid-cols-12 gap-6 items-start">
        <div className="lg:col-span-8 space-y-3">
          {items.map((item: CartItem) => {
            const product = productDetails.get(item.productId);
            if (!product) return null;
            const price = getActivePrice(product);
            const totalAvail = (product.batches || [])
              .filter((b) => !b.isExpired && !b.isBlocked)
              .reduce((s, b) => s + b.availableStock, 0);
            const inStock = totalAvail >= item.quantity;

            return (
              <div
                key={item.productId}
                className="bg-white rounded-xl border border-navy-200 p-4 flex items-center gap-4"
              >
                <Link to={`/products/${product.id}`} className="shrink-0">
                  <ProductArtwork product={product} size="sm" />
                </Link>

                <div className="flex-1 min-w-0">
                  <div className="flex items-start justify-between gap-2">
                    <div>
                      <Link to={`/products/${product.id}`} className="font-bold text-sm text-navy hover:text-teal-900">
                        {product.name}
                      </Link>
                      <p className="text-xs text-navy-500">{product.brand}</p>
                    </div>
                    <span className="text-sm font-bold text-navy tabular-nums">
                      ${(price * item.quantity).toFixed(2)}
                    </span>
                  </div>

                  <div className="mt-3 flex flex-wrap items-center justify-between gap-3">
                    <div className="inline-flex items-center border border-navy-200 rounded-lg bg-soft-grey">
                      <button
                        onClick={() => updateQuantity(item.productId, item.quantity - 1)}
                        className="px-2.5 py-1 text-xs font-bold text-navy hover:bg-navy-50 cursor-pointer"
                      >
                        −
                      </button>
                      <span className="w-8 text-center text-xs font-semibold tabular-nums">{item.quantity}</span>
                      <button
                        onClick={() => updateQuantity(item.productId, Math.min(totalAvail, item.quantity + 1))}
                        disabled={item.quantity >= totalAvail}
                        className="px-2.5 py-1 text-xs font-bold text-navy hover:bg-navy-50 disabled:opacity-40 cursor-pointer"
                      >
                        +
                      </button>
                    </div>

                    <div className="flex items-center gap-3">
                      {product.prescriptionRequired && (
                        <span className="text-[11px] font-medium text-amber-800 bg-amber-50 border border-amber-200 px-2 py-0.5 rounded">
                          Rx Item
                        </span>
                      )}
                      {!inStock && (
                        <span className="text-[11px] font-medium text-rose-700">
                          Only {totalAvail} available
                        </span>
                      )}
                      <button
                        onClick={() => removeItem(item.productId)}
                        className="text-navy-500 hover:text-rose-600 p-1 transition cursor-pointer"
                        aria-label={`Remove ${product.name}`}
                      >
                        <TrashIcon className="w-4 h-4" />
                      </button>
                    </div>
                  </div>
                </div>
              </div>
            );
          })}
        </div>

        <aside className="lg:col-span-4 bg-white rounded-xl border border-navy-200 p-6 sticky top-24 space-y-4">
          <h2 className="text-base font-bold text-navy">Order Summary</h2>
          <div className="space-y-2.5 text-sm border-b border-navy-100 pb-4">
            <div className="flex justify-between text-navy-600">
              <span>Subtotal ({itemCount} items)</span>
              <span className="tabular-nums font-medium text-navy">${subtotal.toFixed(2)}</span>
            </div>
            <div className="flex justify-between text-navy-600">
              <span>Dispatch &amp; Handling</span>
              <span className="text-emerald-700 font-medium">Free</span>
            </div>
          </div>

          <div className="flex justify-between items-baseline">
            <span className="text-sm font-bold text-navy">Estimated Total</span>
            <span className="text-xl font-bold text-navy tabular-nums">${subtotal.toFixed(2)}</span>
          </div>

          <button
            onClick={() => navigate('/checkout')}
            className="w-full py-3 rounded-lg bg-teal text-white text-sm font-semibold hover:bg-teal-900 transition cursor-pointer"
          >
            Proceed to Checkout
          </button>
          <p className="text-[11px] text-navy-500 leading-relaxed">
            Final batch prices and FEFO allocation are confirmed atomically when your order is placed.
          </p>
        </aside>
      </div>
    </div>
  );
}
