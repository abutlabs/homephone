// @ts-check
import { defineConfig } from 'astro/config';
import starlight from '@astrojs/starlight';
import starlightBlog from 'starlight-blog';

// Served by GitHub Pages at https://abutlabs.github.io/homephone/
export default defineConfig({
  site: 'https://abutlabs.github.io',
  base: '/homephone',
  trailingSlash: 'always',
  integrations: [
    starlight({
      title: 'Homephone',
      description: 'Turn a 1970s rotary phone into a Polkadot housephone with a Raspberry Pi. Prove it on a breadboard, then solder it small.',
      logo: { src: './src/assets/logo.svg', replacesTitle: false },
      customCss: ['./src/styles/custom.css'],
      social: [{ icon: 'github', label: 'GitHub', href: 'https://github.com/abutlabs/homephone' }],
      editLink: { baseUrl: 'https://github.com/abutlabs/homephone/edit/main/site/' },
      lastUpdated: true,
      plugins: [
        starlightBlog({
          title: 'Build log',
          prefix: 'blog',
          navigation: 'header-start',
          authors: {
            abutlabs: { name: 'abutlabs', url: 'https://github.com/abutlabs' },
          },
        }),
      ],
      sidebar: [
        {
          label: 'Build a Homephone',
          items: [
            { label: 'How it works', slug: 'build/how-it-works' },
            { label: 'The finished phone', slug: 'build/final' },
            {
              label: 'Stage 1: Pi breadboard',
              items: [
                { label: '1. Parts', slug: 'build/parts' },
                { label: '2. Set up the Pi', slug: 'build/pi-setup' },
                { label: '3. Power', slug: 'build/power' },
                { label: '4. The AG1171', slug: 'build/ag1171' },
                { label: '5. Pi control and the phone', slug: 'build/control-and-phone' },
                { label: '6. Audio', slug: 'build/audio' },
                { label: '7. Protection', slug: 'build/protection' },
                { label: '8. Software', slug: 'build/software' },
              ],
            },
            {
              label: 'Stage 2: ESP32 breadboard',
              items: [
                { label: '9. Move to the ESP32', slug: 'build/esp32-breadboard' },
              ],
            },
            {
              label: 'Stage 3: ESP32 soldered',
              items: [
                { label: '10. Solder the ESP32 board', slug: 'build/esp32-solder' },
                { label: '11. Into the box', slug: 'build/box' },
              ],
            },
            {
              label: 'Older plan: Pi Zero',
              collapsed: true,
              items: [
                { label: 'Pi Zero board', slug: 'build/solder' },
              ],
            },
          ],
        },
        { label: 'Troubleshooting', slug: 'troubleshooting' },
        { label: 'Glossary', slug: 'glossary' },
        {
          label: 'Design notes',
          items: [
            { label: 'Hardware design', link: 'https://github.com/abutlabs/homephone/blob/main/docs/hardware.md', attrs: { target: '_blank' } },
            { label: 'Polkadot design', link: 'https://github.com/abutlabs/homephone/blob/main/docs/polkadot.md', attrs: { target: '_blank' } },
            { label: 'Roadmap', link: 'https://github.com/abutlabs/homephone/blob/main/ROADMAP.md', attrs: { target: '_blank' } },
          ],
        },
      ],
    }),
  ],
});
