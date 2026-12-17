import { useState } from 'react';
import { Link, useNavigate } from 'react-router-dom';
import { authApi } from '../services/api';
import { useAuth } from '../context/AuthContext';

const DEMO_ACCOUNTS = [
  { label: 'Customer', email: 'customer@medifind.demo', pass: 'Cust123!', role: 'Browse & Checkout' },
  { label: 'Pharmacist', email: 'employee@medifind.demo', pass: 'Emp123!', role: 'Fulfillment & Alerts' },
  { label: 'Admin', email: 'admin@medifind.demo', pass: 'Admin123!', role: 'Catalog, Batches & Audit' },
];

export default function Login() {
  const [email, setEmail] = useState('');
  const [password, setPassword] = useState('');
  const [error, setError] = useState<string | null>(null);
  const [submitting, setSubmitting] = useState(false);
  const { login } = useAuth();
  const navigate = useNavigate();

  const submitCredentials = async (targetEmail: string, targetPassword: string) => {
    setError(null);
    setSubmitting(true);
    const res = await authApi.login({ email: targetEmail.trim(), password: targetPassword });
    setSubmitting(false);

    if (res.error || !res.data) {
      setError(res.error || 'Invalid credentials');
      return;
    }

    login(res.data.token, res.data.user);
    if (res.data.user.role === 'admin' || res.data.user.role === 'employee') {
      navigate('/operations');
    } else {
      navigate('/');
    }
  };

  const handleSubmit = (e: React.FormEvent) => {
    e.preventDefault();
    if (!email.trim() || !password) {
      setError('Email and password are required.');
      return;
    }
    submitCredentials(email, password);
  };

  return (
    <div className="min-h-[72vh] flex items-center justify-center px-4 py-12">
      <div className="w-full max-w-md space-y-5">
        <div className="bg-white border border-navy-200 rounded-xl p-7 shadow-xs">
          <div className="mb-6">
            <h1 className="text-2xl font-bold text-navy">Sign in to MediFind</h1>
            <p className="text-sm text-navy-600 mt-1">
              Access your prescriptions, saved addresses, and order tracking.
            </p>
          </div>

          {error && (
            <div className="mb-4 px-3.5 py-2.5 rounded-lg bg-rose-50 border border-rose-200 text-rose-700 text-xs font-medium">
              {error}
            </div>
          )}

          <form className="space-y-4" onSubmit={handleSubmit}>
            <div>
              <label className="block text-xs font-semibold text-navy-700 mb-1.5">Email Address</label>
              <input
                type="email"
                value={email}
                onChange={(e) => setEmail(e.target.value)}
                required
                className="w-full px-3.5 py-2.5 rounded-lg bg-soft-grey border border-navy-200 text-sm text-navy focus:outline-none focus:bg-white focus:border-teal transition"
                placeholder="you@example.com"
              />
            </div>

            <div>
              <label className="block text-xs font-semibold text-navy-700 mb-1.5">Password</label>
              <input
                type="password"
                value={password}
                onChange={(e) => setPassword(e.target.value)}
                required
                className="w-full px-3.5 py-2.5 rounded-lg bg-soft-grey border border-navy-200 text-sm text-navy focus:outline-none focus:bg-white focus:border-teal transition"
                placeholder="••••••••"
              />
            </div>

            <button
              type="submit"
              disabled={submitting}
              className="w-full py-2.5 rounded-lg bg-teal text-white text-sm font-semibold hover:bg-teal-900 transition disabled:opacity-50 cursor-pointer"
            >
              {submitting ? 'Signing in...' : 'Sign In'}
            </button>
          </form>

          <p className="mt-5 text-center text-xs text-navy-600">
            New to MediFind?{' '}
            <Link to="/register" className="text-teal-900 font-semibold hover:underline">
              Create an account
            </Link>
          </p>
        </div>

        {/* Demo Quick Sign-In */}
        <div className="bg-white border border-navy-200 rounded-xl p-5">
          <div className="text-xs font-semibold uppercase tracking-wider text-navy-500 mb-3">
            Quick Demo Accounts
          </div>
          <div className="space-y-2">
            {DEMO_ACCOUNTS.map((acc) => (
              <button
                key={acc.email}
                type="button"
                disabled={submitting}
                onClick={() => {
                  setEmail(acc.email);
                  setPassword(acc.pass);
                  submitCredentials(acc.email, acc.pass);
                }}
                className="w-full flex items-center justify-between px-3 py-2 rounded-lg border border-navy-200 hover:border-teal hover:bg-teal-50/40 transition text-left cursor-pointer"
              >
                <div>
                  <div className="text-xs font-semibold text-navy">{acc.label}</div>
                  <div className="text-[11px] font-mono text-navy-500">{acc.email}</div>
                </div>
                <span className="text-[11px] font-medium text-teal-900">{acc.role} →</span>
              </button>
            ))}
          </div>
        </div>
      </div>
    </div>
  );
}
