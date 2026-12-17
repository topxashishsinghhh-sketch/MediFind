import { useState, useEffect } from 'react';
import { Link, useNavigate } from 'react-router-dom';
import { useCart } from '../context/CartContext';
import { useAuth } from '../context/AuthContext';
import { addressApi, orderApi, productApi } from '../services/api';
import type { Address, ProductWithBatches } from '../services/api';
import { MapPinIcon, ShieldCheckIcon } from '../components/Icons';

export default function Checkout() {
  const { items, clear } = useCart();
  const { isAuthenticated, loading: authLoading } = useAuth();
  const navigate = useNavigate();

  const [step, setStep] = useState<'address' | 'payment'>('address');
  const [addresses, setAddresses] = useState<Address[]>([]);
  const [selectedAddressId, setSelectedAddressId] = useState<number | null>(null);
  const [showNewAddr, setShowNewAddr] = useState(false);
  const [newAddr, setNewAddr] = useState({
    label: 'Home',
    street: '',
    city: '',
    state: '',
    postalCode: '',
    phone: '',
  });

  const [paymentMethod, setPaymentMethod] = useState<'card' | 'upi' | 'cod'>('card');
  const [simulateDecline, setSimulateDecline] = useState(false);
  const [productDetails, setProductDetails] = useState<Map<number, ProductWithBatches>>(new Map());
  const [submitting, setSubmitting] = useState(false);
  const [error, setError] = useState<string | null>(null);

  useEffect(() => {
    if (!isAuthenticated) return;
    addressApi.list().then((res) => {
      const list = res.data ?? [];
      setAddresses(list);
      const def = list.find((a) => a.isDefault) ?? list[0];
      if (def) setSelectedAddressId(def.id);
      else setShowNewAddr(true);
    });
  }, [isAuthenticated]);

  useEffect(() => {
    if (items.length === 0) return;
    Promise.all(items.map((item) => productApi.get(item.productId))).then((results) => {
      const map = new Map<number, ProductWithBatches>();
      results.forEach((res, idx) => {
        if (res.data) map.set(items[idx].productId, res.data);
      });
      setProductDetails(map);
    });
  }, [items]);

  const getActivePrice = (p: ProductWithBatches): number => {
    const active = p.batches?.find((b) => !b.isExpired && !b.isBlocked && b.availableStock > 0);
    return active?.sellingPrice ?? p.minPrice ?? p.batches?.[0]?.sellingPrice ?? 0;
  };

  const total = items.reduce((sum, item) => {
    const p = productDetails.get(item.productId);
    return p ? sum + getActivePrice(p) * item.quantity : sum;
  }, 0);

  const selectedAddress = addresses.find((a) => a.id === selectedAddressId) ?? null;

  const handleSaveAddress = async (e: React.FormEvent) => {
    e.preventDefault();
    setError(null);
    const res = await addressApi.create({ ...newAddr, isDefault: true });
    if (res.error || !res.data?.address) {
      setError(res.error || 'Could not save address');
      return;
    }
    const created = res.data.address;
    setAddresses((prev) => [created, ...prev.map((a) => ({ ...a, isDefault: false }))]);
    setSelectedAddressId(created.id);
    setShowNewAddr(false);
    setNewAddr({ label: 'Home', street: '', city: '', state: '', postalCode: '', phone: '' });
  };

  const handlePlaceOrder = async () => {
    if (!selectedAddress) {
      setError('Please select or add a delivery address.');
      return;
    }
    setError(null);
    setSubmitting(true);

    const formattedAddress = `${selectedAddress.street}, ${selectedAddress.city}, ${selectedAddress.state} ${selectedAddress.postalCode}`;
    const createRes = await orderApi.create({
      items: items.map((i) => ({ productId: i.productId, quantity: i.quantity })),
      deliveryAddress: formattedAddress,
    });

    if (createRes.error || !createRes.data?.id) {
      setSubmitting(false);
      setError(createRes.error || 'Failed to reserve stock and create order.');
      return;
    }

    const orderId = createRes.data.id;
    if (paymentMethod !== 'cod') {
      const payRes = await orderApi.pay(orderId, simulateDecline);
      if (payRes.error) {
        setSubmitting(false);
        setError(payRes.error);
        return;
      }
    }

    clear();
    setSubmitting(false);
    navigate(`/order-confirmation/${orderId}`);
  };

  if (authLoading) {
    return (
      <div className="max-w-3xl mx-auto px-4 py-12">
        <div className="bg-white rounded-xl border border-navy-200 p-8 h-48 animate-pulse" />
      </div>
    );
  }

  if (!isAuthenticated) {
    return (
      <div className="max-w-lg mx-auto px-4 py-16">
        <div className="bg-white rounded-xl border border-navy-200 p-8 text-center space-y-4">
          <h1 className="text-xl font-bold text-navy">Sign in required for checkout</h1>
          <p className="text-sm text-navy-600">
            Orders are tied to your authenticated account so FEFO batch reservations and delivery tracking remain private.
          </p>
          <div className="flex justify-center gap-3 pt-2">
            <Link to="/login" className="px-5 py-2.5 rounded-lg bg-teal text-white text-sm font-semibold hover:bg-teal-900">
              Sign In
            </Link>
            <Link to="/register" className="px-5 py-2.5 rounded-lg border border-navy-200 text-navy text-sm font-semibold hover:bg-soft-grey">
              Create Account
            </Link>
          </div>
        </div>
      </div>
    );
  }

  if (items.length === 0) {
    return (
      <div className="max-w-lg mx-auto px-4 py-16 text-center">
        <div className="bg-white rounded-xl border border-navy-200 p-8 space-y-4">
          <h1 className="text-xl font-bold text-navy">Your cart is empty</h1>
          <Link to="/medicines" className="inline-block px-5 py-2.5 rounded-lg bg-teal text-white text-sm font-semibold">
            Browse Medicines
          </Link>
        </div>
      </div>
    );
  }

  return (
    <div className="max-w-4xl mx-auto px-4 sm:px-6 py-8">
      <div className="flex items-center justify-between mb-6 pb-4 border-b border-navy-200">
        <h1 className="text-2xl font-bold text-navy">Checkout</h1>
        <div className="flex items-center gap-2 text-xs font-mono">
          <span className={step === 'address' ? 'text-teal-900 font-bold' : 'text-navy-500'}>1. Address</span>
          <span className="text-navy-300">/</span>
          <span className={step === 'payment' ? 'text-teal-900 font-bold' : 'text-navy-500'}>2. Payment</span>
        </div>
      </div>

      {error && (
        <div className="mb-5 px-4 py-3 rounded-lg bg-rose-50 border border-rose-200 text-rose-700 text-sm font-medium">
          {error}
        </div>
      )}

      <div className="grid grid-cols-1 lg:grid-cols-12 gap-6 items-start">
        <div className="lg:col-span-8">
          {step === 'address' ? (
            <div className="bg-white rounded-xl border border-navy-200 p-6 space-y-5">
              <div className="flex items-center justify-between">
                <h2 className="text-base font-bold text-navy flex items-center gap-2">
                  <MapPinIcon className="w-4 h-4 text-teal-900" />
                  Delivery Address
                </h2>
                <button
                  type="button"
                  onClick={() => setShowNewAddr((s) => !s)}
                  className="text-xs font-semibold text-teal-900 hover:underline cursor-pointer"
                >
                  {showNewAddr ? 'Cancel' : '+ Add Address'}
                </button>
              </div>

              {addresses.length > 0 && (
                <div className="space-y-2.5">
                  {addresses.map((addr) => (
                    <label
                      key={addr.id}
                      className={`flex items-start gap-3 p-3.5 rounded-lg border cursor-pointer transition ${
                        selectedAddressId === addr.id
                          ? 'border-teal bg-teal-50/50'
                          : 'border-navy-200 hover:border-navy-300'
                      }`}
                    >
                      <input
                        type="radio"
                        name="address"
                        checked={selectedAddressId === addr.id}
                        onChange={() => setSelectedAddressId(addr.id)}
                        className="mt-1 accent-teal"
                      />
                      <div className="text-sm">
                        <div className="flex items-center gap-2">
                          <span className="font-semibold text-navy">{addr.label}</span>
                          {addr.isDefault && (
                            <span className="text-[10px] font-mono uppercase px-1.5 py-0.5 rounded bg-teal-50 text-teal-900 border border-teal-200">
                              Default
                            </span>
                          )}
                        </div>
                        <p className="text-navy-600 text-xs mt-0.5">
                          {addr.street}, {addr.city}, {addr.state} {addr.postalCode}
                        </p>
                      </div>
                    </label>
                  ))}
                </div>
              )}

              {showNewAddr && (
                <form onSubmit={handleSaveAddress} className="p-4 rounded-lg bg-soft-grey border border-navy-200 space-y-3">
                  <div className="text-xs font-semibold text-navy">New Delivery Address</div>
                  <div className="grid grid-cols-1 sm:grid-cols-2 gap-3">
                    <input
                      type="text"
                      placeholder="Label (e.g. Home, Office)"
                      value={newAddr.label}
                      onChange={(e) => setNewAddr({ ...newAddr, label: e.target.value })}
                      className="px-3 py-2 rounded-lg bg-white border border-navy-200 text-xs"
                    />
                    <input
                      type="text"
                      placeholder="Phone"
                      value={newAddr.phone}
                      onChange={(e) => setNewAddr({ ...newAddr, phone: e.target.value })}
                      className="px-3 py-2 rounded-lg bg-white border border-navy-200 text-xs"
                    />
                  </div>
                  <input
                    type="text"
                    required
                    placeholder="Street address"
                    value={newAddr.street}
                    onChange={(e) => setNewAddr({ ...newAddr, street: e.target.value })}
                    className="w-full px-3 py-2 rounded-lg bg-white border border-navy-200 text-xs"
                  />
                  <div className="grid grid-cols-3 gap-3">
                    <input
                      type="text"
                      required
                      placeholder="City"
                      value={newAddr.city}
                      onChange={(e) => setNewAddr({ ...newAddr, city: e.target.value })}
                      className="px-3 py-2 rounded-lg bg-white border border-navy-200 text-xs"
                    />
                    <input
                      type="text"
                      required
                      placeholder="State"
                      value={newAddr.state}
                      onChange={(e) => setNewAddr({ ...newAddr, state: e.target.value })}
                      className="px-3 py-2 rounded-lg bg-white border border-navy-200 text-xs"
                    />
                    <input
                      type="text"
                      required
                      placeholder="Postal Code"
                      value={newAddr.postalCode}
                      onChange={(e) => setNewAddr({ ...newAddr, postalCode: e.target.value })}
                      className="px-3 py-2 rounded-lg bg-white border border-navy-200 text-xs"
                    />
                  </div>
                  <button
                    type="submit"
                    className="px-4 py-2 rounded-lg bg-navy text-white text-xs font-semibold hover:bg-navy-700 cursor-pointer"
                  >
                    Save Address
                  </button>
                </form>
              )}

              <button
                type="button"
                disabled={!selectedAddress}
                onClick={() => setStep('payment')}
                className="w-full py-3 rounded-lg bg-teal text-white text-sm font-semibold hover:bg-teal-900 transition disabled:opacity-40 cursor-pointer"
              >
                Continue to Payment
              </button>
            </div>
          ) : (
            <div className="bg-white rounded-xl border border-navy-200 p-6 space-y-5">
              <div className="flex items-center justify-between">
                <h2 className="text-base font-bold text-navy">Simulated Payment Method</h2>
                <button
                  type="button"
                  onClick={() => setStep('address')}
                  className="text-xs font-semibold text-navy-600 hover:text-navy cursor-pointer"
                >
                  ← Edit Address
                </button>
              </div>

              <div className="px-3.5 py-2.5 rounded-lg bg-soft-grey border border-navy-200 text-xs text-navy-600 flex items-center gap-2">
                <ShieldCheckIcon className="w-4 h-4 text-teal-900 shrink-0" />
                Demo mode only—no real card data is processed.
              </div>

              <div className="space-y-2.5">
                {(
                  [
                    { value: 'card', label: 'Credit / Debit Card', desc: 'Instant simulated authorization' },
                    { value: 'upi', label: 'UPI / Instant Wallet', desc: 'Instant simulated settlement' },
                    { value: 'cod', label: 'Cash on Delivery', desc: 'Keeps stock reserved until collection' },
                  ] as const
                ).map((m) => (
                  <label
                    key={m.value}
                    className={`flex items-start gap-3 p-3.5 rounded-lg border cursor-pointer transition ${
                      paymentMethod === m.value
                        ? 'border-teal bg-teal-50/50'
                        : 'border-navy-200 hover:border-navy-300'
                    }`}
                  >
                    <input
                      type="radio"
                      name="payment"
                      checked={paymentMethod === m.value}
                      onChange={() => setPaymentMethod(m.value)}
                      className="mt-1 accent-teal"
                    />
                    <div>
                      <div className="text-sm font-semibold text-navy">{m.label}</div>
                      <div className="text-xs text-navy-500">{m.desc}</div>
                    </div>
                  </label>
                ))}
              </div>

              {paymentMethod !== 'cod' && (
                <label className="flex items-center gap-2.5 p-3 rounded-lg border border-amber-200 bg-amber-50 text-xs text-amber-900 cursor-pointer">
                  <input
                    type="checkbox"
                    checked={simulateDecline}
                    onChange={(e) => setSimulateDecline(e.target.checked)}
                    className="accent-amber-700"
                  />
                  <span>
                    Simulate payment failure (tests atomic FEFO stock reservation &amp; automatic release)
                  </span>
                </label>
              )}

              <button
                type="button"
                onClick={handlePlaceOrder}
                disabled={submitting}
                className="w-full py-3 rounded-lg bg-teal text-white text-sm font-semibold hover:bg-teal-900 transition disabled:opacity-50 cursor-pointer"
              >
                {submitting
                  ? 'Reserving Batches & Processing...'
                  : paymentMethod === 'cod'
                  ? `Place Order ($${total.toFixed(2)})`
                  : `Authorize & Pay $${total.toFixed(2)}`}
              </button>
            </div>
          )}
        </div>

        <aside className="lg:col-span-4 bg-white rounded-xl border border-navy-200 p-5 space-y-3">
          <h3 className="text-sm font-bold text-navy border-b border-navy-100 pb-3">
            Summary ({items.length} SKU{items.length === 1 ? '' : 's'})
          </h3>
          <div className="space-y-2 text-xs">
            {items.map((item) => {
              const p = productDetails.get(item.productId);
              if (!p) return null;
              return (
                <div key={item.productId} className="flex justify-between text-navy-600">
                  <span className="truncate pr-2">
                    {p.name} × {item.quantity}
                  </span>
                  <span className="tabular-nums font-medium text-navy">
                    ${(getActivePrice(p) * item.quantity).toFixed(2)}
                  </span>
                </div>
              );
            })}
          </div>
          <div className="border-t border-navy-100 pt-3 flex justify-between items-baseline">
            <span className="text-xs font-bold text-navy">Total</span>
            <span className="text-lg font-bold text-navy tabular-nums">${total.toFixed(2)}</span>
          </div>
        </aside>
      </div>
    </div>
  );
}
