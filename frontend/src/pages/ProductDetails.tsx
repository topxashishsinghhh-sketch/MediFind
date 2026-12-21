import { useState, useEffect } from 'react';
import { useParams, Link } from 'react-router-dom';
import { productApi } from '../services/api';
import type { Product, ProductWithBatches, Batch } from '../services/api';
import { useCart } from '../context/CartContext';
import ProductArtwork from '../components/ProductArtwork';
import ProductViewer3D from '../components/ProductViewer3D';
import { EcoBadge } from '../components/EcoBadge';
import { AlertTriangleIcon, ShieldCheckIcon } from '../components/Icons';

export default function ProductDetails() {
  const { id } = useParams<{ id: string }>();
  const productId = parseInt(id || '1', 10);
  const [product, setProduct] = useState<ProductWithBatches | null>(null);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<string | null>(null);
  const [quantity, setQuantity] = useState(1);
  const [added, setAdded] = useState(false);
  const [viewMode, setViewMode] = useState<'3d' | '2d'>('3d');
  const [recommendations, setRecommendations] = useState<Product[]>([]);
  const { addItem } = useCart();

  useEffect(() => {
    let mounted = true;
    setLoading(true);
    setError(null);
    productApi.get(productId).then((res) => {
      if (!mounted) return;
      if (res.error || !res.data) {
        setError(res.error || 'Product not found');
      } else {
        setProduct(res.data);
        const cat = res.data.category;
        productApi.list({ category: cat }).then((catRes) => {
          if (!mounted) return;
          if (!catRes.error) {
            const related = (catRes.data ?? [])
              .filter((p) => p.id !== productId)
              .slice(0, 4);
            setRecommendations(related);
          }
        });
      }
      setLoading(false);
    });
    return () => {
      mounted = false;
    };
  }, [productId]);

  if (loading) {
    return (
      <div className="max-w-6xl mx-auto px-4 sm:px-6 py-8">
        <div className="bg-white rounded-xl border border-navy-200 p-10 h-80 animate-pulse" />
      </div>
    );
  }

  if (error || !product) {
    return (
      <div className="max-w-3xl mx-auto px-4 sm:px-6 py-16 text-center">
        <p className="text-rose-700 font-medium mb-4">{error || 'Product not found'}</p>
        <Link to="/medicines" className="text-sm font-semibold text-teal-900 hover:underline">
          ← Return to Medicines
        </Link>
      </div>
    );
  }

  const batches: Batch[] = product.batches || [];
  const activeBatches = batches.filter((b) => !b.isExpired && !b.isBlocked && b.availableStock > 0);
  const totalAvailable = activeBatches.reduce((sum, b) => sum + b.availableStock, 0);
  const activePrice = activeBatches[0]?.sellingPrice ?? batches[0]?.sellingPrice ?? product.minPrice ?? 0;
  const maxQty = Math.max(1, Math.min(totalAvailable, 25));
  const inStock = totalAvailable > 0;
  const nextBatchId = activeBatches[0]?.id;

  const handleAdd = () => {
    addItem(product, quantity);
    setAdded(true);
    setTimeout(() => setAdded(false), 1600);
  };

  return (
    <div className="max-w-6xl mx-auto px-4 sm:px-6 py-8 space-y-8">
      <nav className="flex items-center gap-2 text-xs text-navy-500">
        <Link to="/" className="hover:text-navy">Home</Link>
        <span>/</span>
        <Link
          to={product.category === 'medicine' ? '/medicines' : '/healthcare'}
          className="hover:text-navy capitalize"
        >
          {product.category === 'medicine' ? 'Medicines' : 'Healthcare'}
        </Link>
        <span>/</span>
        <span className="text-navy font-medium">{product.name}</span>
      </nav>

      <div className="grid grid-cols-1 lg:grid-cols-12 gap-8">
        <div className="lg:col-span-5 space-y-4">
          <div className="bg-white rounded-xl border border-navy-200 p-5 space-y-3">
            <div className="flex items-center justify-between">
              <span className="text-xs font-mono uppercase tracking-wider text-navy-500">
                Product Inspection
              </span>
              <div className="inline-flex rounded-lg bg-soft-grey border border-navy-200 p-0.5">
                <button
                  type="button"
                  onClick={() => setViewMode('3d')}
                  className={`px-2.5 py-1 rounded-md text-xs font-semibold transition cursor-pointer ${
                    viewMode === '3d' ? 'bg-navy text-white' : 'text-navy-600 hover:text-navy'
                  }`}
                >
                  3D View
                </button>
                <button
                  type="button"
                  onClick={() => setViewMode('2d')}
                  className={`px-2.5 py-1 rounded-md text-xs font-semibold transition cursor-pointer ${
                    viewMode === '2d' ? 'bg-navy text-white' : 'text-navy-600 hover:text-navy'
                  }`}
                >
                  2D Card
                </button>
              </div>
            </div>
            {viewMode === '3d' ? (
              <ProductViewer3D product={product} />
            ) : (
              <ProductArtwork product={product} size="lg" />
            )}
          </div>

          <div className="bg-white rounded-xl border border-navy-200 p-4 flex items-start gap-3">
            <ShieldCheckIcon className="w-5 h-5 text-teal-900 shrink-0 mt-0.5" />
            <div className="text-xs text-navy-600 leading-relaxed">
              <strong className="text-navy block mb-0.5">FEFO Batch Guarantee</strong>
              Units are automatically reserved from the earliest non-expired active batch at checkout
              using our Expiry BST index.
            </div>
          </div>
        </div>

        <div className="lg:col-span-7 space-y-6">
          {product.restrictionLevel === 'extreme_rx' && (
            <div className="rounded-xl border border-rose-300 bg-rose-50 p-4 flex items-start gap-3">
              <AlertTriangleIcon className="w-5 h-5 text-rose-700 shrink-0 mt-0.5" />
              <div className="text-xs text-rose-900 leading-relaxed">
                <strong className="block text-sm font-bold text-rose-950 mb-0.5">
                  Extreme-Condition Medication — Doctor Permission Mandatory
                </strong>
                This medication is restricted to critical or specialist-monitored conditions and{' '}
                <strong>cannot be dispensed or ordered without a pharmacist-approved doctor prescription</strong>.{' '}
                <Link to="/prescriptions" className="underline font-semibold">
                  Upload &amp; verify your prescription
                </Link>
                .
              </div>
            </div>
          )}

          <div className="bg-white rounded-xl border border-navy-200 p-6 space-y-5">
            <div className="flex flex-wrap items-center gap-2">
              <span
                className={`px-2.5 py-0.5 rounded text-xs font-semibold border ${
                  product.restrictionLevel === 'extreme_rx'
                    ? 'bg-rose-50 text-rose-800 border-rose-200'
                    : product.prescriptionRequired
                    ? 'bg-amber-50 text-amber-800 border-amber-200'
                    : 'bg-teal-50 text-teal-900 border-teal-200'
                }`}
              >
                {product.restrictionLevel === 'extreme_rx'
                  ? 'Extreme Condition (Doctor Permission Mandatory)'
                  : product.prescriptionRequired
                  ? 'Prescription Required (Rx)'
                  : 'Over the Counter (OTC)'}
              </span>
              <span
                className={`px-2.5 py-0.5 rounded text-xs font-mono tabular-nums border ${
                  inStock
                    ? 'bg-emerald-50 text-emerald-700 border-emerald-200'
                    : 'bg-rose-50 text-rose-700 border-rose-200'
                }`}
              >
                {inStock ? `${totalAvailable} units available` : 'Out of Stock'}
              </span>
              <EcoBadge score={product.ecoScore ?? ((product.id * 37 + product.name.length * 7) % 101)} />
            </div>

            <div className="flex flex-col sm:flex-row sm:items-baseline justify-between gap-2">
              <div>
                <h1 className="text-2xl sm:text-3xl font-bold text-navy">{product.name}</h1>
                <p className="text-sm text-navy-600 mt-1">
                  {product.brand} • Manufactured by {product.manufacturer}
                </p>
              </div>
              <div className="text-2xl font-bold text-navy tabular-nums">
                ₹{activePrice.toFixed(2)}
              </div>
            </div>

            <p className="text-sm text-navy-700 leading-relaxed">{product.description}</p>

            <dl className="grid grid-cols-2 sm:grid-cols-3 gap-4 py-4 border-y border-navy-100 text-xs">
              <div>
                <dt className="text-navy-500 uppercase tracking-wider font-mono">Category</dt>
                <dd className="text-navy font-semibold mt-1 capitalize">{product.category}</dd>
              </div>
              <div>
                <dt className="text-navy-500 uppercase tracking-wider font-mono">Strength / Spec</dt>
                <dd className="text-navy font-semibold mt-1">{product.strength || 'Standard'}</dd>
              </div>
              <div>
                <dt className="text-navy-500 uppercase tracking-wider font-mono">Dosage Form</dt>
                <dd className="text-navy font-semibold mt-1">{product.dosageForm || 'Unit'}</dd>
              </div>
              {product.packaging && (
                <div>
                  <dt className="text-navy-500 uppercase tracking-wider font-mono">Packaging</dt>
                  <dd className="text-navy font-semibold mt-1 capitalize">{product.packaging}</dd>
                </div>
              )}
            </dl>

            <div className="flex flex-col sm:flex-row items-stretch sm:items-center gap-3">
              {inStock && (
                <div className="inline-flex items-center border border-navy-200 rounded-lg bg-soft-grey self-start">
                  <button
                    type="button"
                    onClick={() => setQuantity((q) => Math.max(1, q - 1))}
                    className="px-3.5 py-2.5 text-sm font-bold text-navy hover:bg-navy-50 cursor-pointer"
                  >
                    −
                  </button>
                  <span className="w-10 text-center text-sm font-semibold tabular-nums">{quantity}</span>
                  <button
                    type="button"
                    onClick={() => setQuantity((q) => Math.min(maxQty, q + 1))}
                    className="px-3.5 py-2.5 text-sm font-bold text-navy hover:bg-navy-50 cursor-pointer"
                  >
                    +
                  </button>
                </div>
              )}

              <button
                onClick={handleAdd}
                disabled={!inStock}
                className={`flex-1 py-3 px-6 rounded-lg font-semibold text-sm transition cursor-pointer disabled:opacity-40 ${
                  added ? 'bg-emerald-600 text-white' : 'bg-teal text-white hover:bg-teal-900'
                }`}
              >
                {!inStock ? 'Currently Out of Stock' : added ? 'Added to Cart' : 'Add to Cart'}
              </button>
            </div>
          </div>

          {/* Clinical Usage & Age-Group Safety */}
          {(product.whereToUse || product.howWhenToUse || product.safeAgeGroup || product.restrictedAgeGroup) && (
            <div className="bg-white rounded-xl border border-navy-200 p-6 space-y-4">
              <h2 className="text-sm font-bold text-navy border-b border-navy-100 pb-2.5">
                Clinical Usage, Timing &amp; Age-Group Safety
              </h2>
              <div className="grid grid-cols-1 sm:grid-cols-2 gap-4 text-xs">
                {product.whereToUse && (
                  <div className="p-3.5 rounded-lg bg-soft-grey border border-navy-100">
                    <div className="font-mono uppercase text-[10px] text-navy-500 mb-1">Where to Use (Indications)</div>
                    <p className="text-navy-800 leading-relaxed">{product.whereToUse}</p>
                  </div>
                )}
                {product.howWhenToUse && (
                  <div className="p-3.5 rounded-lg bg-soft-grey border border-navy-100">
                    <div className="font-mono uppercase text-[10px] text-navy-500 mb-1">How &amp; When to Use</div>
                    <p className="text-navy-800 leading-relaxed">{product.howWhenToUse}</p>
                  </div>
                )}
                {product.safeAgeGroup && (
                  <div className="p-3.5 rounded-lg bg-emerald-50/70 border border-emerald-200">
                    <div className="font-mono uppercase text-[10px] text-emerald-800 mb-1">Recommended Age Group</div>
                    <p className="text-emerald-950 font-medium leading-relaxed">{product.safeAgeGroup}</p>
                  </div>
                )}
                {product.restrictedAgeGroup && (
                  <div className="p-3.5 rounded-lg bg-rose-50/70 border border-rose-200">
                    <div className="font-mono uppercase text-[10px] text-rose-800 mb-1">Should NOT Use (Contraindicated)</div>
                    <p className="text-rose-950 font-medium leading-relaxed">{product.restrictedAgeGroup}</p>
                  </div>
                )}
              </div>
            </div>
          )}

          {/* FEFO Batch Transparency Table */}
          <div className="bg-white rounded-xl border border-navy-200 overflow-hidden">
            <div className="px-6 py-4 border-b border-navy-100 flex items-center justify-between">
              <div>
                <h2 className="text-sm font-bold text-navy">Inventory Batches (FEFO Order)</h2>
                <p className="text-xs text-navy-500">Ordered by earliest expiry date via ExpiryBST</p>
              </div>
              <span className="text-xs font-mono text-navy-500">{batches.length} batch(es)</span>
            </div>

            {batches.length === 0 ? (
              <div className="p-6 text-xs text-navy-500">No batches recorded for this product.</div>
            ) : (
              <div className="overflow-x-auto">
                <table className="w-full text-left text-xs">
                  <thead className="bg-soft-grey text-navy-500 font-mono uppercase">
                    <tr>
                      <th className="px-4 py-2.5">Batch</th>
                      <th className="px-4 py-2.5">Expiry</th>
                      <th className="px-4 py-2.5">Available</th>
                      <th className="px-4 py-2.5">Price</th>
                      <th className="px-4 py-2.5">Status</th>
                    </tr>
                  </thead>
                  <tbody className="divide-y divide-navy-100">
                    {batches.map((b) => (
                      <tr key={b.id} className="hover:bg-soft-grey/60">
                        <td className="px-4 py-2.5 font-mono text-navy">#{b.id}</td>
                        <td className="px-4 py-2.5 font-mono tabular-nums text-navy-700">{b.expiryDate}</td>
                        <td className="px-4 py-2.5 tabular-nums text-navy-700">
                          {b.availableStock} <span className="text-navy-500">/ {b.physicalQuantity}</span>
                        </td>
                        <td className="px-4 py-2.5 font-semibold tabular-nums text-navy">
                          ₹{b.sellingPrice.toFixed(2)}
                        </td>
                        <td className="px-4 py-2.5">
                          {b.isExpired ? (
                            <span className="px-2 py-0.5 rounded bg-rose-50 text-rose-700 border border-rose-200 font-medium">
                              Expired
                            </span>
                          ) : b.isBlocked ? (
                            <span className="px-2 py-0.5 rounded bg-slate-100 text-slate-700 border border-slate-200 font-medium">
                              Blocked
                            </span>
                          ) : b.id === nextBatchId ? (
                            <span className="px-2 py-0.5 rounded bg-teal-50 text-teal-900 border border-teal-200 font-semibold">
                              Next FEFO
                            </span>
                          ) : (
                            <span className="px-2 py-0.5 rounded bg-emerald-50 text-emerald-700 border border-emerald-200">
                              Active
                            </span>
                          )}
                        </td>
                      </tr>
                    ))}
                  </tbody>
                </table>
              </div>
            )}
          </div>
        </div>
      </div>

      {recommendations.length > 0 && (
        <div className="bg-white rounded-xl border border-navy-200 p-6">
          <h2 className="text-sm font-bold text-navy border-b border-navy-100 pb-2.5 mb-5">
            Related Products
          </h2>
          <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-4 gap-4">
            {recommendations.map((p) => {
              const stock = p.availableStock ?? 0;
              const inStock = stock > 0;
              const price = p.minPrice ?? 0;
              return (
                <div key={p.id} className="bg-white rounded-xl border border-navy-200 p-3 flex flex-col h-full">
                  <Link to={`/products/${p.id}`} className="block mb-2">
                    <ProductArtwork product={p} size="sm" />
                  </Link>
                  <Link to={`/products/${p.id}`} className="text-sm font-bold text-navy hover:text-teal-900 transition mb-1">
                    {p.name}
                  </Link>
                  <p className="text-xs text-navy-500 mb-2">
                    {p.brand} {p.strength ? `• ${p.strength}` : ''}
                  </p>
                  <div className="mt-auto pt-2 border-t border-navy-100 flex items-center justify-between gap-2">
                    <span className="text-sm font-bold text-navy tabular-nums">₹{price.toFixed(2)}</span>
                    <button
                      onClick={() => { addItem(p, 1); }}
                      disabled={!inStock}
                      className={`px-2.5 py-1 rounded text-[10px] font-semibold transition cursor-pointer disabled:opacity-40 ${
                        inStock ? 'bg-teal text-white hover:bg-teal-900' : 'bg-rose-50 text-rose-600'
                      }`}
                    >
                      {inStock ? 'Add' : 'Out'}
                    </button>
                  </div>
                </div>
              );
            })}
          </div>
        </div>
      )}
    </div>
  );
}
