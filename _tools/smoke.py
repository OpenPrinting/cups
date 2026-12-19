"""Check the built Pages artifact served under /cups, including nested URLs."""

from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from tempfile import TemporaryDirectory
from threading import Thread

from playwright.sync_api import sync_playwright


def check(page, base):
    page.set_default_timeout(5000)
    for width, scheme in [(320, 'light'), (390, 'dark'), (1050, 'light'), (1440, 'dark')]:
        page.set_viewport_size({'width': width, 'height': 850})
        page.emulate_media(color_scheme=scheme)
        for path in ('', 'documentation.html', 'downloads.html', 'projects.html',
                     'contributing.html', 'security.html', 'cups3.html',
                     'doc/admin.html', 'cups-local/lp.html'):
            response = page.goto(base + path)
            assert response.ok, path
            if width in (390, 1440) and path in ("", "doc/admin.html", "downloads.html"):
                name = Path(path).stem or "overview"
                page.screenshot(path=f"screenshots/{name}-{width}.png")
            assert page.locator('main h1').count() == 1, path
            assert page.evaluate('document.documentElement.scrollWidth <= innerWidth'), (width, path)
        if width < 1000:
            page.click('#menu')
            assert page.is_visible('#links')
            page.keyboard.press('Escape')
            assert not page.is_visible('#links')
        page.keyboard.press('Control+k')
        page.fill('#query', 'lpstat')
        page.wait_for_selector('#results a')
        page.screenshot(path=f"screenshots/search-{width}.png")
        page.keyboard.press('ArrowDown')
        assert page.evaluate('document.activeElement.closest("#results") !== null')
        page.keyboard.press('Escape')
        assert not page.is_visible('dialog')
        page.goto(base + 'doc/admin.html')
        assert page.locator('#toc a').count()
        page.emulate_media(media='print')
        assert not page.is_visible('header')
        page.emulate_media(media='screen')


with TemporaryDirectory() as directory, sync_playwright() as playwright:
    Path(directory, 'cups').symlink_to(Path('_site').resolve(), target_is_directory=True)
    handler = partial(SimpleHTTPRequestHandler, directory=directory)
    with ThreadingHTTPServer(('127.0.0.1', 0), handler) as server:
        Thread(target=server.serve_forever, daemon=True).start()
        browser = playwright.chromium.launch()
        check(browser.new_page(), f'http://127.0.0.1:{server.server_port}/cups/')
        browser.close()
        server.shutdown()
