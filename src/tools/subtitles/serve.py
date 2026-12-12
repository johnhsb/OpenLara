#!/usr/bin/env python3
# Local server of the subtitle sync editor (subtitle_sync.html)
#
# Serves the editor with the TR2 and TR3 cutscene subtitles read from the
# sources, the voices of the games (TR2: the music folder, TR3: the tracks of
# audio/cdaudio.wad, decoded by ffmpeg), and writes the edited lines back: the
# /* CUTn */ block of src/lang.h (STR_TR2_SUBS, STR_TR3_SUBS) or of the UTF-8
# strings of src/lang/ko.h ("// TR2 subtitles", "// TR3 subtitles"), then for
# Korean runs tools/glyphs/ko_glyphs.py to regenerate the glyph encoded strings
# the game is built with, and builds on request.
#
# usage: python3 serve.py [--music <TR2>/music] [--wad <TR3>/audio/cdaudio.wad] [--font <font.ttf>] [--port 8765] [--src <src dir>]
# ko_glyphs.py requires Pillow, the TR3 voices ffmpeg

import argparse, json, os, re, shutil, struct, subprocess, sys, threading, webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

HERE = os.path.dirname(os.path.abspath(__file__))
PAGE = os.path.join(HERE, 'subtitle_sync.html')
FONTS = [  # Malgun Gothic matches the glyphs already in the bitmap
    'C:/Windows/Fonts/malgun.ttf',
    '/Library/Fonts/malgun.ttf',
    os.path.expanduser('~/Library/Fonts/malgun.ttf'),
    '/usr/share/fonts/truetype/malgun/malgun.ttf',
    '/System/Library/Fonts/AppleSDGothicNeo.ttc',
    '/usr/share/fonts/truetype/nanum/NanumGothic.ttf',
]

GAMES = ('TR2', 'TR3')
# the cdaudio.wad entry (the engine track) of each TR3 cutscene, gameflow.h TRACK_TR3_CUT_n
TR3_TRACKS = {'CUT3': 62, 'CUT5': 63, 'CUT6': 64, 'CUT4': 65, 'CUT12': 66, 'CUT2': 67,
              'CUT1': 68, 'CUT9': 69, 'CUT8': 70, 'CUT11': 71, 'CUT7': 72}

args = None
lock = threading.Lock()
wav_cache = {}


def lang_file(lang):
    return os.path.join(args.src, 'lang.h' if lang == 'en' else os.path.join('lang', 'ko.h'))


def read_text(path):
    raw = open(path, 'rb').read()
    bom = raw.startswith(b'\xef\xbb\xbf')
    text = raw[3 if bom else 0:].decode('utf-8', 'surrogateescape')  # lang.h holds some bytes of other encodings, kept as they are
    eol = '\r\n' if '\r\n' in text else '\n'
    return text.replace('\r\n', '\n'), bom, eol


def write_text(path, text, bom, eol):
    data = text.replace('\n', eol).encode('utf-8', 'surrogateescape')
    open(path, 'wb').write((b'\xef\xbb\xbf' if bom else b'') + data)


def section(text, lang, game):
    # the range of the text holding the cutscene subtitles of the game
    if lang == 'en':
        start = text.index('#define STR_%s_SUBS' % game)
        end = text.index('\n\n', start)
    else:  # the UTF-8 strings of ko.h, the glyph encoded ones after "#endif" are generated from them
        a = text.index('#if 0')
        start = text.index('// %s subtit' % game, a)
        end = text.index('\n// ', start) + 1  # the comment of the next group of strings
        if end > text.index('#endif', a):
            raise ValueError('ko.h: the %s subtitles run into #endif' % game)
    return start, end


def blocks(text, lang, game):
    # {CUTn: (first line, end line, lines)} of the strings of each cutscene
    start, end = section(text, lang, game)
    lines = text.split('\n')
    first = text.count('\n', 0, start)
    last = text.count('\n', 0, end)
    out = {}
    i = first
    while i <= last:
        m = re.search(r'/\*\s*(CUT\d+)\s*\*/', lines[i])
        if m:
            j = i + 1
            while j < len(lines) and lines[j].strip().startswith('"'):
                j += 1
            out[m.group(1)] = (i + 1, j, lines[i + 1:j])
            i = j
        else:
            i += 1
    return out


