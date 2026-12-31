// SPDX-License-Identifier: GPL-3.0-only
import { defineConfig } from 'astro/config';
import starlight from '@astrojs/starlight';

export default defineConfig({
  site: 'https://tugboat-synth.github.io',
  base: '/tugboat-fm1/manual',
  outDir: '../../build/manual',
  trailingSlash: 'always',
  integrations: [
    starlight({
      title: 'Tugboat manual',
      description: 'How to use Tugboat, the open source firmware for the M-VAVE FM-1.',
      logo: { dark: '../../assets/brand/mark.svg', light: './src/assets/mark-light.svg' },
      favicon: '/icon.svg',
      customCss: ['./src/styles/manual.css'],
      social: [{ icon: 'github', label: 'GitHub', href: 'https://github.com/tugboat-synth/tugboat-fm1' }],
      sidebar: [
        { label: 'Start here', items: ['install', 'first-steps', 'controls'] },
        { label: 'Play', items: ['sounds', 'shape', 'effects', 'chords-and-arp', 'looper', 'layers'] },
        { label: 'Connect', items: ['computer', 'bluetooth', 'keyboards'] },
        { label: 'Editor', items: ['editor', 'sets', 'songs', 'simulator'] },
        { label: 'Look it up', items: ['menus', 'synths', 'effect-list', 'sound-list', 'midi'] },
        { label: 'Help', items: ['problems', 'going-back', 'whats-new'] },
      ],
    }),
  ],
});
