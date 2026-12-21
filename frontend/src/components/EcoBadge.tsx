import { LeafIcon } from './Icons';

interface EcoBadgeProps {
  score: number;
  packaging?: Product['packaging'];
  className?: string;
}

function getEcoColor(score: number): string {
  if (score >= 80) return 'bg-emerald-50 text-emerald-800 border-emerald-200';
  if (score >= 60) return 'bg-teal-50 text-teal-900 border-teal-200';
  if (score >= 40) return 'bg-amber-50 text-amber-800 border-amber-200';
  return 'bg-rose-50 text-rose-800 border-rose-200';
}

function getEcoLabel(score: number): string {
  if (score >= 80) return 'Eco: Excellent';
  if (score >= 60) return 'Eco: Good';
  if (score >= 40) return 'Eco: Fair';
  return 'Eco: Needs Work';
}

export function EcoBadge({ score, packaging, className }: EcoBadgeProps) {
  const color = getEcoColor(score);

  return (
    <span
      className={`px-2.5 py-0.5 rounded text-[10px] font-semibold border flex items-center gap-1.5 ${color} ${className ?? ''}`}
      title={`Eco score ${score}/100${packaging ? ` • ${packaging} packaging` : ''}`}
    >
      <LeafIcon className="w-3 h-3" />
      {getEcoLabel(score)}
      {packaging && (
        <span className="w-px h-3 bg-current opacity-40 mx-1" />
      )}
      {packaging && (
        <span className="text-[9px] uppercase tracking-wider opacity-80">{packaging}</span>
      )}
    </span>
  );
}
