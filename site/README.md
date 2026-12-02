# Homephone site

The build tutorial and build log, published at <https://abutlabs.github.io/homephone/> by `.github/workflows/pages.yml` on every push to `main` that touches `site/`.

```sh
cd site
nvm use            # Node 24, from .nvmrc (Astro 7 needs 22.23+)
npm install
npm run dev        # http://localhost:4321/homephone/
```

- Tutorial pages: `src/content/docs/build/`
- Build log posts: `src/content/docs/blog/` (frontmatter: `title`, `date`, `authors: abutlabs`, `tags`, optional `cover`)
- Photos: `src/assets/photos/`. Strip location data before adding: phone cameras store GPS in the EXIF.
