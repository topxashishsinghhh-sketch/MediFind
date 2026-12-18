import { Link } from 'react-router-dom';

export default function Footer() {
  return (
    <footer className="bg-white border-t border-navy-200 mt-auto">
      <div className="max-w-7xl mx-auto px-4 sm:px-6 py-10">
        <div className="grid grid-cols-1 md:grid-cols-3 gap-8 pb-8 border-b border-navy-100">
          <div>
            <div className="flex items-center gap-2 mb-3">
              <div className="w-7 h-7 rounded-md bg-teal flex items-center justify-center">
                <svg className="w-4 h-4 text-white" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2.5">
                  <path d="M12 5v14M5 12h14" strokeLinecap="round" />
                </svg>
              </div>
              <span className="text-lg font-bold text-navy font-display">MediFind</span>
            </div>
            <p className="text-sm text-navy-600 max-w-sm leading-relaxed">
              Batch-verified medicines, diagnostic devices, and daily nutrition guidance with consensual prescription care.
            </p>
          </div>

          <div>
            <h4 className="text-xs font-semibold uppercase tracking-wider text-navy-500 mb-3">Account</h4>
            <ul className="space-y-2 text-sm text-navy-700">
              <li><Link to="/login" className="hover:text-teal transition">Sign In</Link></li>
              <li><Link to="/register" className="hover:text-teal transition">Create Account</Link></li>
              <li><Link to="/orders" className="hover:text-teal transition">Order Tracking</Link></li>
              <li><Link to="/prescriptions" className="hover:text-teal transition">My Prescriptions</Link></li>
            </ul>
          </div>

          <div>
            <h4 className="text-xs font-semibold uppercase tracking-wider text-navy-500 mb-3">Security &amp; Privacy</h4>
            <ul className="space-y-2 text-sm text-navy-700">
              <li><Link to="/security-privacy" className="hover:text-teal transition">Security Policy</Link></li>
              <li><Link to="/security-privacy#privacy" className="hover:text-teal transition">Medical Data Privacy Notice</Link></li>
              <li><Link to="/security-privacy#terms" className="hover:text-teal transition">Terms of Use &amp; Consent</Link></li>
            </ul>
          </div>
        </div>

        <div className="pt-6 flex flex-col sm:flex-row justify-between items-start sm:items-center gap-3 text-xs text-navy-500">
          <p>Demonstration pharmacy platform. Always consult a licensed physician for medical decisions.</p>
          <p className="font-mono">&copy; 2026 MediFind</p>
        </div>
      </div>
    </footer>
  );
}
