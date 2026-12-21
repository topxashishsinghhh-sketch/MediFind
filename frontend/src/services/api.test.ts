import { describe, it, expect, beforeEach, afterEach, vi } from 'vitest'
import { api, authApi, productApi, cartApi, orderApi, prescriptionApi } from './api'
import type { Product } from './api'

function okResponse(body: unknown, status = 200) {
  return Promise.resolve(new Response(JSON.stringify(body), { status, headers: { 'Content-Type': 'application/json' } }))
}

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
  },
]

beforeEach(() => {
  window.localStorage.clear()
  vi.restoreAllMocks()
})

afterEach(() => {
  window.localStorage.clear()
  vi.restoreAllMocks()
})

describe('api request layer', () => {
  it('GET includes Authorization header when access token present', async () => {
    const fetchMock = vi.fn(() => okResponse({ data: products }))
    vi.spyOn(globalThis, 'fetch').mockImplementation(fetchMock as any)
    window.localStorage.setItem('access_token', 'tok-123')

    await api.get<Product[]>('/products')

    expect(fetchMock).toHaveBeenCalledTimes(1)
    const [url, init] = fetchMock.mock.calls[0]
    expect(url).toContain('/api/products')
    expect(init?.headers).toMatchObject({ Authorization: 'Bearer tok-123' })
  })

  it('POST sends JSON body and no auth header when no token', async () => {
    const fetchMock = vi.fn(() => okResponse({ data: { id: 1 } }))
    vi.spyOn(globalThis, 'fetch').mockImplementation(fetchMock as any)

    await api.post('/orders', { customerId: 1, items: [] })

    const [, init] = fetchMock.mock.calls[0]
    expect(init?.method).toBe('POST')
    expect(init?.body).toBe(JSON.stringify({ customerId: 1, items: [] }))
    expect(init?.headers).not.toHaveProperty('Authorization')
  })

  it('returns data on successful response', async () => {
    const fetchMock = vi.fn(() => okResponse(products))
    vi.spyOn(globalThis, 'fetch').mockImplementation(fetchMock as any)

    const res = await api.get<Product[]>('/products')
    expect(res.data).toEqual(products)
    expect(res.error).toBeUndefined()
  })

  it('returns error on non-ok response', async () => {
    const fetchMock = vi.fn(() => okResponse({ error: 'Not found' }, 404))
    vi.spyOn(globalThis, 'fetch').mockImplementation(fetchMock as any)

    const res = await api.get<Product[]>('/products/999')
    expect(res.data).toBeUndefined()
    expect(res.error).toBe('Not found')
  })

  it('handles network error gracefully', async () => {
    vi.spyOn(globalThis, 'fetch').mockRejectedValueOnce(new TypeError('Failed to fetch'))

    const res = await api.get<Product[]>('/products')
    expect(res.error).toContain('Failed to fetch')
  })
})

describe('auth token refresh on 401', () => {
  it('refreshes token and retries original request when 401', async () => {
    const calls: any[] = []
    const fetchMock = vi.fn((...args: any[]) => {
      calls.push(args)
      const url = args[0] as string
      if (url.endsWith('/products')) {
        if (calls.length === 1) {
          return Promise.resolve(new Response(JSON.stringify({ error: 'expired' }), { status: 401 }))
        }
        return okResponse(products)
      }
      if (url.endsWith('/auth/refresh')) {
        return okResponse({
          accessToken: 'new-access',
          refreshToken: 'new-refresh',
          user: { id: 1, email: 'a@b.c', role: 'customer', fullName: 'A', phone: '1', createdAt: 'x' },
        })
      }
      return okResponse({})
    })
    vi.spyOn(globalThis, 'fetch').mockImplementation(fetchMock as any)

    window.localStorage.setItem('access_token', 'old-access')
    window.localStorage.setItem('refresh_token', 'old-refresh')

    const res = await api.get<Product[]>('/products')
    expect(res.data).toEqual(products)
    // 1st: original (401), 2nd: refresh, 3rd: retry
    expect(calls.length).toBe(3)
    const retryCall = calls[2]
    expect(retryCall[1]?.headers).toMatchObject({ Authorization: 'Bearer new-access' })
  })

  it('does not retry when refresh fails and clears tokens', async () => {
    const fetchMock = vi.fn()
      .mockImplementationOnce(() =>
        Promise.resolve(new Response(JSON.stringify({ error: 'expired' }), { status: 401 }))
      )
      .mockRejectedValueOnce(new Error('refresh down'))
    vi.spyOn(globalThis, 'fetch').mockImplementation(fetchMock as any)

    window.localStorage.setItem('access_token', 'old-access')
    window.localStorage.setItem('refresh_token', 'old-refresh')

    const res = await api.get<Product[]>('/products')
    expect(res.error).toBeDefined()
    expect(window.localStorage.getItem('access_token')).toBeNull()
  })
})