def subs(lang):
    text, _, _ = read_text(lang_file(lang))
    res = []
    for game in GAMES:
        for name, (_, _, lines) in blocks(text, lang, game).items():
            raw = ''.join(''.join(re.findall(r'"((?:[^"\\]|\\.)*)"', l)) for l in lines)
            raw = re.sub(r'\\(.)', r'\1', raw)  # the C escapes (\" \\), apply() writes them again
            res.append({'name': '%s:%s' % (game, name), 'raw': raw})
    return res


def escape(s):
    return s.replace('\\', '\\\\').replace('"', '\\"')


def apply(lang, cut, cues):
    if lang not in ('en', 'ko'):
        raise ValueError('unknown language: %s' % lang)
    last = -1
    for c in cues:
        t, s = c['t'], c['text']
        if not isinstance(t, int) or t < 0:
            raise ValueError('bad time: %r' % t)
        if t < last:
            raise ValueError('the start times go back at [%d]' % t)
        if '\n' in s or '\r' in s or '[' in s or ']' in s:
            raise ValueError('a line may not hold a line break or brackets: %r' % s)
        last = t
    game, _, name = cut.partition(':')
    if game not in GAMES:
        raise ValueError('unknown cutscene: %s' % cut)
    path = lang_file(lang)
    text, bom, eol = read_text(path)
    found = blocks(text, lang, game)
    if name not in found:
        raise ValueError('%s has no %s %s block' % (os.path.basename(path), game, name))
    a, b, old = found[name]
    new = ['    "[%d]%s"' % (c['t'], escape(c['text'])) for c in cues] or ['    ""']  # no lines: an empty string keeps the slot
    if lang == 'en' and old and old[-1].rstrip().endswith('\\'):  # a macro, only the last line of its last block ends it
        new = [l + ' \\' for l in new]
    elif lang == 'en':
        new = [l + ' \\' for l in new[:-1]] + new[-1:]
    lines = text.split('\n')
    lines[a:b] = new
    write_text(path, '\n'.join(lines), bom, eol)
    return '%s: %s %s %d lines' % (os.path.relpath(path, args.src), game, name, len(cues))


def tr3_voice(name):
    # the cutscene's track of cdaudio.wad (MS ADPCM, which browsers don't play) as 16-bit PCM WAV
    if name in wav_cache:
        return wav_cache[name]
    track = TR3_TRACKS[name]
    with open(args.wad, 'rb') as f:
        f.seek(track * 268)  # name[260], size, offset
        entry = f.read(268)
        size, offset = struct.unpack_from('<ii', entry, 260)
        f.seek(offset)
        data = f.read(size)
    ffmpeg = shutil.which('ffmpeg')
    if not ffmpeg:
        raise RuntimeError('the TR3 voices need ffmpeg')
    p = subprocess.run([ffmpeg, '-loglevel', 'error', '-f', 'wav', '-i', 'pipe:0', '-ac', '1', '-ar', '22050', '-c:a', 'pcm_s16le', '-f', 'wav', 'pipe:1'],
                       input=data, capture_output=True)
    if p.returncode != 0:
        raise RuntimeError('ffmpeg failed: %s' % p.stderr.decode('utf-8', 'replace')[-500:])
    wav_cache[name] = p.stdout
    return p.stdout


def run(cmd, cwd=None):
    p = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
    out = (p.stdout + p.stderr).strip()
    if p.returncode != 0:
        raise RuntimeError('%s failed:\n%s' % (' '.join(cmd), out[-3000:]))
    return out


def glyphs():
    font = args.font or next((f for f in FONTS if os.path.exists(f)), None)
    if not font:
        raise RuntimeError('no Korean font found, give one with --font')
    out = run([sys.executable, os.path.join(args.src, 'tools', 'glyphs', 'ko_glyphs.py'), os.path.join(args.src, 'lang'), font])
    return out + ' (font %s)' % os.path.basename(font)


