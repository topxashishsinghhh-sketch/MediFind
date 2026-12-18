import { ShieldCheckIcon } from '../components/Icons';

export default function SecurityPrivacy() {
  return (
    <div className="max-w-4xl mx-auto px-4 sm:px-6 py-10 space-y-8">
      <div className="pb-5 border-b border-navy-200">
        <div className="inline-flex items-center gap-2 px-3 py-1 rounded-full bg-teal-50 border border-teal-200 text-teal-900 text-xs font-semibold mb-3">
          <ShieldCheckIcon className="w-3.5 h-3.5" />
          Accountability, Transparency &amp; Patient Data Protection
        </div>
        <h1 className="text-3xl font-bold text-navy">Security, Privacy, Consent &amp; Terms of Use</h1>
        <p className="text-sm text-navy-600 mt-1">
          Comprehensive governance, clinical safety boundaries, and accountability standards for MediFind users,
          pharmacists, and administrators.
        </p>
      </div>

      <section className="bg-white rounded-xl border border-navy-200 p-6 space-y-3">
        <h2 className="text-lg font-bold text-navy">1. Accountability &amp; Clinical Governance</h2>
        <ul className="list-disc pl-5 space-y-2 text-sm text-navy-700 leading-relaxed">
          <li>
            <strong>Pharmacist Verification Accountability:</strong> Every prescription-required (`Rx`) and
            extreme-condition (`Extreme Rx`) order is gated by explicit pharmacist review. Approving or rejecting
            a prescription records the reviewing staff ID, decision rationale, and UTC timestamp in SQLite.
          </li>
          <li>
            <strong>Zero Unsupervised Extreme-Condition Dispensing:</strong> Medications classified as
            <em> Extreme Condition (Doctor Permission Mandatory)</em>—including anticoagulants, insulin, opioids,
            antiarrhythmics, immunosuppressants, and ICU reserve antibiotics—are strictly blocked at checkout unless
            an approved, consensual prescription explicitly covers that exact product.
          </li>
          <li>
            <strong>Immutable Audit Trail:</strong> All sensitive actions (user registration, staff creation, product
            and batch intake, prescription submission/review, dosage supply calculations, and order state changes)
            are logged in `audit_logs` for full operational accountability.
          </li>
        </ul>
      </section>

      <section id="transparency" className="bg-white rounded-xl border border-navy-200 p-6 space-y-3">
        <h2 className="text-lg font-bold text-navy">2. Inventory &amp; Pricing Transparency</h2>
        <ul className="list-disc pl-5 space-y-2 text-sm text-navy-700 leading-relaxed">
          <li>
            <strong>Batch-Level FEFO Disclosure:</strong> Customers can inspect exact batch IDs, expiry dates, and
            available quantities before ordering. Expired or blocked batches are automatically excluded from both
            displayed stock and FEFO allocation.
          </li>
          <li>
            <strong>Age-Group &amp; Contraindication Disclosure:</strong> Every medicine lists its intended therapeutic
            use, administration timing, recommended age group, and restricted/contraindicated populations.
          </li>
          <li>
            <strong>Atomic Stock &amp; Refund Transparency:</strong> Orders reserve stock atomically inside SQLite
            transactions. If payment fails or an order is cancelled prior to dispatch, reserved or deducted units are
            automatically restored to inventory.
          </li>
        </ul>
      </section>

      <section id="privacy" className="bg-white rounded-xl border border-navy-200 p-6 space-y-3">
        <h2 className="text-lg font-bold text-navy">3. Explicit Patient Consent &amp; Medical File Privacy</h2>
        <ul className="list-disc pl-5 space-y-2 text-sm text-navy-700 leading-relaxed">
          <li>
            <strong>Opt-In Consent Gate:</strong> MediFind refuses to store, process, or serve any uploaded medical
            file (`.pdf`, `.png`, `.jpg`, `.txt`) or prescription dosage schedule unless the patient explicitly checks
            and submits informed consent (`consent_given = 1` with timestamp).
          </li>
          <li>
            <strong>Strict Purpose Limitation:</strong> Uploaded medical files and dosage schedules are accessed solely
            by the patient and authorized reviewing pharmacists for verification and exact supply math (1-day, 2-day,
            or 1-week quantities).
          </li>
          <li>
            <strong>No Cross-Drug Substitution or Disease Inference:</strong> MediFind never substitutes a different
            medicine or recommends unprescribed drugs based on symptoms or disease names. Supply calculations fail
            closed unless the exact `productId` appears on the verified prescription and requested days do not exceed
            the prescribed `maxDays`.
          </li>
          <li>
            <strong>Credential &amp; Session Security:</strong> Passwords are salted and hashed with PBKDF2-HMAC-SHA256
            and verified in constant time. Session tokens are stored in SQLite and scoped by Role-Based Access Control
            (`customer`, `employee`, `admin`).
          </li>
        </ul>
      </section>

      <section id="terms" className="bg-white rounded-xl border border-navy-200 p-6 space-y-3">
        <h2 className="text-lg font-bold text-navy">4. Terms of Use &amp; Patient Responsibilities</h2>
        <ul className="list-disc pl-5 space-y-2 text-sm text-navy-700 leading-relaxed">
          <li>
            <strong>Accurate Patient Information:</strong> Patients are responsible for providing authentic, unexpired
            prescriptions and accurate delivery/age information. Misrepresentation of prescription documents or
            attempting to bypass doctor authorization violates these Terms.
          </li>
          <li>
            <strong>Pediatric, Pregnancy &amp; Geriatric Caution:</strong> Age-group guidance shown on product pages is
            informational. Always confirm pediatric, pregnancy, lactation, renal, or hepatic dosing with a licensed
            physician before administration.
          </li>
          <li>
            <strong>Wellness &amp; Nutrition Disclaimer:</strong> Daily nutrition and device-monitoring checklists
            (e.g., Vitamin C, Omega-3, BP/SpO2 logging) are general preventive wellness reminders and do not replace
            emergency medical care or clinical diagnosis.
          </li>
          <li>
            <strong>Demonstration Platform Notice:</strong> MediFind is an educational/portfolio software system.
            Simulated payment methods are provided strictly to demonstrate transactional stock reservation and
            rollback behavior; no real payment card data is collected.
          </li>
        </ul>
      </section>
    </div>
  );
}
