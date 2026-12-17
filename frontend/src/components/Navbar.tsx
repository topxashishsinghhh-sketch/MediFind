import { useState } from 'react';
import { Link, NavLink, useNavigate } from 'react-router-dom';
import { useCart } from '../context/CartContext';
import { useAuth } from '../context/AuthContext';
import { BagIcon, SearchIcon, ShieldCheckIcon, UserIcon } from './Icons';

export default function Navbar() {
  const { itemCount } = useCart();
  const { user, isAuthenticated, logout } = useAuth();
  const [query, setQuery] = useState('');
  const navigate = useNavigate();

  const handleSearch = (e: React.FormEvent) => {
    e.preventDefault();
    const trimmed = query.trim();
    if (trimmed) {
      navigate(`/medicines?search=${encodeURIComponent(trimmed)}`);
    } else {
      navigate('/medicines');
    }
  };

  const navLinkClass = ({ isActive }: { isActive: boolean }) =>
    `text-sm font-medium transition-colors ${
      isActive ? 'text-teal-900 font-semibold' : 'text-navy-600 hover:text-navy'
    }`;

  return (
    <header className="sticky top-0 z-40 bg-white border-b border-navy-200">
      <div className="bg-navy text-white text-xs py-1.5 px-4">
        <div className="max-w-7xl mx-auto flex flex-wrap items-center justify-between gap-2">
          <span className="flex items-center gap-1.5 text-slate-200">
            <ShieldCheckIcon className="w-3.5 h-3.5 text-teal-200" />
            FEFO Batch-Verified Dispensing • Portfolio Pharmacy Platform (Demo Data)
          </span>
          <span className="hidden sm:inline font-mono text-slate-300">
            C++17 Crow + SQLite3 • React 19
          </span>
        </div>
      </div>

      <div className="max-w-7xl mx-auto px-4 sm:px-6 h-16 flex items-center justify-between gap-4">
        <div className="flex items-center gap-7">
          <Link to="/" className="flex items-center gap-2.5 no-underline shrink-0">
            <div className="w-8 h-8 rounded-lg bg-teal flex items-center justify-center">
              <svg className="w-5 h-5 text-white" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2.5">
                <path d="M12 5v14M5 12h14" strokeLinecap="round" />
              </svg>
            </div>
            <span className="text-xl font-bold tracking-tight text-navy font-display">MediFind</span>
          </Link>

          <nav className="hidden lg:flex items-center gap-6">
            <NavLink to="/medicines" className={navLinkClass}>
              Medicines
            </NavLink>
            <NavLink to="/healthcare" className={navLinkClass}>
              Healthcare
            </NavLink>
            {isAuthenticated && (
              <>
                <NavLink to="/orders" className={navLinkClass}>
                  My Orders
                </NavLink>
                <NavLink to="/prescriptions" className={navLinkClass}>
                  Prescriptions
                </NavLink>
              </>
            )}
            {isAuthenticated && (user?.role === 'employee' || user?.role === 'admin') && (
              <NavLink to="/operations" className={navLinkClass}>
                Operations
              </NavLink>
            )}
          </nav>
        </div>

        <form onSubmit={handleSearch} className="hidden md:flex flex-1 max-w-md relative">
          <SearchIcon className="w-4 h-4 text-navy-500 absolute left-3 top-1/2 -translate-y-1/2 pointer-events-none" />
          <input
            type="text"
            value={query}
            onChange={(e) => setQuery(e.target.value)}
            placeholder="Search medicines, generics, devices..."
            className="w-full pl-9 pr-4 py-2 text-sm bg-soft-grey border border-navy-200 rounded-lg text-navy placeholder:text-navy-500 focus:outline-none focus:bg-white focus:border-teal transition"
          />
        </form>

        <div className="flex items-center gap-3 shrink-0">
          <Link
            to="/cart"
            className="relative flex items-center gap-2 px-3 py-2 rounded-lg border border-navy-200 text-navy hover:border-navy-300 hover:bg-soft-grey transition text-sm font-medium"
          >
            <BagIcon className="w-4 h-4 text-navy-700" />
            <span className="hidden sm:inline">Cart</span>
            <span className="tabular-nums px-1.5 py-0.5 text-xs font-semibold rounded-md bg-teal-50 text-teal-900 border border-teal-200">
              {itemCount}
            </span>
          </Link>

          {isAuthenticated && user ? (
            <div className="flex items-center gap-2.5">
              <div className="hidden sm:flex items-center gap-2 px-2.5 py-1.5 rounded-lg bg-soft-grey border border-navy-200">
                <UserIcon className="w-4 h-4 text-teal-900" />
                <div className="leading-tight">
                  <div className="text-xs font-semibold text-navy">{user.fullName}</div>
                  <div className="text-[10px] uppercase tracking-wider font-mono text-navy-500">
                    {user.role}
                  </div>
                </div>
              </div>
              <button
                onClick={() => {
                  logout();
                  navigate('/');
                }}
                className="px-3 py-2 rounded-lg text-xs font-medium text-navy-600 hover:text-navy hover:bg-navy-50 border border-navy-200 transition cursor-pointer"
              >
                Sign out
              </button>
            </div>
          ) : (
            <div className="flex items-center gap-2">
              <Link
                to="/login"
                className="px-3.5 py-2 rounded-lg text-sm font-medium text-navy-700 hover:bg-navy-50 transition"
              >
                Sign in
              </Link>
              <Link
                to="/register"
                className="px-3.5 py-2 rounded-lg text-sm font-medium bg-teal text-white hover:bg-teal-900 transition"
              >
                Register
              </Link>
            </div>
          )}
        </div>
      </div>

      {/* Mobile secondary nav */}
      <div className="lg:hidden border-t border-navy-100 px-4 py-2 flex items-center gap-5 overflow-x-auto bg-white">
        <NavLink to="/medicines" className={navLinkClass}>
          Medicines
        </NavLink>
        <NavLink to="/healthcare" className={navLinkClass}>
          Healthcare
        </NavLink>
        {isAuthenticated && (
          <NavLink to="/orders" className={navLinkClass}>
            My Orders
          </NavLink>
        )}
        {isAuthenticated && (user?.role === 'employee' || user?.role === 'admin') && (
          <NavLink to="/operations" className={navLinkClass}>
            Operations
          </NavLink>
        )}
      </div>
    </header>
  );
}