def build():
    script = os.path.join(args.src, 'platform', 'osx', 'build.sh')
    if sys.platform != 'darwin' or not os.path.exists(script):
        raise RuntimeError('the build runs on macOS only, build the game as usual')
    log = []
    for opt in ([], ['-d']):
        out = run(['bash', script] + opt)
        log.append(next((l for l in reversed(out.splitlines()) if '빌드 완료' in l or 'BUILD SUCCEEDED' in l), 'built %s' % ('Debug' if opt else 'Release')))
    return '\n'.join(log)


class Handler(BaseHTTPRequestHandler):
    def send(self, code, body, ctype='application/json; charset=utf-8'):
        data = body if isinstance(body, bytes) else body.encode('utf-8')
        self.send_response(code)
        self.send_header('Content-Type', ctype)
        self.send_header('Content-Length', str(len(data)))
        self.send_header('Cache-Control', 'no-store')
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        path = self.path.split('?')[0]
        if path in ('/', '/index.html', '/subtitle_sync.html'):
            return self.send(200, open(PAGE, 'rb').read(), 'text/html; charset=utf-8')
        if path == '/api/subs':
            try:
                return self.send(200, json.dumps({'ko': subs('ko'), 'en': subs('en'), 'music': bool(args.music), 'wad': bool(args.wad)}, ensure_ascii=False))
            except Exception as e:
                return self.send(500, json.dumps({'error': str(e)}))
        if path.startswith('/audio/') and args.music:
            name = os.path.basename(path[len('/audio/'):])
            file = os.path.join(args.music, name)
            if re.fullmatch(r'[\w.-]+', name) and os.path.isfile(file):
                return self.send(200, open(file, 'rb').read(), 'audio/ogg')
        if path.startswith('/tr3audio/') and args.wad:
            name = path[len('/tr3audio/'):]
            if name in TR3_TRACKS:
                try:
                    return self.send(200, tr3_voice(name), 'audio/wav')
                except Exception as e:
                    return self.send(500, json.dumps({'error': str(e)}))
        self.send(404, json.dumps({'error': 'not found'}))

    def do_POST(self):
        if self.path != '/api/apply':
            return self.send(404, json.dumps({'error': 'not found'}))
        try:
            req = json.loads(self.rfile.read(int(self.headers.get('Content-Length', 0))))
            with lock:
                log = [apply(req['lang'], req['cut'], req['cues'])]
                if req['lang'] == 'ko':
                    log.append(glyphs())
                if req.get('build'):
                    log.append(build())
            self.send(200, json.dumps({'log': '\n'.join(log)}, ensure_ascii=False))
        except Exception as e:
            self.send(400, json.dumps({'error': str(e)}, ensure_ascii=False))

    def log_message(self, fmt, *a):
        pass


def main():
    global args
    p = argparse.ArgumentParser(description='Local server of the subtitle sync editor')
    p.add_argument('--src', default=os.path.normpath(os.path.join(HERE, '..', '..')), help='the src directory of OpenLara')
    p.add_argument('--music', help='the music folder of TR2 (Track02.ogg ...)')
    p.add_argument('--wad', help='audio/cdaudio.wad of TR3')
    p.add_argument('--font', help='the Korean font for new glyphs (Malgun Gothic matches the old ones)')
    p.add_argument('--port', type=int, default=8765)
    p.add_argument('--no-browser', action='store_true')
    args = p.parse_args()
    if args.music:
        args.music = os.path.expanduser(args.music)
    if args.wad:
        args.wad = os.path.expanduser(args.wad)
    url = 'http://127.0.0.1:%d/' % args.port
    server = ThreadingHTTPServer(('127.0.0.1', args.port), Handler)
    print('subtitle sync editor: %s (src %s)' % (url, args.src))
    if not args.no_browser:
        webbrowser.open(url)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == '__main__':
    main()
