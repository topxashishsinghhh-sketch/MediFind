import { describe, it, expect, beforeEach, afterEach, vi } from 'vitest'
import { render, screen, fireEvent, waitFor, act } from '@testing-library/react'
import { MemoryRouter } from 'react-router-dom'
import Home from './Home'
import { CartProvider, useCart } from '../context/CartContext'
import type { Product } from '../services/api'

const products: Product[] = [
  {
    id: 1,
    name: 'Paracetamol 500mg',
    brand: 'MediBrand',
    category: 'medicine',
    manufacturer: 'MediCo',
    strength: '500mg',
    dosageForm: 'tablet',
    prescriptionRequired: false,
    description: 'Pain reliever',
    imageUrl: '/img.png',
    isArchived: false,
    createdAt: '2026-01-01T00:00:00Z',
    availableStock: 10,
    minPrice: 4.99,
  },
  {
    id: 2,
    name: 'Amoxicillin 500mg',
    brand: 'MediBrand',
    category: 'medicine',
    manufacturer: 'MediCo',
    strength: '500mg',
    dosageForm: 'capsule',
    prescriptionRequired: true,
    description: 'Antibiotic',
    imageUrl: '/img.png',
    isArchived: false,
    createdAt: '2026-01-01T00:00:00Z',
    availableStock: 5,
    minPrice: 8.5,
  },
  {
    id: 3,
    name: 'BP Monitor',
    brand: 'HealthCo',
    category: 'healthcare',
    manufacturer: 'HealthCo',
    strength: 'N/A',
    dosageForm: 'device',
    prescriptionRequired: false,
    description: 'Blood pressure monitor',
    imageUrl: '/img.png',
    isArchived: false,
    createdAt: '2026-01-01T00:00:00Z',
    availableStock: 0,
    minPrice: 25.0,
  },
] as Product[]

function renderHome() {
  vi.spyOn(globalThis, 'fetch').mockImplementation((url: any) => {
    if (String(url).includes('/products')) {
      return Promise.resolve(new Response(JSON.stringify({ products }), { status: 200 }))
    }
    return Promise.resolve(new Response('{}', { status: 404 }))
  }) as any

  function CartCountDisplay() {
    const { itemCount } = useCart()
    return <span data-testid="cart-count">{itemCount}</span>
  }

  return render(
    <MemoryRouter>
      <CartProvider>
        <div>
          <Home />
          <CartCountDisplay />
        </div>
      </CartProvider>
    </MemoryRouter>
  )
}

beforeEach(() => {
  window.localStorage.clear()
  vi.restoreAllMocks()
})

afterEach(() => {
  window.localStorage.clear()
  vi.restoreAllMocks()
})

describe('Home page', () => {
  it('renders product names once loaded', async () => {
    renderHome()
    await waitFor(() => expect(screen.getByText('Paracetamol 500mg')).toBeInTheDocument())
    expect(screen.getByText('Amoxicillin 500mg')).toBeInTheDocument()
    expect(screen.getByText('BP Monitor')).toBeInTheDocument()
  })

  it('shows loading state before products resolve', () => {
    renderHome()
    // loading skeletons render immediately while fetch is pending
    expect(screen.getByText('In-Stock Pharmacy Catalogue')).toBeInTheDocument()
  })

  it('adds a product to cart when Add to Cart is clicked', async () => {
    renderHome()
    await waitFor(() => expect(screen.getByText('Paracetamol 500mg')).toBeInTheDocument())

    const addButtons = screen.getAllByRole('button', { name: 'Add to Cart' })
    expect(addButtons.length).toBeGreaterThan(0)

    act(() => {
      fireEvent.click(addButtons[0])
    })

    // Button flips to 'Added'
    expect(screen.getByRole('button', { name: 'Added' })).toBeInTheDocument()
    // Cart count increments
    expect(screen.getByTestId('cart-count')).toHaveTextContent('1')
  })

  it('category tabs filter products', async () => {
    renderHome()
    await waitFor(() => expect(screen.getByText('Paracetamol 500mg')).toBeInTheDocument())

    // Start: all 3 products rendered (2 medicine + 1 healthcare, all within first 8)
    expect(screen.getByText('BP Monitor')).toBeInTheDocument()

    // Click 'Medicines' tab -> filters out healthcare
    act(() => {
      fireEvent.click(screen.getByRole('button', { name: 'Medicines' }))
    })
    expect(screen.getByText('Paracetamol 500mg')).toBeInTheDocument()
    expect(screen.getByText('Amoxicillin 500mg')).toBeInTheDocument()
    expect(screen.queryByText('BP Monitor')).not.toBeInTheDocument()
  })

  it('category tabs show all products when All selected', async () => {
    renderHome()
    await waitFor(() => expect(screen.getByText('Paracetamol 500mg')).toBeInTheDocument())

    act(() => {
      fireEvent.click(screen.getByRole('button', { name: 'Medicines' }))
    })
    expect(screen.queryByText('BP Monitor')).not.toBeInTheDocument()

    act(() => {
      fireEvent.click(screen.getByRole('button', { name: 'All' }))
    })
    expect(screen.getByText('BP Monitor')).toBeInTheDocument()
  })
})
