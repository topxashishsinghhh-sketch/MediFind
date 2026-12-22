import { useState, useEffect } from 'react';
import { Link } from 'react-router-dom';
import { productApi } from '../services/api';
import type { Product } from '../services/api';
import { useCart } from '../context/CartContext';
import ProductArtwork from '../components/ProductArtwork';
import { CheckCircleIcon, SearchIcon } from '../components/Icons';
import PrescriptionBadge from '../components/PrescriptionBadge';

const NUTRITION_TASKS = [
  {
    id: 'hydration',
    time: '08:00 AM',
    title: 'Morning Hydration + Vitamin C',
    detail: 'Dissolve 1 Vitamin C 1000mg + Zinc tablet in 200ml water after breakfast.',
  },
  {
    id: 'bp-check',
    time: '08:30 AM',
    title: 'Seated Blood Pressure & Pulse Check',
    detail: 'Rest 5 minutes before taking a reading with your Digital BP Monitor.',
  },
  {
    id: 'multivitamin',
    time: '01:30 PM',
    title: 'Midday Micronutrient Intake',
    detail: 'Take 1 Daily Multivitamin & Mineral softgel with lunch for better fat-soluble absorption.',
  },
  {
    id: 'omega3',
    time: '08:30 PM',
    title: 'Evening Heart & Joint Support',
    detail: 'Take 1 Omega-3 Fish Oil 1000mg capsule after dinner; log SpO2 if recovering from fatigue.',
  },
];

export default function Healthcare() {
  const [search, setSearch] = useState('');
  const [products, setProducts] = useState<Product[]>([]);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<string | null>(null);
  const [addedId, setAddedId] = useState<number | null>(null);
  const [completedTasks, setCompletedTasks] = useState<string[]>(() => {
    try {
      const saved = localStorage.getItem('medifind-nutrition-tasks');
      return saved ? JSON.parse(saved) : [];
    } catch {
      return [];
    }
  });
  const { addItem } = useCart();

  useEffect(() => {
    let mounted = true;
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

  const toggleTask = (id: string) => {
    setCompletedTasks((prev) => {
      const next = prev.includes(id) ? prev.filter((t) => t !== id) : [...prev, id];
      try {
        localStorage.setItem('medifind-nutrition-tasks', JSON.stringify(next));
      } catch {
        // ignore
      }
      return next;
    });
  };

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
    <div className="max-w-7xl mx-auto px-4 sm:px-6 py-8 space-y-10">
      <div className="flex flex-col md:flex-row md:items-end justify-between gap-4 pb-6 border-b border-navy-200">
        <div>
          <span className="text-xs font-mono uppercase tracking-wider text-teal-900">
            Diagnostic Devices &amp; Daily Nutrition
          </span>
          <h1 className="text-2xl sm:text-3xl font-bold text-navy mt-1">Healthcare Products</h1>
          <p className="text-sm text-navy-600 mt-1">
            Home diagnostic monitors, sterile first-aid kits, and daily nutrition supplements.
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

      {/* Daily Nutrition & Device Care Tasks */}
      <section className="bg-white rounded-xl border border-navy-200 p-6 space-y-4">
        <div className="flex flex-wrap items-center justify-between gap-2 border-b border-navy-100 pb-3">
          <div>
            <h2 className="text-base font-bold text-navy">Daily Nutrition &amp; Preventive Care Tasks</h2>
            <p className="text-xs text-navy-500">
              General wellness checklist for supplements and home monitoring (not a substitute for medical advice)
            </p>
          </div>
          <span className="text-xs font-mono px-2.5 py-1 rounded bg-teal-50 text-teal-900 border border-teal-200">
            {completedTasks.length} / {NUTRITION_TASKS.length} completed today
          </span>
        </div>

        <div className="grid grid-cols-1 md:grid-cols-2 gap-3">
          {NUTRITION_TASKS.map((task) => {
            const done = completedTasks.includes(task.id);
            return (
              <button
                key={task.id}
                type="button"
                onClick={() => toggleTask(task.id)}
                className={`text-left p-4 rounded-lg border transition flex items-start gap-3 cursor-pointer ${
                  done
                    ? 'bg-teal-50/60 border-teal-200'
                    : 'bg-soft-grey border-navy-200 hover:border-navy-300'
                }`}
              >
                <CheckCircleIcon
                  className={`w-5 h-5 shrink-0 mt-0.5 ${done ? 'text-teal-900' : 'text-navy-300'}`}
                />
                <div>
                  <div className="flex items-center gap-2">
                    <span className="text-[11px] font-mono text-navy-500">{task.time}</span>
                    <span className={`text-sm font-bold ${done ? 'line-through text-navy-500' : 'text-navy'}`}>
                      {task.title}
                    </span>
                  </div>
                  <p className="text-xs text-navy-600 mt-1">{task.detail}</p>
                </div>
              </button>
            );
          })}
        </div>
      </section>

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
                  <PrescriptionBadge 
                    level={product.restrictionLevel} 
                    prescriptionRequired={product.prescriptionRequired}
                  />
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
                  <span className="text-base font-bold text-navy tabular-nums">₹{price.toFixed(2)}</span>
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