describe('authApi', () => {
  it('login stores tokens and returns response', async () => {
    const fetchMock = vi.fn(() =>
      okResponse({
        accessToken: 'at',
        refreshToken: 'rt',
        user: { id: 1, email: 'a@b.c', role: 'customer', fullName: 'A', phone: '1', createdAt: 'x' },
      })
    )
    vi.spyOn(globalThis, 'fetch').mockImplementation(fetchMock as any)

    const res = await authApi.login({ email: 'a@b.c', password: 'pw' })
    expect(res.data?.accessToken).toBe('at')
    expect(window.localStorage.getItem('access_token')).toBe('at')
    expect(window.localStorage.getItem('refresh_token')).toBe('rt')
  })

  it('logout clears tokens', async () => {
    window.localStorage.setItem('access_token', 'at')
    window.localStorage.setItem('refresh_token', 'rt')
    vi.spyOn(globalThis, 'fetch').mockResolvedValueOnce(new Response('{}', { status: 200 }))

    await authApi.logout()
    expect(window.localStorage.getItem('access_token')).toBeNull()
    expect(window.localStorage.getItem('refresh_token')).toBeNull()
  })

  it('isAuthenticated reflects access token presence', () => {
    expect(authApi.isAuthenticated()).toBe(false)
    window.localStorage.setItem('access_token', 'at')
    expect(authApi.isAuthenticated()).toBe(true)
  })
})

describe('productApi', () => {
  it('list builds query string from params', async () => {
    const fetchMock = vi.fn(() => okResponse({ products }))
    vi.spyOn(globalThis, 'fetch').mockImplementation(fetchMock as any)

    await productApi.list({ category: 'medicine', search: 'para', prescriptionRequired: true })
    const [url] = fetchMock.mock.calls[0]
    expect(url).toContain('category=medicine')
    expect(url).toContain('search=para')
    expect(url).toContain('prescriptionRequired=true')
  })

  it('get calls /products/:id', async () => {
    const fetchMock = vi.fn(() => okResponse({ data: products[0] }))
    vi.spyOn(globalThis, 'fetch').mockImplementation(fetchMock as any)

    await productApi.get(1)
    const [url] = fetchMock.mock.calls[0]
    expect(url).toContain('/api/products/1')
  })

  it('search encodes query', async () => {
    const fetchMock = vi.fn(() => okResponse(products))
    vi.spyOn(globalThis, 'fetch').mockImplementation(fetchMock as any)

    await productApi.search('ibuprofen 400')
    const [url] = fetchMock.mock.calls[0]
    expect(url).toContain('/products/search?q=')
    expect(url).toContain(encodeURIComponent('ibuprofen 400'))
  })
})

describe('cartApi', () => {
  it('get/add/update/remove/clear hit correct endpoints', async () => {
    const fetchMock = vi.fn(() => okResponse({ items: [] }))
    vi.spyOn(globalThis, 'fetch').mockImplementation(fetchMock as any)

    await cartApi.get()
    await cartApi.add({ productId: 1, quantity: 2 })
    await cartApi.update(1, 5)
    await cartApi.remove(1)
    await cartApi.clear()

    const urls = fetchMock.mock.calls.map((c) => c[0] as string)
    expect(urls.some((u) => u.includes('/api/cart'))).toBe(true)
    expect(urls.some((u) => u.includes('/api/cart/items'))).toBe(true)
    expect(urls.some((u) => u.includes('/api/cart/items/1'))).toBe(true)
  })
})

describe('orderApi', () => {
  it('create/cancel hit correct endpoints', async () => {
    const fetchMock = vi.fn(() => okResponse({ id: 9, message: 'ok' }))
    vi.spyOn(globalThis, 'fetch').mockImplementation(fetchMock as any)

    await orderApi.create({ customerId: 1, items: [{ productId: 1, quantity: 1 }], deliveryAddress: 'addr' })
    await orderApi.cancel(9)

    const urls = fetchMock.mock.calls.map((c) => c[0] as string)
    expect(urls.some((u) => u.includes('/api/orders'))).toBe(true)
    expect(urls.some((u) => u.includes('/api/orders/9/cancel'))).toBe(true)
  })
})

describe('prescriptionApi', () => {
  it('upload sends FormData without JSON content-type', async () => {
    const fetchMock = vi.fn(() => okResponse({ id: 1 }))
    vi.spyOn(globalThis, 'fetch').mockImplementation(fetchMock as any)

    const file = new File(['x'], 'rx.pdf', { type: 'application/pdf' })
    await prescriptionApi.upload({ orderId: 3, file })

    const [, init] = fetchMock.mock.calls[0]
    expect(init?.method).toBe('POST')
    expect(init?.body).toBeInstanceOf(FormData)
    const form = init?.body as FormData
    expect(form.get('orderId')).toBe('3')
    expect(form.get('file')).toBe(file)
    expect(init?.headers).toMatchObject({})
  })
})
