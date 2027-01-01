#!/usr/bin/env python3
"""Serves the web version of OpenLara on this computer with the data of the PC versions of the games.

    python3 serve.py --tr1 <Tomb Raider 1 folder> --tr2 <Tomb Raider 2 folder>
                     --tr3 <Tomb Raider 3 folder> [--port 8000]

A game folder is the one that holds data (DATA) and audio or music. The files are read from there as the
page asks for them (level/1/LEVEL1.PHD, audio/2/track_05.ogg...), nothing is copied or changed.
The music of Tomb Raider 3 is read out of audio/cdaudio.wad (audio/3/track_02.wav...).
The page (index.html, OpenLara.js, OpenLara.wasm) is served from the folder of this script.
With no game folder, the page opens one in the browser ("Open Game Folder").
"""
import argparse
import io
import http.server
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
GAMES = {}  # '1', '2' or '3' -> the folder of the game
WAD_ENTRY = struct.Struct('<260sii')  # of cdaudio.wad: the name, the size and the place of a track, by its number


def find(folder, *names):
    """The path of names (a subfolder, then a file) under folder whatever their case, None if missing."""
    path = folder
    for name in names:
        try:
            entries = os.listdir(path)
        except OSError:
            return None
        match = [e for e in entries if e.lower() == name.lower()]
        if not match:
            return None
        path = os.path.join(path, match[0])
    return path


def game_file(kind, game, name):
    """The file of a game for level/<game>/<name> or audio/<game>/<name>."""
    folder = GAMES.get(game)
    if not folder or '/' in name or '\\' in name or name.startswith('.'):
        return None
    if kind == 'level' and game == '3' and name.lower().endswith('.png'):  # the pictures of TR3, as the game takes them too
        return find(folder, 'pix', name[:-4] + '.bmp')
    if kind == 'level' or name.lower() == 'main.sfx':
        return find(folder, 'data', name) or (find(folder, 'cuts', name) if game == '3' else None)
    track = re.match(r'track_(\d+)\.ogg$', name.lower())
    if track:  # the music pack of the PC version of TR2: music/TrackNN.ogg
        path = find(folder, 'music', 'Track%s.ogg' % track.group(1))
        if path:
            return path
    return find(folder, 'audio', name)


def wad_track(index):
    """The WAV file of a track of Tomb Raider 3, None if there is none."""
    path = '3' in GAMES and find(GAMES['3'], 'audio', 'cdaudio.wad')
    if not path:
        return None
    with open(path, 'rb') as wad:
        wad.seek(index * WAD_ENTRY.size)
        entry = wad.read(WAD_ENTRY.size)
        if len(entry) < WAD_ENTRY.size:
            return None
        _, size, offset = WAD_ENTRY.unpack(entry)
        if size <= 0 or offset <= 0:
            return None
        wad.seek(offset)
        data = wad.read(size)
        return data if data[:4] == b'RIFF' else None


class Handler(http.server.SimpleHTTPRequestHandler):
    extensions_map = dict(http.server.SimpleHTTPRequestHandler.extensions_map, **{'.wasm': 'application/wasm'})

    def send_head(self):
        match = re.match(r'/audio/3/track_(\d{2,3})\.wav$', self.path)
        if not match:
            return super().send_head()
        data = wad_track(int(match.group(1)))
        if data is None:
            self.send_error(404)
            return None
        self.send_response(200)
        self.send_header('Content-Type', 'audio/wav')
        self.send_header('Content-Length', str(len(data)))
        self.end_headers()
        return io.BytesIO(data)

    def translate_path(self, path):
        match = re.match(r'/(level|audio)/([123])/([^/?#]+)', path)
        if match:
            found = game_file(*match.groups())
            if found and os.path.isfile(found):
                return found
        return super().translate_path(path)

    def log_message(self, fmt, *args):
        if len(args) > 1 and str(args[1]) == '404':  # the files the page looks for and a PC version has not
            return
        super().log_message(fmt, *args)

    def log_error(self, fmt, *args):
        if args and args[0] == 404:
            return
        super().log_error(fmt, *args)


def main():
    parser = argparse.ArgumentParser(description='Serves the web version of OpenLara on this computer.')
    parser.add_argument('--tr1', metavar='DIR', help='the folder of Tomb Raider 1 (with DATA and audio)')
    parser.add_argument('--tr2', metavar='DIR', help='the folder of Tomb Raider 2 (with data and audio or music)')
    parser.add_argument('--tr3', metavar='DIR', help='the folder of Tomb Raider 3 (with data, cuts and audio)')
    parser.add_argument('--port', type=int, default=8000)
    args = parser.parse_args()

    for game, folder in (('1', args.tr1), ('2', args.tr2), ('3', args.tr3)):
        if not folder:
            continue
        if not find(folder, 'data'):
            sys.exit('no data folder in %s' % folder)
        GAMES[game] = os.path.abspath(folder)
    if not GAMES:
        print('no game folder given: press "Open Game Folder" on the page to open one in the browser')
    if not os.path.isfile(os.path.join(HERE, 'OpenLara.wasm')):
        sys.exit('OpenLara.wasm is not next to this script (build it with build.sh, or run the script of the release)')

    handler = lambda *a, **k: Handler(*a, directory=HERE, **k)
    server = http.server.ThreadingHTTPServer(('127.0.0.1', args.port), handler)  # this computer only
    base = 'http://127.0.0.1:%d/' % args.port
    if '1' in GAMES:
        print('Tomb Raider 1:  %s' % base)
    if '2' in GAMES:
        print('Tomb Raider 2:  %s?level=level/2/TITLE.TR2' % base)
    if '3' in GAMES:
        print('Tomb Raider 3:  %s?level=level/3/TITLE.TR2' % base)
    print('Ctrl+C stops the server.')
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == '__main__':
    main()
