import { defineConfig } from 'vite';
import react from '@vitejs/plugin-react';

// Vite configuration for Unified Engineering Workbench
export default defineConfig({
  plugins: [react()],
  server: {
    port: 5173,
    proxy: {
      // Proxy API calls during development to the local C++ backend on port 8080
      '/api': {
        target: 'http://127.0.0.1:8080',
        changeOrigin: true,
      },
    },
  },
});
