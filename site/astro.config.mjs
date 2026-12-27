import sitemap from '@astrojs/sitemap';
import tailwindcss from '@tailwindcss/vite';
import { defineConfig } from 'astro/config';

export default defineConfig({
  site: 'https://thomashbrnrd.github.io',
  base: '/mako',
  build: { format: 'file' }, // install.html: Mako and the notes of its versions link to these addresses
  integrations: [
    sitemap({
      filter: page => !/\/(game|menu)$/.test(page),
      serialize: item => ({ ...item, url: item.url.replace(/[^/]$/, '$&.html') }),
    }),
  ],
  vite: {
    plugins: [tailwindcss()],
    server: { fs: { allow: ['..'] } }, // the texts, figures and pictures are in ../docs, the menu in ../launcher
  },
});
