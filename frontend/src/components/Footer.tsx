import { Link } from 'react-router-dom';

export default function Footer() {
  return (
    <footer className="bg-white border-t border-navy-200 mt-auto">
      <div className="max-w-7xl mx-auto px-4 sm:px-6 py-10">
        <div className="grid grid-cols-1 md:grid-cols-4 gap-8 pb-8 border-b border-navy-100">
          <div className="md:col-span-2">
            <div className="flex items-center gap-2 mb-3">
              <div className="w-7 h-7 rounded-md bg-teal flex items-center justify-center">
                <svg className="w-4 h-4 text-white" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2.5">
                  <path d="M12 5v14M5 12h14" strokeLinecap="round" />
                </svg>
              </div>
              <span className="text-lg font-bold text-navy font-display">MediFind</span>
            </div>
            <p className="text-sm text-navy-600 max-w-md leading-relaxed">
              Full-stack pharmacy platform built with a C++17 Crow REST engine, SQLite ACID transactions,
              FEFO batch inventory allocation, and a React 19 TypeScript storefront.
            </p>
          </div>

          <div>
            <h4 className="text-xs font-semibold uppercase tracking-wider text-navy-500 mb-3">Catalogue</h4>
            <ul className="space-y-2 text-sm text-navy-700">
              <li><Link to="/medicines" className="hover:text-teal transition">Medicines (Rx & OTC)</Link></li>
              <li><Link to="/healthcare" className="hover:text-teal transition">Healthcare & Devices</Link></li>
              <li><Link to="/cart" className="hover:text-teal transition">Shopping Cart</Link></li>
            </ul>
          </div>

          <div>
            <h4 className="text-xs font-semibold uppercase tracking-wider text-navy-500 mb-3">Account</h4>
            <ul className="space-y-2 text-sm text-navy-700">
              <li><Link to="/login" className="hover:text-teal transition">Sign In</Link></li>
              <li><Link to="/register" className="hover:text-teal transition">Create Account</Link></li>
              <li><Link to="/orders" className="hover:text-teal transition">Order Tracking</Link></li>
            </ul>
          </div>
        </div>

        <div className="pt-6 flex flex-col sm:flex-row justify-between items-start sm:items-center gap-3 text-xs text-navy-500">
          <p>Portfolio demonstration only. Not a licensed pharmacy or medical advice provider.</p>
          <p className="font-mono">&copy; 2026 MediFind</p>
        </div>
      </div>
    </footer>
  );
}
