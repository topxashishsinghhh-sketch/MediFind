import { describe, it, expect, beforeEach, afterEach } from 'vitest'
import { render, screen, fireEvent } from '@testing-library/react'
import { CartProvider, useCart } from './CartContext'
import type { Product } from '../services/api'

const product: Product = {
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

function TestComponent() {
  const { items, addItem, updateQuantity, removeItem, clear, itemCount } = useCart()
  return (
    <div>
      <span data-testid="item-count">{itemCount}</span>
      <button onClick={() => addItem(product, 1)} data-testid="add">Add</button>
      <button onClick={() => updateQuantity(1, 3)} data-testid="update">Update to 3</button>
      <button onClick={() => removeItem(1)} data-testid="remove">Remove</button>
      <button onClick={clear} data-testid="clear">Clear</button>
      <ul>
        {items.map((i) => (
          <li key={i.productId} data-testid={`item-${i.productId}`}>
            {i.quantity}
          </li>
        ))}
      </ul>
    </div>
  )
}

function renderWithCart() {
  return render(<CartProvider><TestComponent /></CartProvider>)
}

beforeEach(() => {
  window.localStorage.clear()
})

afterEach(() => {
  window.localStorage.clear()
})

describe('CartContext', () => {
  it('starts with an empty cart and itemCount of 0', () => {
    renderWithCart()
    expect(screen.getByTestId('item-count')).toHaveTextContent('0')
  })

  it('adds a product and increments itemCount', () => {
    renderWithCart()
    fireEvent.click(screen.getByTestId('add'))
    expect(screen.getByTestId('item-count')).toHaveTextContent('1')
    expect(screen.getByTestId('item-1')).toHaveTextContent('1')
  })

  it('increments quantity when adding the same product again', () => {
    renderWithCart()
    fireEvent.click(screen.getByTestId('add'))
    fireEvent.click(screen.getByTestId('add'))
    expect(screen.getByTestId('item-count')).toHaveTextContent('2')
    expect(screen.getByTestId('item-1')).toHaveTextContent('2')
  })

  it('updates quantity and reflects in itemCount', () => {
    renderWithCart()
    fireEvent.click(screen.getByTestId('add'))
    fireEvent.click(screen.getByTestId('update'))
    expect(screen.getByTestId('item-count')).toHaveTextContent('3')
    expect(screen.getByTestId('item-1')).toHaveTextContent('3')
  })

  it('removes item when quantity set to 0 or below', () => {
    renderWithCart()
    fireEvent.click(screen.getByTestId('add'))
    fireEvent.click(screen.getByTestId('update'))
    fireEvent.click(screen.getByTestId('remove'))
    expect(screen.queryByTestId('item-1')).toBeNull()
    expect(screen.getByTestId('item-count')).toHaveTextContent('0')
  })

  it('clears all items', () => {
    renderWithCart()
    fireEvent.click(screen.getByTestId('add'))
    fireEvent.click(screen.getByTestId('add'))
    fireEvent.click(screen.getByTestId('clear'))
    expect(screen.queryByTestId('item-1')).toBeNull()
    expect(screen.getByTestId('item-count')).toHaveTextContent('0')
  })

  it('persists cart to localStorage on change', () => {
    renderWithCart()
    fireEvent.click(screen.getByTestId('add'))
    expect(window.localStorage.getItem('medifind-cart')).toBe(
      JSON.stringify([{ productId: 1, quantity: 1 }])
    )
  })

  it('hydrates cart from localStorage on mount', () => {
    window.localStorage.setItem('medifind-cart', JSON.stringify([{ productId: 5, quantity: 2 }]))
    renderWithCart()
    expect(screen.getByTestId('item-count')).toHaveTextContent('2')
    expect(screen.getByTestId('item-5')).toHaveTextContent('2')
  })

  it('ignores malformed localStorage cart and starts empty', () => {
    window.localStorage.setItem('medifind-cart', 'not-json')
    renderWithCart()
    expect(screen.getByTestId('item-count')).toHaveTextContent('0')
  })
})
