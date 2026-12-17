import { useState, useEffect } from 'react';
import { Link } from 'react-router-dom';
import { productApi } from '../services/api';
import type { Product } from '../services/api';
import { useCart } from '../context/CartContext';
import ProductArtwork from '../components/ProductArtwork';
import { SearchIcon } from '../components/Icons';

export default function Healthcare() {
  const [search, setSearch] = useState('');
  const [products, setProducts] = useState<Product[]>([]);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<string | null>(null);
  const [addedId, setAddedId] = useState<number | null>(null);
  const { addItem } = useCart();

  useEffect(() => {
    let mounted = true;
    setLoading(true);
    productApi.list({ category: 'healthcare' }).then((res) => {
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
    return (
      !q ||
      p.name.toLowerCase().includes(q) ||
      p.brand.toLowerCase().includes(q) ||
      p.manufacturer.toLowerCase().includes(q)
    );
  });

  const handleAdd = (p: Product) => {
    addItem(p, 1);
    setAddedId(p.id);
    setTimeout(() => setAddedId((cur) => (cur === p.id ? null : cur)), 1400);
  };

  return (
    <div className="max-w-7xl mx-auto px-4 sm:px-6 py-8">
      <div className="flex flex-col md:flex-row md:items-end justify-between gap-4 pb-6 border-b border-navy-200 mb-6">
        <div>
          <span className="text-xs font-mono uppercase tracking-wider text-teal-900">Devices &amp; Wellness</span>
          <h1 className="text-2xl sm:text-3xl font-bold text-navy mt-1">Healthcare Products</h1>
          <p className="text-sm text-navy-600 mt-1">
            Clinical diagnostics, first aid supplies, and daily nutritional supplements.
          </p>
        </div>

        <div className="relative w-full md:w-80">
          <SearchIcon className="w-4 h-4 text-navy-500 absolute left-3 top-1/2 -translate-y-1/2" />
          <input
            type="text"
            placeholder="Search devices, supplements..."
            value={search}
            onChange={(e) => setSearch(e.target.value)}
            className="w-full pl-9 pr-3.5 py-2 rounded-lg bg-white border border-navy-200 text-sm text-navy focus:outline-none focus:border-teal"
          />
        </div>
      </div>

      {loading ? (
        <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-4 gap-5">
          {[...Array(4)].map((_, i) => (
            <div key={i} className="bg-white rounded-xl border border-navy-200 p-4 h-72 animate-pulse" />
          ))}
        </div>
      ) : error ? (
        <div className="bg-white rounded-xl border border-rose-200 p-8 text-center">
          <p className="text-rose-700 text-sm font-medium">{error}</p>
        </div>
      ) : filtered.length === 0 ? (
        <div className="bg-white rounded-xl border border-navy-200 p-12 text-center">
          <p className="text-navy-600 text-sm mb-4">No healthcare products match your search.</p>
          <button
            onClick={() => setSearch('')}
            className="px-4 py-2 rounded-lg bg-teal text-white text-xs font-semibold hover:bg-teal-900 transition cursor-pointer"
          >
            Clear Search
          </button>
        </div>
      ) : (
        <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-4 gap-5">
          {filtered.map((product) => {
            const stock = product.availableStock ?? 0;
            const price = product.minPrice ?? 0;
            const inStock = stock > 0;
            return (
              <div
                key={product.id}
                className="bg-white rounded-xl border border-navy-200 p-4 flex flex-col hover:border-navy-300 transition"
              >
                <Link to={`/products/${product.id}`} className="block mb-3">
                  <ProductArtwork product={product} />
                </Link>

                <div className="flex items-center justify-between gap-2 mb-2">
                  <span className="px-2 py-0.5 rounded text-[11px] font-semibold bg-soft-grey text-navy-700 border border-navy-200">
                    Healthcare
                  </span>
                  <span className={`text-[11px] font-mono tabular-nums ${inStock ? 'text-emerald-700' : 'text-rose-600'}`}>
                    {inStock ? `${stock} units` : 'Out of stock'}
                  </span>
                </div>

                <Link to={`/products/${product.id}`} className="hover:text-teal-900 transition">
                  <h2 className="text-sm font-bold text-navy">{product.name}</h2>
                </Link>
                <p className="text-xs text-navy-500 mt-0.5 mb-2">
                  {product.brand} • {product.manufacturer}
                </p>
                <p className="text-xs text-navy-600 line-clamp-2 mb-4">{product.description}</p>

                <div className="mt-auto pt-3 border-t border-navy-100 flex items-center justify-between gap-2">
                  <span className="text-base font-bold text-navy tabular-nums">${price.toFixed(2)}</span>
                  <div className="flex items-center gap-2">
                    <Link
                      to={`/products/${product.id}`}
                      className="text-xs font-medium text-navy-600 hover:text-navy px-2 py-1.5"
                    >
                      Details
                    </Link>
                    <button
                      onClick={() => handleAdd(product)}
                      disabled={!inStock}
                      className={`px-3 py-1.5 rounded-lg text-xs font-semibold transition cursor-pointer disabled:opacity-40 ${
                        addedId === product.id
                          ? 'bg-emerald-600 text-white'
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
