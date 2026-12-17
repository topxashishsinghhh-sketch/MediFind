import type { Product } from '../services/api';

interface ProductArtworkProps {
  product: Pick<Product, 'name' | 'category' | 'dosageForm' | 'prescriptionRequired' | 'imageUrl'>;
  size?: 'sm' | 'md' | 'lg';
}

export default function ProductArtwork({ product, size = 'md' }: ProductArtworkProps) {
  const hasRealImage = product.imageUrl && !product.imageUrl.includes('via.placeholder.com');

  const sizeClass =
    size === 'sm' ? 'w-20 h-20' : size === 'lg' ? 'h-72 w-full' : 'h-40 w-full';

  if (hasRealImage) {
    return (
      <div className={`${sizeClass} bg-navy-50 rounded-lg overflow-hidden flex items-center justify-center border border-navy-100`}>
        <img src={product.imageUrl} alt={product.name} className="max-h-full max-w-full object-contain p-2" />
      </div>
    );
  }

  const isDevice = product.dosageForm.toLowerCase().includes('device');
  const isCapsule = product.dosageForm.toLowerCase().includes('capsule') || product.dosageForm.toLowerCase().includes('softgel');
  const isKit = product.name.toLowerCase().includes('first aid');

  const accent = product.prescriptionRequired
    ? { bg: '#FFFBEB', border: '#FDE68A', primary: '#B45309', secondary: '#FEF3C7' }
    : product.category === 'medicine'
    ? { bg: '#F0FDFA', border: '#CCFBF1', primary: '#0F766E', secondary: '#99F6E4' }
    : { bg: '#F1F5F9', border: '#E2E8F0', primary: '#1E3A5F', secondary: '#CBD5E1' };

  return (
    <div
      className={`${sizeClass} rounded-lg flex items-center justify-center relative overflow-hidden border`}
      style={{ backgroundColor: accent.bg, borderColor: accent.border }}
    >
      {isDevice ? (
        <svg className={size === 'sm' ? 'w-10 h-10' : size === 'lg' ? 'w-28 h-28' : 'w-16 h-16'} viewBox="0 0 64 64" fill="none">
          <rect x="14" y="10" width="36" height="44" rx="6" fill="#FFFFFF" stroke={accent.primary} strokeWidth="2.5" />
          <rect x="20" y="16" width="24" height="16" rx="2.5" fill={accent.secondary} stroke={accent.primary} strokeWidth="1.5" />
          <path d="M23 25h5l2-4 3 8 3-6 2 2h3" stroke={accent.primary} strokeWidth="2" strokeLinecap="round" strokeLinejoin="round" />
          <circle cx="32" cy="43" r="4.5" fill={accent.primary} />
        </svg>
      ) : isKit ? (
        <svg className={size === 'sm' ? 'w-10 h-10' : size === 'lg' ? 'w-28 h-28' : 'w-16 h-16'} viewBox="0 0 64 64" fill="none">
          <path d="M24 18v-4a2 2 0 0 1 2-2h12a2 2 0 0 1 2 2v4" stroke={accent.primary} strokeWidth="2.5" />
          <rect x="10" y="18" width="44" height="34" rx="5" fill="#FFFFFF" stroke={accent.primary} strokeWidth="2.5" />
          <path d="M32 27v16M24 35h16" stroke="#0D9488" strokeWidth="3.5" strokeLinecap="round" />
        </svg>
      ) : isCapsule ? (
        <svg className={size === 'sm' ? 'w-10 h-10' : size === 'lg' ? 'w-28 h-28' : 'w-16 h-16'} viewBox="0 0 64 64" fill="none">
          <rect x="18" y="14" width="28" height="40" rx="5" fill="#FFFFFF" stroke={accent.primary} strokeWidth="2.5" />
          <rect x="21" y="9" width="22" height="7" rx="2" fill={accent.primary} />
          <rect x="18" y="25" width="28" height="16" fill={accent.secondary} />
          <g transform="rotate(-30 32 33)">
            <rect x="23" y="29" width="18" height="8" rx="4" fill="#FFFFFF" stroke={accent.primary} strokeWidth="1.8" />
            <path d="M32 29v8" stroke={accent.primary} strokeWidth="1.8" />
          </g>
        </svg>
      ) : (
        <svg className={size === 'sm' ? 'w-10 h-10' : size === 'lg' ? 'w-28 h-28' : 'w-16 h-16'} viewBox="0 0 64 64" fill="none">
          <rect x="15" y="12" width="34" height="40" rx="4" fill="#FFFFFF" stroke={accent.primary} strokeWidth="2.5" />
          <circle cx="25" cy="24" r="4" fill={accent.secondary} stroke={accent.primary} strokeWidth="1.5" />
          <circle cx="39" cy="24" r="4" fill={accent.secondary} stroke={accent.primary} strokeWidth="1.5" />
          <circle cx="25" cy="38" r="4" fill={accent.secondary} stroke={accent.primary} strokeWidth="1.5" />
          <circle cx="39" cy="38" r="4" fill={accent.secondary} stroke={accent.primary} strokeWidth="1.5" />
        </svg>
      )}

      {size !== 'sm' && (
        <span className="absolute bottom-2 right-2.5 text-[10px] font-mono uppercase tracking-wider px-1.5 py-0.5 rounded bg-white/90 text-navy-600 border border-navy-200">
          {product.dosageForm || product.category}
        </span>
      )}
    </div>
  );
}
