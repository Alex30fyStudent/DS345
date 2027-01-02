#!/usr/bin/env python3
"""Runs app/DS345-Mapper.html in headless Chrome or Edge with a fake controller.
Usage: python tests/test_app.py [folder for screenshots]"""
import base64, concurrent.futures, json, os, pathlib, shutil, socket, struct, subprocess, sys, tempfile, time, urllib.request

root = pathlib.Path(__file__).resolve().parent.parent
browser = os.environ.get('BROWSER') or next((p for p in (
    r'C:\Program Files\Google\Chrome\Application\chrome.exe',
    r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe',
    shutil.which('google-chrome'), shutil.which('chromium')) if p and os.path.exists(p)), None)
if not browser:
    sys.exit('no Chrome or Edge found; set BROWSER')
page = (root / 'app/DS345-Mapper.html').read_text(encoding='utf-8')
vectors = json.loads((root / 'tests/vectors.json').read_text())
fake = '''<script>
const HID = new EventTarget(); HID.sent = [];
HID.pad = {productId: 0x0CE6, vendorId: 0x054C, opened: false, async open() { this.opened = true; }, async close() { this.opened = false; },
  async sendReport(id, d) { HID.sent.push([id, [...d]]); }};
HID.requestDevice = async () => [HID.pad]; HID.getDevices = async () => [];
Object.defineProperty(navigator, "hid", {value: HID});
localStorage.clear();
</script>'''
html = page.replace('<head>', '<head>' + fake, 1).replace('</body>', f'''<script>const VEC = {json.dumps(vectors)};
{(root / 'tests/test_app.js').read_text(encoding='utf-8')}</script></body>''', 1)

class Page:
    """One browser with one page, driven over the DevTools socket."""
    def __init__(self, folder, url, size):
        self.proc = subprocess.Popen([browser, '--headless=new', '--no-first-run', '--disable-gpu', f'--user-data-dir={folder}',
                                      f'--window-size={size}', '--remote-debugging-port=0', url],
                                     stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        end, tab = time.time() + 30, None
        while not tab:
            if time.time() > end:
                raise TimeoutError('the browser did not start')
            time.sleep(.2)
            try:
                port = int((folder / 'DevToolsActivePort').read_text().split()[0])
                with urllib.request.urlopen(f'http://127.0.0.1:{port}/json', timeout=5) as r:
                    tab = next((t for t in json.load(r) if t['type'] == 'page' and t['url'].startswith('file')), None)
            except (OSError, ValueError, IndexError):
                pass
        self.s = socket.create_connection(('127.0.0.1', port), timeout=45)
        path = tab['webSocketDebuggerUrl'].split(str(port), 1)[1]
        self.s.sendall(f'GET {path} HTTP/1.1\r\nHost: 127.0.0.1:{port}\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n'
                       'Sec-WebSocket-Key: AAAAAAAAAAAAAAAAAAAAAA==\r\nSec-WebSocket-Version: 13\r\n\r\n'.encode())
        self.f = self.s.makefile('rb')
        while self.f.readline().strip():
            pass

    def call(self, method, **params):
        b = json.dumps({'id': 1, 'method': method, 'params': params}).encode()
        self.s.sendall(b'\x81\xfe' + struct.pack('>H', len(b)) + bytes(4) + b)      # mask of zeros
        while True:
            data, fin = b'', 0
            while not fin:
                h = self.f.read(2)
                fin, n = h[0] & 0x80, h[1]
                if n > 125:
                    n = int.from_bytes(self.f.read(2 if n == 126 else 8), 'big')
                data += self.f.read(n)
            m = json.loads(data)
            if m.get('id') == 1:
                return m['result']

    def result(self):
        end = time.time() + 50
        while time.time() < end:
            r = self.call('Runtime.evaluate', expression='document.getElementById("result")?.textContent')['result'].get('value')
            if r:
                return r
            time.sleep(.3)
        return 'no result from the page'

    def close(self):
        try:
            self.call('Browser.close')
        except Exception:
            pass
        try:
            self.proc.wait(10)
        except subprocess.TimeoutExpired:
            self.proc.kill()

with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as d:
    d = pathlib.Path(d)
    f = d / 'page.html'
    f.write_text(html, encoding='utf-8')
    jobs = [('all', '900,1000')]
    if len(sys.argv) > 1:
        jobs += [('setup', '900,1000'), ('test', '900,1000'), ('test-phone', '420,900')]

    def work(job):
        name, size = job
        p = Page(d / name, f.as_uri() + ('' if name == 'all' else '#' + name.split('-')[0]), size)
        try:
            text = p.result()
            if name != 'all':
                time.sleep(.3)
                shot = p.call('Page.captureScreenshot', captureBeyondViewport=True)['data']
                (pathlib.Path(sys.argv[1]) / f'{name}.png').write_bytes(base64.b64decode(shot))
            return text
        finally:
            p.close()

    with concurrent.futures.ThreadPoolExecutor(2) as pool:
        text = list(pool.map(work, jobs))
print(text[0])
for (name, _), t in zip(jobs[1:], text[1:]):
    if not t.strip().endswith('ALL OK'):
        print(f'--- {name}\n{t}')
sys.exit(0 if all(t.strip().endswith('ALL OK') for t in text) else 1)
