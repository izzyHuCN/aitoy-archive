"""Serve only the offline control page on loopback; no robot proxy or commands."""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import argparse
import os
import subprocess
import webbrowser

PAGE = Path(__file__).resolve().parent.parent / 'docs' / 'console.html'

class ConsoleHandler(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path.split('?', 1)[0] not in ('/', '/console.html', '/web_bluetooth.html'):
            self.send_error(404)
            return
        data = PAGE.read_bytes()
        self.send_response(200)
        self.send_header('Content-Type', 'text/html; charset=utf-8')
        self.send_header('Content-Length', str(len(data)))
        self.send_header('Cache-Control', 'no-store')
        self.send_header('X-Content-Type-Options', 'nosniff')
        self.end_headers()
        self.wfile.write(data)

def open_browser(url):
    # Prefer a browser that implements Web Bluetooth / Web Serial on Windows.
    candidates = [
        Path(os.environ.get('PROGRAMFILES(X86)', 'C:/Program Files (x86)')) / 'Microsoft/Edge/Application/msedge.exe',
        Path(os.environ.get('PROGRAMFILES', 'C:/Program Files')) / 'Microsoft/Edge/Application/msedge.exe',
        Path(os.environ.get('PROGRAMFILES', 'C:/Program Files')) / 'Google/Chrome/Application/chrome.exe',
        Path(os.environ.get('LOCALAPPDATA', '')) / 'Google/Chrome/Application/chrome.exe',
    ]
    for browser in candidates:
        if browser.is_file():
            subprocess.Popen([str(browser), url])
            return
    webbrowser.open(url)

if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--no-browser', action='store_true')
    parser.add_argument('--port', type=int, default=8765)
    args = parser.parse_args()
    try:
        server = ThreadingHTTPServer(('127.0.0.1', args.port), ConsoleHandler)
    except OSError:
        # Use a free port, never reuse an unknown service already on 8765.
        server = ThreadingHTTPServer(('127.0.0.1', 0), ConsoleHandler)
    url = f'http://127.0.0.1:{server.server_port}/console.html'
    print(f'ToyDog console: {url}', flush=True)
    print('Keep this window open. Ctrl+C stops the local web server.', flush=True)
    if not args.no_browser:
        open_browser(url)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()
