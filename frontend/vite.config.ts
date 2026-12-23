import react from '@vitejs/plugin-react'
import tailwindcss from '@tailwindcss/vite'
import { defineConfig } from 'vite'
import path from 'path'

// GitHub Pages deployment: set base to repository name when deploying to GitHub Pages
// e.g., base: '/MediFind/' for https://username.github.io/MediFind/
const base = process.env.GITHUB_PAGES ? `/${process.env.GITHUB_REPOSITORY?.split('/')[1]}/` : '/'

export default defineConfig({
  base,
  plugins: [react(), tailwindcss()],
  resolve: {
    alias: {
      '@': path.resolve(import.meta.dirname, './src'),
    },
  },
  server: {
    proxy: {
      '/api': {
        target: 'http://localhost:8080',
        changeOrigin: true,
      },
    },
  },
})
