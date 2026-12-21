import { useState, useEffect } from 'react';
import { Link, useSearchParams } from 'react-router-dom';
import { productApi } from '../services/api';
import type { Product } from '../services/api';
import { useCart } from '../context/CartContext';
import ProductArtwork from '../components/ProductArtwork';
import { EcoBadge } from '../components/EcoBadge';
import { SearchIcon } from '../components/Icons';

type FilterMode = 'all' | 'otc' | 'rx' | 'extreme_rx';

export default function Medicines() {
  const [searchParams, setSearchParams] = useSearchParams();
  const initialSearch = searchParams.get('search') ?? '';
  const initialRx = searchParams.get('rx');

  const [search, setSearch] = useState(initialSearch);
  const [filterMode, setFilterMode] = useState<FilterMode>(
    initialRx === 'true' ? 'rx' : initialRx === 'false' ? 'otc' : 'all'
  );
  const [products, setProducts] = useState<Product[]>([]);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<string | null>(null);
  const [addedId, setAddedId] = useState<number | null>(null);
  const { addItem } = useCart();

  useEffect(() => {
    setSearch(searchParams.get('search') ?? '');
    const rx = searchParams.get('rx');
    setFilterMode(rx === 'true' ? 'rx' : rx === 'false' ? 'otc' : 'all');
  }, [searchParams]);

  useEffect(() => {
    let mounted = true;
    setLoading(true);
    setError(null);
    productApi.list({ category: 'medicine' }).then((res) => {
      if (!mounted) return;
      if (res.error) {
        setError(res.error);
      } else {
        setProducts(res.data ?? []);
      }
      setLoading(false);
    });
    return () => {
      mounted = false;
    };
  }, []);

  const filtered = products.filter((p) => {
    const q = search.trim().toLowerCase();
    const matchesSearch =
      !q ||
      p.name.toLowerCase().includes(q) ||
      p.brand.toLowerCase().includes(q) ||
      p.manufacturer.toLowerCase().includes(q) ||
      p.description.toLowerCase().includes(q) ||
      (p.whereToUse ?? '').toLowerCase().includes(q);
    const level = p.restrictionLevel ?? (p.prescriptionRequired ? 'rx' : 'otc');
    const matchesFilter =
      filterMode === 'all' ||
      (filterMode === 'otc' && level === 'otc') ||
      (filterMode === 'rx' && (level === 'rx' || p.prescriptionRequired)) ||
      (filterMode === 'extreme_rx' && level === 'extreme_rx');
    return matchesSearch && matchesFilter;
  });

  const handleAdd = (p: Product) => {
    addItem(p, 1);
    setAddedId(p.id);
    setTimeout(() => setAddedId((cur) => (cur === p.id ? null : cur)), 1400);
  };

  return (
    <div className="max-w-7xl mx-auto px-4 sm:px-6 py-8">
      <div className="flex flex-col lg:flex-row lg:items-end justify-between gap-4 pb-6 border-b border-navy-200 mb-6">
        <div>
          <span className="text-xs font-mono uppercase tracking-wider text-teal-900">
            Expanded Medicine Bank ({products.length} Formulations)
          </span>
          <h1 className="text-2xl sm:text-3xl font-bold text-navy mt-1">Medicines</h1>
          <p className="text-sm text-navy-600 mt-1">
            Local pharmacy essentials and extreme-condition medications with usage, timing, and age-group safety.
          </p>
        </div>

        <div className="flex flex-col sm:flex-row gap-3 w-full lg:w-auto">
          <div className="relative sm:w-72">
            <SearchIcon className="w-4 h-4 text-navy-500 absolute left-3 top-1/2 -translate-y-1/2" />
            <input
              type="text"
              placeholder="Search name, brand, condition..."
              value={search}
              onChange={(e) => {
                setSearch(e.target.value);
                if (!e.target.value) searchParams.delete('search');
                else searchParams.set('search', e.target.value);
                setSearchParams(searchParams, { replace: true });
              }}
              className="w-full pl-9 pr-3.5 py-2 rounded-lg bg-white border border-navy-200 text-sm text-navy focus:outline-none focus:border-teal"
            />
          </div>

          <div className="inline-flex flex-wrap rounded-lg bg-white border border-navy-200 p-1 self-start">
            {(
              [
                { id: 'all', label: 'All' },
                { id: 'otc', label: 'Local / OTC' },
                { id: 'rx', label: 'Rx Required' },
                { id: 'extreme_rx', label: 'Extreme (Doctor Only)' },
              ] as const
            ).map((opt) => (
              <button
                key={opt.id}
                onClick={() => setFilterMode(opt.id)}
                className={`px-3 py-1.5 rounded-md text-xs font-semibold transition cursor-pointer ${
                  filterMode === opt.id
                    ? opt.id === 'extreme_rx'
                      ? 'bg-rose-700 text-white'
                      : 'bg-navy text-white'
                    : 'text-navy-600 hover:text-navy'
                }`}
              >
                {opt.label}
              </button>
            ))}
          </div>
        </div>
      </div>

      {loading ? (
        <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-4 gap-5">
          {[...Array(8)].map((_, i) => (
            <div key={i} className="bg-white rounded-xl border border-navy-200 p-4 h-72 animate-pulse" />
          ))}
        </div>
      ) : error ? (
        <div className="bg-white rounded-xl border border-rose-200 p-8 text-center">
          <p className="text-rose-700 text-sm font-medium">{error}</p>
        </div>
      ) : filtered.length === 0 ? (
        <div className="bg-white rounded-xl border border-navy-200 p-12 text-center">
          <p className="text-navy-600 text-sm mb-4">No medicines match your current filter.</p>
          <button
            onClick={() => {
              setSearch('');
              setFilterMode('all');
              setSearchParams({});
            }}
            className="px-4 py-2 rounded-lg bg-teal text-white text-xs font-semibold hover:bg-teal-900 transition cursor-pointer"
          >
            Reset Filters
          </button>
        </div>
      ) : (
        <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-4 gap-5">
          {filtered.map((product) => {
            const stock = product.availableStock ?? 0;
            const price = product.minPrice ?? 0;
            const inStock = stock > 0;
            const isExtreme = product.restrictionLevel === 'extreme_rx';

            return (
              <div
                key={product.id}
                className={`bg-white rounded-xl border p-4 flex flex-col transition ${
                  isExtreme ? 'border-rose-200 hover:border-rose-300' : 'border-navy-200 hover:border-navy-300'
                }`}
              >
                <Link to={`/products/${product.id}`} className="block mb-3">
                  <ProductArtwork product={product} />
                </Link>

                <div className="flex items-center justify-between gap-2 mb-2">
                  <span
                    className={`px-2 py-0.5 rounded text-[10px] font-semibold border ${
                      isExtreme
                        ? 'bg-rose-50 text-rose-800 border-rose-200'
                        : product.prescriptionRequired
                        ? 'bg-amber-50 text-amber-800 border-amber-200'
                        : 'bg-teal-50 text-teal-900 border-teal-200'
                    }`}
                  >
                    {isExtreme ? 'Extreme • Doctor Rx Only' : product.prescriptionRequired ? 'Rx Required' : 'OTC'}
                  </span>
                  <EcoBadge score={product.ecoScore ?? ((product.id * 37 + product.name.length * 7) % 101)} />
                  <span className={`text-[11px] font-mono tabular-nums ${inStock ? 'text-emerald-700' : 'text-rose-600'}`}>
                    {inStock ? `${stock} units` : 'Out of stock'}
                  </span>
                </div>

                <Link to={`/products/${product.id}`} className="hover:text-teal-900 transition">
                  <h2 className="text-sm font-bold text-navy">{product.name}</h2>
                </Link>
                <p className="text-xs text-navy-500 mt-0.5 mb-1.5">
                  {product.brand} • {product.strength}
                </p>
                {product.whereToUse && (
                  <p className="text-[11px] text-navy-700 line-clamp-2 mb-1">
                    <span className="font-semibold">Use:</span> {product.whereToUse}
                  </p>
                )}
                {product.safeAgeGroup && (
                  <p className="text-[11px] text-navy-500 line-clamp-1 mb-3">
                    <span className="font-semibold">Age:</span> {product.safeAgeGroup}
                  </p>
                )}

                <div className="mt-auto pt-3 border-t border-navy-100 flex items-center justify-between gap-2">
                  <span className="text-base font-bold text-navy tabular-nums">₹{price.toFixed(2)}</span>
                  <div className="flex items-center gap-2">
                    <Link
                      to={`/products/${product.id}`}
                      className="text-xs font-medium text-teal-900 hover:underline px-1.5 py-1"
                    >
                      Usage &amp; Batches
                    </Link>
                    <button
                      onClick={() => handleAdd(product)}
                      disabled={!inStock}
                      className={`px-3 py-1.5 rounded-lg text-xs font-semibold transition cursor-pointer disabled:opacity-40 ${
                        addedId === product.id
                          ? 'bg-emerald-600 text-white'
                          : isExtreme
                          ? 'bg-rose-700 text-white hover:bg-rose-800'
                          : 'bg-teal text-white hover:bg-teal-900'
                      }`}
                    >
                      {addedId === product.id ? 'Added' : 'Add'}
                    </button>
                  </div>
                </div>
              </div>
            );
          })}
        </div>
      )}
    </div>
  );
}
