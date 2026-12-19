# Public site maintenance

Work on gh-pages. The source repository owns the help files and man pages.
Keep the existing export process. Run prepare.py only on a disposable copy
before the Jekyll build, since it wraps standalone exports in place there.
The build uses /cups as the project prefix. To preview the PR artifact,
extract it into a directory named cups, run `python3 -m http.server` in its
parent, then visit http://localhost:8000/cups/.

The Pages site must use GitHub Actions as its publishing source for the
preparation step to run. PRs upload a preview artifact and cannot deploy.
Only a push to the upstream gh-pages branch can publish.

When 3.0 becomes stable, update the version navigation, series labels,
and docs/latest and docs/stable redirects. Keep old deep links intact.
For visual updates compare the tokens in css/cups.css with OpenPrinting,
then check both schemes, keyboard focus, zoom, print and contrast.
Playwright is only a CI test dependency. The site has no runtime package dependencies.
