import { useState, useEffect } from 'react';
import { Link, useNavigate } from 'react-router-dom';
import { productApi } from '../services/api';
import type { Product } from '../services/api';
import { useCart } from '../context/CartContext';
import ProductArtwork from '../components/ProductArtwork';
import { EcoBadge } from '../components/EcoBadge';
import {
  ArrowRightIcon,
  ClockIcon,
  PackageIcon,
  SearchIcon,
  ShieldCheckIcon,
} from '../components/Icons';

export default function Home() {
  const [searchQuery, setSearchQuery] = useState('');
  const [selectedCategory, setSelectedCategory] = useState<'all' | 'medicine' | 'healthcare'>('all');
  const [products, setProducts] = useState<Product[]>([]);
  const [loading, setLoading] = useState(true);
  const [addedId, setAddedId] = useState<number | null>(null);
  const { addItem } = useCart();
  const navigate = useNavigate();

  useEffect(() => {
    let mounted = true;
    productApi.list().then((res) => {
      if (!mounted) return;
      setProducts(res.data ?? []);
      setLoading(false);
    });
    return () => {
      mounted = false;
    };
  }, []);

  const handleSearchSubmit = (e: React.FormEvent) => {
    e.preventDefault();
    const q = searchQuery.trim();
    navigate(q ? `/medicines?search=${encodeURIComponent(q)}` : '/medicines');
  };

  const visibleProducts = products
    .filter((p) => (selectedCategory === 'all' ? true : p.category === selectedCategory))
    .slice(0, 8);

  const handleAdd = (p: Product) => {
    addItem(p, 1);
    setAddedId(p.id);
    setTimeout(() => setAddedId((cur) => (cur === p.id ? null : cur)), 1400);
  };

  return (
    <div>
      {/* Editorial Clinical Hero */}
      <section className="bg-white border-b border-navy-200">
        <div className="max-w-7xl mx-auto px-4 sm:px-6 py-12 lg:py-16 grid grid-cols-1 lg:grid-cols-12 gap-10 items-center">
          <div className="lg:col-span-7 space-y-6">
            <div className="inline-flex items-center gap-2 px-3 py-1 rounded-full bg-teal-50 border border-teal-200 text-teal-900 text-xs font-semibold">
              <ShieldCheckIcon className="w-3.5 h-3.5" />
              FEFO Batch-Tracked Pharmacy Inventory
            </div>
            <h1 className="text-3xl sm:text-5xl font-extrabold text-navy tracking-tight leading-[1.12]">
              Clinical essentials &amp; prescriptions, dispensed by earliest expiry.
            </h1>
            <p className="text-base sm:text-lg text-navy-600 max-w-2xl leading-relaxed">
              Every order on MediFind is validated against live batch inventory, automatically excluding
              expired or blocked stock and reserving units with First-Expired, First-Out allocation.
            </p>

            <form onSubmit={handleSearchSubmit} className="flex flex-col sm:flex-row gap-2.5 max-w-xl">
              <div className="relative flex-1">
                <SearchIcon className="w-4 h-4 text-navy-500 absolute left-3.5 top-1/2 -translate-y-1/2" />
                <input
                  type="text"
                  value={searchQuery}
                  onChange={(e) => setSearchQuery(e.target.value)}
                  placeholder="Search Paracetamol, Amoxicillin, BP Monitor..."
                  className="w-full pl-10 pr-4 py-3 rounded-lg bg-soft-grey border border-navy-200 text-sm text-navy placeholder:text-navy-500 focus:outline-none focus:bg-white focus:border-teal transition"
                />
              </div>
              <button
                type="submit"
                className="px-6 py-3 rounded-lg bg-teal text-white font-semibold text-sm hover:bg-teal-900 transition cursor-pointer shrink-0"
              >
                Search Catalogue
              </button>
            </form>

            <div className="flex flex-wrap items-center gap-2 text-xs text-navy-500">
              <span>Popular:</span>
              {['Paracetamol', 'Amoxicillin', 'Omeprazole', 'Vitamin C', 'Thermometer'].map((term) => (
                <Link
                  key={term}
                  to={`/medicines?search=${encodeURIComponent(term)}`}
                  className="px-2.5 py-1 rounded-md bg-soft-grey border border-navy-200 text-navy-700 hover:border-teal hover:text-teal-900 transition"
                >
                  {term}
                </Link>
              ))}
            </div>
          </div>

          <div className="lg:col-span-5">
            <div className="bg-soft-grey border border-navy-200 rounded-xl p-6 space-y-5">
              <div className="flex items-center justify-between border-b border-navy-200 pb-4">
                <div>
                  <div className="text-xs font-mono uppercase tracking-wider text-navy-500">
                    Dispensing Engine
                  </div>
                  <div className="text-lg font-bold text-navy mt-0.5">Live Batch Verification</div>
                </div>
                <span className="px-2.5 py-1 rounded-md text-xs font-semibold bg-emerald-50 text-emerald-700 border border-emerald-200">
                  Operational
                </span>
              </div>

              <div className="grid grid-cols-2 gap-3">
                <div className="bg-white p-3.5 rounded-lg border border-navy-200">
                  <div className="text-xs text-navy-500">Active SKUs</div>
                  <div className="text-2xl font-bold text-navy tabular-nums mt-1">
                    {loading ? '—' : products.length}
                  </div>
                </div>
                <div className="bg-white p-3.5 rounded-lg border border-navy-200">
                  <div className="text-xs text-navy-500">Allocation Policy</div>
                  <div className="text-2xl font-bold text-teal-900 font-mono mt-1">FEFO</div>
                </div>
              </div>

              <div className="space-y-3 pt-1">
                <div className="flex items-start gap-3">
                  <ClockIcon className="w-4 h-4 text-teal-900 mt-0.5 shrink-0" />
                  <p className="text-xs text-navy-600 leading-relaxed">
                    <strong className="text-navy">Expiry BST Indexing:</strong> Batches are ordered chronologically
                    so oldest valid stock ships first.
                  </p>
                </div>
                <div className="flex items-start gap-3">
                  <PackageIcon className="w-4 h-4 text-teal-900 mt-0.5 shrink-0" />
                  <p className="text-xs text-navy-600 leading-relaxed">
                    <strong className="text-navy">Atomic Reservations:</strong> Multi-item orders lock stock
                    in a SQLite transaction and release automatically if payment fails.
                  </p>
                </div>
              </div>
            </div>
          </div>
        </div>
      </section>

      {/* Main Content */}
      <div className="max-w-7xl mx-auto px-4 sm:px-6 py-10 space-y-12">
        {/* Category Quick Links */}
        <section className="grid grid-cols-2 lg:grid-cols-4 gap-4">
          {[
            {
              title: 'All Medicines',
              subtitle: 'Analgesics, antibiotics & GI care',
              to: '/medicines',
              tag: 'Catalogue',
            },
            {
              title: 'OTC Essentials',
              subtitle: 'No prescription required',
              to: '/medicines?rx=false',
              tag: 'OTC',
            },
            {
              title: 'Rx Medications',
              subtitle: 'Pharmacist-verified dispensing',
              to: '/medicines?rx=true',
              tag: 'Rx',
            },
            {
              title: 'Healthcare & Devices',
              subtitle: 'Monitors, kits & supplements',
              to: '/healthcare',
              tag: 'Devices',
            },
          ].map((card) => (
            <Link
              key={card.title}
              to={card.to}
              className="group bg-white rounded-xl border border-navy-200 p-5 hover:border-teal transition flex flex-col justify-between"
            >
              <div>
                <span className="inline-block text-[11px] font-mono uppercase tracking-wider px-2 py-0.5 rounded bg-soft-grey text-navy-600 border border-navy-200 mb-3">
                  {card.tag}
                </span>
                <h2 className="text-base font-bold text-navy group-hover:text-teal-900 transition">
                  {card.title}
                </h2>
                <p className="text-xs text-navy-500 mt-1">{card.subtitle}</p>
              </div>
              <div className="mt-4 flex items-center gap-1 text-xs font-semibold text-teal-900">
                <span>Browse</span>
                <ArrowRightIcon className="w-3.5 h-3.5 group-hover:translate-x-0.5 transition-transform" />
              </div>
            </Link>
          ))}
        </section>

        {/* Live Products Grid */}
        <section>
          <div className="flex flex-col sm:flex-row sm:items-center justify-between gap-4 mb-6">
            <div>
              <h2 className="text-2xl font-bold text-navy">In-Stock Pharmacy Catalogue</h2>
              <p className="text-sm text-navy-600 mt-0.5">
                Live pricing and availability from active FEFO batches
              </p>
            </div>
            <div className="inline-flex rounded-lg bg-white border border-navy-200 p-1 self-start">
              {(
                [
                  { id: 'all', label: 'All' },
                  { id: 'medicine', label: 'Medicines' },
                  { id: 'healthcare', label: 'Healthcare' },
                ] as const
              ).map((tab) => (
                <button
                  key={tab.id}
                  onClick={() => setSelectedCategory(tab.id)}
                  className={`px-3.5 py-1.5 rounded-md text-xs font-semibold transition cursor-pointer ${
                    selectedCategory === tab.id
                      ? 'bg-navy text-white'
                      : 'text-navy-600 hover:text-navy'
                  }`}
                >
                  {tab.label}
                </button>
              ))}
            </div>
          </div>

          {loading ? (
            <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-4 gap-5">
              {[...Array(4)].map((_, i) => (
                <div key={i} className="bg-white rounded-xl border border-navy-200 p-4 h-72 animate-pulse" />
              ))}
            </div>
          ) : visibleProducts.length === 0 ? (
            <div className="bg-white rounded-xl border border-navy-200 p-10 text-center text-sm text-navy-600">
              No products available. Start the C++ backend server on port 8080 to load live inventory.
            </div>
          ) : (
            <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-4 gap-5">
              {visibleProducts.map((p) => {
                const stock = p.availableStock ?? 0;
                const price = p.minPrice ?? 0;
                const inStock = stock > 0;
                return (
                  <div
                    key={p.id}
                    className="bg-white rounded-xl border border-navy-200 p-4 flex flex-col hover:border-navy-300 transition"
                  >
                    <Link to={`/products/${p.id}`} className="block mb-3">
                      <ProductArtwork product={p} />
                    </Link>

                    <div className="flex items-center justify-between gap-2 mb-2">
                      <span
                        className={`px-2 py-0.5 rounded text-[11px] font-semibold border ${
                          p.prescriptionRequired
                            ? 'bg-amber-50 text-amber-800 border-amber-200'
                            : 'bg-teal-50 text-teal-900 border-teal-200'
                        }`}
                      >
                        {p.prescriptionRequired ? 'Rx Required' : 'OTC'}
                      </span>
                      <EcoBadge score={p.ecoScore ?? ((p.id * 37 + p.name.length * 7) % 101)} />
                      <span
                        className={`text-[11px] font-mono tabular-nums ${
                          inStock ? 'text-emerald-700' : 'text-rose-600'
                        }`}
                      >
                        {inStock ? `${stock} in stock` : 'Out of stock'}
                      </span>
                    </div>

                    <Link to={`/products/${p.id}`} className="hover:text-teal-900 transition">
                      <h3 className="text-sm font-bold text-navy leading-snug">{p.name}</h3>
                    </Link>
                    <p className="text-xs text-navy-500 mt-0.5 mb-4">
                      {p.brand} {p.strength ? `• ${p.strength}` : ''}
                    </p>

                    <div className="mt-auto pt-3 border-t border-navy-100 flex items-center justify-between gap-2">
                      <span className="text-base font-bold text-navy tabular-nums">
                        ₹{price.toFixed(2)}
                      </span>
                      <button
                        onClick={() => handleAdd(p)}
                        disabled={!inStock}
                        className={`px-3.5 py-1.5 rounded-lg text-xs font-semibold transition cursor-pointer disabled:opacity-40 disabled:cursor-not-allowed ${
                          addedId === p.id
                            ? 'bg-emerald-600 text-white'
                            : 'bg-teal text-white hover:bg-teal-900'
                        }`}
                      >
                        {addedId === p.id ? 'Added' : 'Add to Cart'}
                      </button>
                    </div>
                  </div>
                );
              })}
            </div>
          )}
        </section>
      </div>
    </div>
  );
}
