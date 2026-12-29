---
name: release
description: Publish Tugboat - the website to GitHub Pages and/or a versioned GitHub release with the firmware package. Use when asked to publish, deploy, release, or update the live site.
---

# Publish

Everything here is public: confirm with the user what is being published (site only, or a release vYY.N) before pushing.

## First: the user tests it in the app

Before asking to publish, put the new editor on the user's Mac and let them try it:

```sh
./build.sh --release 26.1-betaN && tools/site.sh 26.1-betaN && tools/app.sh 26.1-betaN --install
```

It installs `/Applications/Tugboat Editor.app` (`app/`, Tauri): the website's pages with the new firmware package in
the Install tab. Publish only after their go-ahead.

## The website only

```sh
./build.sh && tools/site.sh && tools/publish_pages.sh
```

`publish_pages.sh` replaces the `gh-pages` branch of `origin` with `build/site` and prints the URL
(https://tugboat-synth.github.io/tugboat-fm1/). Pages must be enabled once:
`gh api -X POST repos/tugboat-synth/tugboat-fm1/pages -f 'source[branch]=gh-pages' -f 'source[path]=/'`
(already enabled: `gh api repos/tugboat-synth/tugboat-fm1/pages`).

## A beta vYY.N-betaM

Betas go out until the firmware is stable, then the full release. M goes up by one each time (`git tag`).

```sh
./build.sh --release 26.1-beta1           # -> build/tugboat-26.1-beta1.fwsc
git tag v26.1-beta1 && git push origin main v26.1-beta1
tools/site.sh 26.1-beta1 && COPYFILE_DISABLE=1 tar -czf build/site.tar.gz -C build/site .
gh release create v26.1-beta1 build/tugboat-26.1-beta1.fwsc build/site.tar.gz --draft --prerelease --title "Tugboat 26.1 beta 1" --notes-file NOTES
gh workflow run app.yml -f version=26.1-beta1        # the desktop app for macOS, Windows, Linux into the draft (gh run watch)
gh release delete-asset v26.1-beta1 site.tar.gz -y && gh release edit v26.1-beta1 --draft=false
tools/publish_pages.sh                               # last: the site links to the release's files. The Install tab warns: alpha, own risk
```

## A release vYY.N

1. `FELUCCA_VERSION` in `firmware/src/ui.c` reads `"TUGBOAT YY.N"`; `CHANGELOG.md` has a `## YY.N: ...` section at the
   top, plain language, user-facing changes first.
2. `/build` and `/test` pass.
3. Commit, then `git tag vYY.N && git push origin main vYY.N`.
4. Package: `cp build/tugboat.fwsc build/tugboat-YY.N.fwsc`.
5. Notes: the `## YY.N` section of CHANGELOG.md (without its heading) into a temp file, plus the install link.
   `gh release create vYY.N build/tugboat-YY.N.fwsc --title "Tugboat YY.N" --notes-file NOTES`.
6. Publish the website (above) so the installer serves the new package.
7. Report the release URL and the site URL.
