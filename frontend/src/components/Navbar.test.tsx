import { describe, it, expect, beforeEach, afterEach, vi } from 'vitest'
import { render, screen, fireEvent, waitFor, act } from '@testing-library/react'
import { MemoryRouter } from 'react-router-dom'
import Navbar from './Navbar'
import { CartProvider, useCart } from '../context/CartContext'
import { AuthProvider } from '../context/AuthContext'
import type { Product } from '../services/api'

const testProduct: Product = {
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
}

function renderNav(opts: { token: string | null; userRole: 'customer' | 'employee' | 'admin' | null } = { token: null, userRole: null }) {
  window.localStorage.clear()
  window.localStorage.removeItem('medifind-cart')
  if (opts.token) {
    window.localStorage.setItem('token', opts.token)
    const authUser = { id: 1, email: 'a@b.c', role: opts.userRole, fullName: 'Test User', phone: '1', createdAt: 'x' }
    vi.spyOn(globalThis, 'fetch').mockImplementation((url: any) => {
      if (String(url).includes('/auth/me')) {
        return Promise.resolve(new Response(JSON.stringify({ user: authUser }), { status: 200 }))
      }
      return Promise.resolve(new Response('{}', { status: 404 }))
    }) as any
  } else {
    vi.spyOn(globalThis, 'fetch').mockResolvedValue(new Response('{}', { status: 404 }))
  }

  return render(
    <MemoryRouter>
      <CartProvider>
        <AuthProvider>
          <Navbar />
        </AuthProvider>
      </CartProvider>
    </MemoryRouter>
  )
}

function renderNavWithCart(opts: { token: string | null; userRole: 'customer' | 'employee' | 'admin' | null } = { token: null, userRole: null }) {
  window.localStorage.clear()
  window.localStorage.removeItem('medifind-cart')
  let authUser: any = null
  if (opts.token) {
    window.localStorage.setItem('token', opts.token)
    authUser = { id: 1, email: 'a@b.c', role: opts.userRole, fullName: 'Test User', phone: '1', createdAt: 'x' }
    vi.spyOn(globalThis, 'fetch').mockImplementation((url: any) => {
      if (String(url).includes('/auth/me')) {
        return Promise.resolve(new Response(JSON.stringify({ user: authUser }), { status: 200 }))
      }
      return Promise.resolve(new Response('{}', { status: 404 }))
    }) as any
  } else {
    vi.spyOn(globalThis, 'fetch').mockResolvedValue(new Response('{}', { status: 404 }))
  }

  function AddButton() {
    const { addItem } = useCart()
    return <button onClick={() => addItem(testProduct, 1)} data-testid="add-to-cart">Add to cart</button>
  }

  function CartCountDisplay() {
    const { itemCount } = useCart()
    return <span data-testid="cart-count">{itemCount}</span>
  }

  return render(
    <MemoryRouter>
      <CartProvider>
        <AuthProvider>
          <div>
            <Navbar />
            <AddButton />
            <CartCountDisplay />
          </div>
        </AuthProvider>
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

describe('Navbar', () => {
  it('renders the MediFind brand', () => {
    renderNav()
    expect(screen.getByText('MediFind')).toBeInTheDocument()
  })

  it('shows Sign in and Register links when not authenticated', () => {
    renderNav({ token: null, userRole: null })
    expect(screen.getByText('Sign in')).toBeInTheDocument()
    expect(screen.getByText('Register')).toBeInTheDocument()
  })

  it('hides authenticated-only links when not authenticated', () => {
    renderNav({ token: null, userRole: null })
    expect(screen.queryByText('My Orders')).not.toBeInTheDocument()
    expect(screen.queryByText('Prescriptions')).not.toBeInTheDocument()
    expect(screen.queryByText('Operations')).not.toBeInTheDocument()
    expect(screen.queryByText('Sign out')).not.toBeInTheDocument()
  })

  it('shows My Orders and Prescriptions when authenticated as customer', async () => {
    renderNav({ token: 'tok-1', userRole: 'customer' })
    await waitFor(() => expect(screen.getByText('Sign out')).toBeInTheDocument())
    expect(screen.getAllByText('My Orders')).toHaveLength(2)
    expect(screen.getAllByText('Prescriptions')).toHaveLength(1)
    expect(screen.queryByText('Sign in')).not.toBeInTheDocument()
    expect(screen.queryByText('Register')).not.toBeInTheDocument()
  })

  it.each(['employee', 'admin'] as const)('shows Operations link for %s', async (role) => {
    renderNav({ token: 'tok', userRole: role })
    await waitFor(() => expect(screen.getByText('Sign out')).toBeInTheDocument())
    expect(screen.getAllByText('Operations')).toHaveLength(2)
  })

  it('displays cart count starting at 0 and updates when an item is added', () => {
    renderNavWithCart({ token: null, userRole: null })
    expect(screen.getByTestId('cart-count')).toHaveTextContent('0')
    act(() => {
      fireEvent.click(screen.getByTestId('add-to-cart'))
    })
    expect(screen.getByTestId('cart-count')).toHaveTextContent('1')
  })

  it('search input exists and submits without crashing', () => {
    renderNav({ token: null, userRole: null })
    const input = screen.getByPlaceholderText('Search medicines, generics, devices...')
    expect(input).toBeInTheDocument()
    fireEvent.change(input, { target: { value: 'paracetamol' } })
    expect(() => fireEvent.submit(input.form!)).not.toThrow()
  })
})
