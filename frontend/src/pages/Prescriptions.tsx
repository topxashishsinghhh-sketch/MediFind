import { useState, useEffect, useCallback } from 'react';
import { Link } from 'react-router-dom';
import { prescriptionApi, productApi } from '../services/api';
import type { Prescription, Product, SupplyCalculation } from '../services/api';
import { useAuth } from '../context/AuthContext';
import { useCart } from '../context/CartContext';
import { ShieldCheckIcon } from '../components/Icons';

export default function Prescriptions() {
  const { isAuthenticated, loading: authLoading } = useAuth();
  const { addItem } = useCart();

  const [prescriptions, setPrescriptions] = useState<Prescription[]>([]);
  const [products, setProducts] = useState<Product[]>([]);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<string | null>(null);
  const [message, setMessage] = useState<string | null>(null);

  // Supply calculator state keyed by prescriptionId-productId
  const [calculations, setCalculations] = useState<Record<string, SupplyCalculation>>({});

  // Submit new prescription form
  const [doctorName, setDoctorName] = useState('');
  const [notes, setNotes] = useState('');
  const [filePath, setFilePath] = useState('');
  const [selectedFile, setSelectedFile] = useState<{ name: string; type: string; base64: string } | null>(null);
  const [productId, setProductId] = useState<number>(2);
  const [dosePerIntake, setDosePerIntake] = useState<number>(1);
  const [intakesPerDay, setIntakesPerDay] = useState<number>(2);
  const [maxDays, setMaxDays] = useState<number>(7);
  const [consentGiven, setConsentGiven] = useState(false);
  const [submitting, setSubmitting] = useState(false);

  const loadData = useCallback(async () => {
    setLoading(true);
    const [rxRes, prodRes] = await Promise.all([
      prescriptionApi.list(),
      productApi.list({ category: 'medicine' }),
    ]);
    if (rxRes.error) setError(rxRes.error);
    else setPrescriptions(rxRes.data ?? []);
    if (prodRes.data) {
      setProducts(prodRes.data);
      const rxMed = prodRes.data.find((p) => p.prescriptionRequired) ?? prodRes.data[0];
      if (rxMed) setProductId(rxMed.id);
    }
    setLoading(false);
  }, []);

  useEffect(() => {
    if (isAuthenticated) {
      loadData();
    } else if (!authLoading) {
      setLoading(false);
    }
  }, [isAuthenticated, authLoading, loadData]);

  const handleFileChange = (e: React.ChangeEvent<HTMLInputElement>) => {
    const file = e.target.files?.[0];
    if (!file) {
      setSelectedFile(null);
      return;
    }
    if (file.size > 2 * 1024 * 1024) {
      setError('Medical file must be smaller than 2 MB.');
      return;
    }
    const reader = new FileReader();
    reader.onload = () => {
      const result = typeof reader.result === 'string' ? reader.result : '';
      const commaIdx = result.indexOf(',');
      const base64 = commaIdx >= 0 ? result.slice(commaIdx + 1) : result;
      setSelectedFile({
        name: file.name,
        type: file.type || 'application/octet-stream',
        base64,
      });
      setFilePath(file.name);
    };
    reader.readAsDataURL(file);
  };

  const handleOpenFile = async (rxId: number) => {
    setError(null);
    const res = await prescriptionApi.getFile(rxId);
    if (res.error || !res.data) {
      setError(res.error || 'Unable to load medical file from SQLite.');
      return;
    }
    const dataUrl = `data:${res.data.mimeType};base64,${res.data.fileData}`;
    const win = window.open();
    if (win) {
      win.document.write(
        `<title>${res.data.fileName}</title><iframe src="${dataUrl}" style="border:0;width:100%;height:100vh;"></iframe>`
      );
    }
  };

  const handleSubmit = async (e: React.FormEvent) => {
    e.preventDefault();
    setError(null);
    setMessage(null);
    if (!consentGiven) {
      setError('Explicit consent is required before MediFind can store or read your prescription.');
      return;
    }

    setSubmitting(true);
    const res = await prescriptionApi.submit({
      doctorName: doctorName.trim(),
      notes: notes.trim(),
      filePath: filePath.trim() || 'patient_prescription.pdf',
      fileName: selectedFile?.name,
      mimeType: selectedFile?.type,
      fileData: selectedFile?.base64,
      consentGiven,
      items: [{ productId, dosePerIntake, intakesPerDay, maxDays }],
    });
    setSubmitting(false);

    if (res.error) {
      setError(res.error);
      return;
    }
    setMessage('Prescription & medical file stored in SQLite with consent. Awaiting pharmacist verification.');
    setDoctorName('');
    setNotes('');
    setFilePath('');
    setSelectedFile(null);
    setConsentGiven(false);
    loadData();
  };

  const handleCalculate = async (rxId: number, targetProductId: number, days: number) => {
    setError(null);
    const res = await prescriptionApi.calculateSupply(rxId, targetProductId, days);
    if (res.error || !res.data) {
      setError(res.error || 'Unable to calculate supply.');
      return;
    }
    setCalculations((prev) => ({ ...prev, [`${rxId}-${targetProductId}`]: res.data! }));
  };

  const handleAddCalculatedToCart = (calc: SupplyCalculation) => {
    const prod = products.find((p) => p.id === calc.productId);
    if (!prod) return;
    addItem(prod, calc.unitsNeeded);
    setMessage(`Added ${calc.unitsNeeded} unit(s) of ${calc.productName} (${calc.days}-day supply) to cart.`);
  };

  if (authLoading || loading) {
    return (
      <div className="max-w-6xl mx-auto px-4 sm:px-6 py-8">
        <div className="bg-white rounded-xl border border-navy-200 p-8 h-56 animate-pulse" />
      </div>
    );
  }

  if (!isAuthenticated) {
    return (
      <div className="max-w-lg mx-auto px-4 py-16 text-center">
        <div className="bg-white rounded-xl border border-navy-200 p-8 space-y-4">
          <h1 className="text-xl font-bold text-navy">Sign in to manage prescriptions</h1>
          <p className="text-sm text-navy-600">
            Prescription records and dosage calculations are strictly private to your authenticated account.
          </p>
          <Link to="/login" className="inline-block px-5 py-2.5 rounded-lg bg-teal text-white text-sm font-semibold">
            Sign In
          </Link>
        </div>
      </div>
    );
  }

  return (
    <div className="max-w-6xl mx-auto px-4 sm:px-6 py-8 space-y-8">
      <div className="pb-5 border-b border-navy-200 flex flex-col sm:flex-row sm:items-end justify-between gap-4">
        <div>
          <span className="text-xs font-mono uppercase tracking-wider text-teal-900">
            Consensual Rx Supply Planner
          </span>
          <h1 className="text-2xl sm:text-3xl font-bold text-navy mt-1">My Prescriptions</h1>
          <p className="text-sm text-navy-600 mt-1">
            Calculate exact 1-day, 2-day, or 1-week quantities strictly from your pharmacist-verified prescription.
          </p>
        </div>
        <div className="flex items-center gap-2 px-3 py-2 rounded-lg bg-teal-50 border border-teal-200 text-xs text-teal-900">
          <ShieldCheckIcon className="w-4 h-4 shrink-0" />
          <span>No cross-drug substitution • Exact Rx match only</span>
        </div>
      </div>

      {error && (
        <div className="px-4 py-3 rounded-lg bg-rose-50 border border-rose-200 text-rose-700 text-xs font-medium">
          {error}
        </div>
      )}
      {message && (
        <div className="px-4 py-3 rounded-lg bg-emerald-50 border border-emerald-200 text-emerald-800 text-xs font-medium">
          {message}
        </div>
      )}

      <div className="grid grid-cols-1 lg:grid-cols-12 gap-6 items-start">
        {/* Existing Prescriptions & Supply Calculator */}
        <div className="lg:col-span-7 space-y-4">
          <h2 className="text-base font-bold text-navy">Your Prescriptions ({prescriptions.length})</h2>

          {prescriptions.length === 0 ? (
            <div className="bg-white rounded-xl border border-navy-200 p-8 text-center text-sm text-navy-600">
              No prescriptions submitted yet. Use the form to upload a prescription with consent.
            </div>
          ) : (
            prescriptions.map((rx) => (
              <div key={rx.id} className="bg-white rounded-xl border border-navy-200 p-5 space-y-4">
                <div className="flex flex-wrap items-start justify-between gap-2 border-b border-navy-100 pb-3">
                  <div>
                    <div className="flex items-center gap-2">
                      <span className="text-sm font-bold text-navy font-mono">Rx #{rx.id}</span>
                      <span
                        className={`px-2 py-0.5 rounded text-[11px] font-semibold capitalize border ${
                          rx.status === 'approved'
                            ? 'bg-emerald-50 text-emerald-700 border-emerald-200'
                            : rx.status === 'rejected'
                            ? 'bg-rose-50 text-rose-700 border-rose-200'
                            : 'bg-amber-50 text-amber-800 border-amber-200'
                        }`}
                      >
                        {rx.status}
                      </span>
                      {rx.consentGiven && (
                        <span className="px-2 py-0.5 rounded text-[10px] font-mono bg-soft-grey text-navy-600 border border-navy-200">
                          Consent Recorded
                        </span>
                      )}
                    </div>
                    <p className="text-xs text-navy-600 mt-1">Prescribed by {rx.doctorName}</p>
                    {rx.notes && <p className="text-xs text-navy-500 mt-0.5">{rx.notes}</p>}
                  </div>
                  <div className="flex flex-col items-end gap-1">
                    <span className="text-[11px] font-mono text-navy-500">{rx.fileName || rx.filePath}</span>
                    {rx.hasFile && (
                      <button
                        type="button"
                        onClick={() => handleOpenFile(rx.id)}
                        className="text-[11px] font-semibold text-teal-900 hover:underline cursor-pointer"
                      >
                        View Medical File
                      </button>
                    )}
                  </div>
                </div>

                {rx.items.map((item) => {
                  const prod = products.find((p) => p.id === item.productId);
                  const calcKey = `${rx.id}-${item.productId}`;
                  const calc = calculations[calcKey];

                  return (
                    <div key={item.id} className="bg-soft-grey rounded-lg p-4 space-y-3 border border-navy-100">
                      <div className="flex flex-wrap items-center justify-between gap-2">
                        <div>
                          <div className="text-sm font-bold text-navy">
                            {prod ? prod.name : `Product #${item.productId}`}
                          </div>
                          <div className="text-xs text-navy-600 font-mono mt-0.5">
                            {item.dosePerIntake} unit(s) × {item.intakesPerDay}/day • Max {item.maxDays} days
                          </div>
                        </div>

                        {rx.status === 'approved' && (
                          <div className="flex flex-wrap items-center gap-1.5">
                            {[1, 2, 7]
                              .filter((d) => d <= item.maxDays)
                              .map((d) => (
                                <button
                                  key={d}
                                  type="button"
                                  onClick={() => handleCalculate(rx.id, item.productId, d)}
                                  className="px-2.5 py-1.5 rounded-md bg-white border border-navy-200 text-xs font-semibold text-navy hover:border-teal hover:text-teal-900 transition cursor-pointer"
                                >
                                  {d === 7 ? '1 Week' : `${d} Day${d > 1 ? 's' : ''}`}
                                </button>
                              ))}
                          </div>
                        )}
                      </div>

                      {rx.status !== 'approved' && (
                        <p className="text-xs text-amber-800">
                          {rx.status === 'pending'
                            ? 'Awaiting pharmacist verification before supply calculation is enabled.'
                            : `Rejected: ${rx.decisionReason || 'Contact pharmacist'}`}
                        </p>
                      )}

                      {calc && (
                        <div className="bg-white rounded-lg p-3 border border-teal-200 flex flex-wrap items-center justify-between gap-3">
                          <div className="text-xs space-y-0.5">
                            <div className="font-semibold text-navy">
                              {calc.days}-Day Verified Supply:{' '}
                              <span className="text-teal-900 font-mono">{calc.unitsNeeded} units</span>
                            </div>
                            <div className="text-navy-500">
                              Live FEFO Stock: {calc.availableStock} available
                            </div>
                          </div>
                          <button
                            type="button"
                            disabled={!calc.canFulfill}
                            onClick={() => handleAddCalculatedToCart(calc)}
                            className="px-3.5 py-1.5 rounded-lg bg-teal text-white text-xs font-semibold hover:bg-teal-900 disabled:opacity-40 cursor-pointer"
                          >
                            {calc.canFulfill ? `Add ${calc.unitsNeeded} to Cart` : 'Insufficient Stock'}
                          </button>
                        </div>
                      )}
                    </div>
                  );
                })}
              </div>
            ))
          )}
        </div>

        {/* Consensual Upload Form */}
        <form onSubmit={handleSubmit} className="lg:col-span-5 bg-white rounded-xl border border-navy-200 p-6 space-y-4">
          <div>
            <h2 className="text-base font-bold text-navy">Upload New Prescription</h2>
            <p className="text-xs text-navy-500 mt-0.5">
              Enter your prescribed medication schedule for pharmacist review.
            </p>
          </div>

          <div>
            <label className="block text-xs font-semibold text-navy-700 mb-1">Prescribing Doctor</label>
            <input
              type="text"
              required
              value={doctorName}
              onChange={(e) => setDoctorName(e.target.value)}
              placeholder="Dr. Elena Vance, MD"
              className="w-full px-3 py-2 rounded-lg bg-soft-grey border border-navy-200 text-xs"
            />
          </div>

          <div>
            <label className="block text-xs font-semibold text-navy-700 mb-1">Prescribed Medication</label>
            <select
              value={productId}
              onChange={(e) => setProductId(Number(e.target.value))}
              className="w-full px-3 py-2 rounded-lg bg-soft-grey border border-navy-200 text-xs"
            >
              {products.map((p) => (
                <option key={p.id} value={p.id}>
                  {p.name} ({p.brand})
                </option>
              ))}
            </select>
          </div>

          <div className="grid grid-cols-3 gap-2.5">
            <div>
              <label className="block text-[11px] font-semibold text-navy-700 mb-1">Units / Dose</label>
              <input
                type="number"
                min={1}
                max={10}
                value={dosePerIntake}
                onChange={(e) => setDosePerIntake(Number(e.target.value))}
                className="w-full px-2.5 py-2 rounded-lg bg-soft-grey border border-navy-200 text-xs"
              />
            </div>
            <div>
              <label className="block text-[11px] font-semibold text-navy-700 mb-1">Times / Day</label>
              <input
                type="number"
                min={1}
                max={6}
                value={intakesPerDay}
                onChange={(e) => setIntakesPerDay(Number(e.target.value))}
                className="w-full px-2.5 py-2 rounded-lg bg-soft-grey border border-navy-200 text-xs"
              />
            </div>
            <div>
              <label className="block text-[11px] font-semibold text-navy-700 mb-1">Max Days</label>
              <input
                type="number"
                min={1}
                max={30}
                value={maxDays}
                onChange={(e) => setMaxDays(Number(e.target.value))}
                className="w-full px-2.5 py-2 rounded-lg bg-soft-grey border border-navy-200 text-xs"
              />
            </div>
          </div>

          <div>
            <label className="block text-xs font-semibold text-navy-700 mb-1">
              Attach Medical File <span className="font-normal text-navy-500">(PDF, PNG, JPG, TXT — stored in SQLite)</span>
            </label>
            <input
              type="file"
              accept=".pdf,.png,.jpg,.jpeg,.txt"
              onChange={handleFileChange}
              className="w-full text-xs text-navy-600 file:mr-3 file:py-1.5 file:px-3 file:rounded-lg file:border file:border-navy-200 file:bg-soft-grey file:text-xs file:font-semibold file:text-navy hover:file:border-teal"
            />
          </div>

          <div>
            <label className="block text-xs font-semibold text-navy-700 mb-1">Dosage Notes</label>
            <textarea
              rows={2}
              value={notes}
              onChange={(e) => setNotes(e.target.value)}
              placeholder="e.g. Take after meals for 7 days"
              className="w-full px-3 py-2 rounded-lg bg-soft-grey border border-navy-200 text-xs"
            />
          </div>

          <label className="flex items-start gap-2.5 p-3 rounded-lg bg-soft-grey border border-navy-200 text-xs text-navy-700 cursor-pointer">
            <input
              type="checkbox"
              checked={consentGiven}
              onChange={(e) => setConsentGiven(e.target.checked)}
              className="mt-0.5 accent-teal"
            />
            <span>
              I explicitly consent to MediFind storing and verifying this prescription solely to calculate my
              prescribed medication quantity. I understand MediFind will never substitute or recommend
              different medicines.
            </span>
          </label>

          <button
            type="submit"
            disabled={submitting}
            className="w-full py-2.5 rounded-lg bg-teal text-white text-xs font-semibold hover:bg-teal-900 transition disabled:opacity-50 cursor-pointer"
          >
            {submitting ? 'Submitting...' : 'Submit Prescription with Consent'}
          </button>
        </form>
      </div>
    </div>
  );
}
