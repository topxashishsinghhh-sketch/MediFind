import { useState } from 'react';
import { Link, useNavigate } from 'react-router-dom';
import { authApi } from '../services/api';
import { useAuth } from '../context/AuthContext';

export default function Register() {
  const [fullName, setFullName] = useState('');
  const [email, setEmail] = useState('');
  const [phone, setPhone] = useState('');
  const [password, setPassword] = useState('');
  const [error, setError] = useState<string | null>(null);
  const [submitting, setSubmitting] = useState(false);
  const { login } = useAuth();
  const navigate = useNavigate();

  const handleSubmit = async (e: React.FormEvent) => {
    e.preventDefault();
    setError(null);

    if (password.length < 6) {
      setError('Password must be at least 6 characters.');
      return;
    }

    setSubmitting(true);
    const res = await authApi.register({
      fullName: fullName.trim(),
      email: email.trim(),
      phone: phone.trim(),
      password,
    });
    setSubmitting(false);

    if (res.error || !res.data) {
      setError(res.error || 'Registration failed.');
      return;
    }

    login(res.data.token, res.data.user);
    navigate('/');
  };

  return (
    <div className="min-h-[72vh] flex items-center justify-center px-4 py-12">
      <div className="w-full max-w-md bg-white border border-navy-200 rounded-xl p-7 shadow-xs">
        <div className="mb-6">
          <h1 className="text-2xl font-bold text-navy">Create Customer Account</h1>
          <p className="text-sm text-navy-600 mt-1">
            Register to place orders, manage delivery addresses, and track dispatches.
          </p>
        </div>

        {error && (
          <div className="mb-4 px-3.5 py-2.5 rounded-lg bg-rose-50 border border-rose-200 text-rose-700 text-xs font-medium">
            {error}
          </div>
        )}

        <form className="space-y-4" onSubmit={handleSubmit}>
          <div>
            <label className="block text-xs font-semibold text-navy-700 mb-1.5">Full Name</label>
            <input
              type="text"
              value={fullName}
              onChange={(e) => setFullName(e.target.value)}
              required
              className="w-full px-3.5 py-2.5 rounded-lg bg-soft-grey border border-navy-200 text-sm text-navy focus:outline-none focus:bg-white focus:border-teal transition"
              placeholder="Aarav Sharma"
            />
          </div>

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
            <label className="block text-xs font-semibold text-navy-700 mb-1.5">Phone Number</label>
            <input
              type="tel"
              value={phone}
              onChange={(e) => setPhone(e.target.value)}
              className="w-full px-3.5 py-2.5 rounded-lg bg-soft-grey border border-navy-200 text-sm text-navy focus:outline-none focus:bg-white focus:border-teal transition"
              placeholder="+1 (555) 234-5678"
            />
          </div>

          <div>
            <label className="block text-xs font-semibold text-navy-700 mb-1.5">
              Password <span className="text-navy-500 font-normal">(min. 6 characters)</span>
            </label>
            <input
              type="password"
              value={password}
              onChange={(e) => setPassword(e.target.value)}
              required
              minLength={6}
              className="w-full px-3.5 py-2.5 rounded-lg bg-soft-grey border border-navy-200 text-sm text-navy focus:outline-none focus:bg-white focus:border-teal transition"
              placeholder="••••••••"
            />
          </div>

          <button
            type="submit"
            disabled={submitting}
            className="w-full py-2.5 rounded-lg bg-teal text-white text-sm font-semibold hover:bg-teal-900 transition disabled:opacity-50 cursor-pointer"
          >
            {submitting ? 'Creating Account...' : 'Create Account'}
          </button>
        </form>

        <p className="mt-5 text-center text-xs text-navy-600">
          Already registered?{' '}
          <Link to="/login" className="text-teal-900 font-semibold hover:underline">
            Sign in
          </Link>
        </p>
      </div>
    </div>
  );
}
