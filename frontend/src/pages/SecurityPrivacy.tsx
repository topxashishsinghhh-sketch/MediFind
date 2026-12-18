import { ShieldCheckIcon } from '../components/Icons';

export default function SecurityPrivacy() {
  return (
    <div className="max-w-4xl mx-auto px-4 sm:px-6 py-10 space-y-8">
      <div className="pb-5 border-b border-navy-200">
        <div className="inline-flex items-center gap-2 px-3 py-1 rounded-full bg-teal-50 border border-teal-200 text-teal-900 text-xs font-semibold mb-3">
          <ShieldCheckIcon className="w-3.5 h-3.5" />
          Patient Data Protection &amp; Compliance
        </div>
        <h1 className="text-3xl font-bold text-navy">Security, Privacy &amp; Terms of Use</h1>
        <p className="text-sm text-navy-600 mt-1">
          How MediFind protects your account credentials, medical files, and prescription records.
        </p>
      </div>

      <section className="bg-white rounded-xl border border-navy-200 p-6 space-y-3">
        <h2 className="text-lg font-bold text-navy">1. Security Controls</h2>
        <ul className="list-disc pl-5 space-y-2 text-sm text-navy-700 leading-relaxed">
          <li>
            <strong>Credential Hashing:</strong> Passwords are never stored in plaintext. Each password is hashed with
            per-user random salts using PBKDF2-HMAC-SHA256 and verified in constant time.
          </li>
          <li>
            <strong>Role-Based Access Control (RBAC):</strong> Customer orders, delivery addresses, and medical files are
            strictly isolated to the authenticated owner and authorized pharmacy staff.
          </li>
          <li>
            <strong>Immutable Audit Logging:</strong> Every prescription submission, pharmacist review, supply calculation,
            and order state transition is recorded in our SQLite audit ledger.
          </li>
        </ul>
      </section>

      <section id="privacy" className="bg-white rounded-xl border border-navy-200 p-6 space-y-3">
        <h2 className="text-lg font-bold text-navy">2. Medical File &amp; Prescription Privacy Notice</h2>
        <ul className="list-disc pl-5 space-y-2 text-sm text-navy-700 leading-relaxed">
          <li>
            <strong>Explicit Consent Required:</strong> MediFind will not store, process, or read any uploaded medical file
            or prescription unless you explicitly grant consent at submission time.
          </li>
          <li>
            <strong>Purpose Limitation:</strong> Prescription records are used solely for pharmacist verification and
            deterministic dosage-duration quantity calculation (1-day, 2-day, or 1-week supply).
          </li>
          <li>
            <strong>Zero Cross-Drug Substitution:</strong> MediFind never recommends or substitutes different medications
            for a condition; only exact medications listed on a verified prescription are eligible.
          </li>
        </ul>
      </section>

      <section id="terms" className="bg-white rounded-xl border border-navy-200 p-6 space-y-3">
        <h2 className="text-lg font-bold text-navy">3. Terms of Use</h2>
        <p className="text-sm text-navy-700 leading-relaxed">
          Daily nutrition guidance and diagnostic device reminders provided on MediFind are general wellness information
          and do not constitute medical diagnosis or treatment advice. Simulated payment options are for platform
          demonstration only and do not collect live payment card numbers.
        </p>
      </section>
    </div>
  );
}
