import { defineCollection } from 'astro:content';

// The notes of the versions published on GitHub, read when the site is built
const releases = defineCollection({
  loader: {
    name: 'github-releases',
    async load({ store, renderMarkdown }) {
      const token = process.env.GITHUB_TOKEN;
      const response = await fetch('https://api.github.com/repos/thomashbrnrd/mako/releases?per_page=100', {
        headers: token ? { authorization: `Bearer ${token}` } : {},
      });
      if (!response.ok) throw new Error(`GitHub releases: ${response.status}`);
      store.clear();
      for (const { name, published_at, body, draft } of await response.json()) {
        if (draft) continue;
        const notes = body.split('**[How to install')[0].replace(/^## /gm, '### ');
        store.set({ id: name, data: { date: published_at }, rendered: await renderMarkdown(notes) });
      }
    },
  },
});

export const collections = { releases };
