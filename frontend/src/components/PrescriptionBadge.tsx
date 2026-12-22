import { ShieldAlertIcon } from './Icons';

interface PrescriptionBadgeProps {
  level: 'otc' | 'rx' | 'extreme_rx' | undefined;
  prescriptionRequired?: boolean;
  className?: string;
}

/**
 * Prominent prescription requirement badge with clear visual hierarchy
 * - OTC: Green (safe for self-medication)
 * - Rx Required: Amber/Orange (pharmacist verification needed)
 * - Extreme Rx: Red (doctor prescription mandatory, specialist only)
 */
export default function PrescriptionBadge({ 
  level, 
  prescriptionRequired, 
  className = '' 
}: PrescriptionBadgeProps) {
  const effectiveLevel = level ?? (prescriptionRequired ? 'rx' : 'otc');
  
  const configs = {
    otc: {
      label: 'OTC',
      description: 'Over the Counter',
      icon: '✓',
      base: 'bg-emerald-50 text-emerald-800 border-emerald-200',
      dot: 'bg-emerald-500',
      hover: 'hover:bg-emerald-100',
      long: 'OTC - No prescription needed',
    },
    rx: {
      label: 'Rx Required',
      description: 'Prescription Required',
      icon: '℞',
      base: 'bg-amber-50 text-amber-800 border-amber-200',
      dot: 'bg-amber-500',
      hover: 'hover:bg-amber-100',
      long: 'Rx Required - Pharmacist verification needed',
    },
    extreme_rx: {
      label: 'Doctor Rx Only',
      description: 'Specialist Prescription Mandatory',
      icon: '⚠',
      base: 'bg-rose-50 text-rose-800 border-rose-200',
      dot: 'bg-rose-500',
      hover: 'hover:bg-rose-100',
      long: 'Extreme Rx - Doctor prescription mandatory',
    },
  } as const;

  const config = configs[effectiveLevel];

  return (
    <span
      className={`inline-flex items-center gap-1.5 px-2.5 py-1 rounded-lg font-semibold text-xs border transition-all duration-200 cursor-help ${config.base} ${className}`}
      title={config.long}
    >
      <span className="relative flex items-center justify-center w-4 h-4 rounded-full">
        <span className={`${config.dot} w-1.5 h-1.5 rounded-full`} />
      </span>
      <span className="font-medium">{config.label}</span>
      {effectiveLevel === 'extreme_rx' && (
        <ShieldAlertIcon className="w-3 h-3 text-rose-600" />
      )}
    </span>
  );
}