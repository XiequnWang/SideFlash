#!/usr/bin/env python3
"""Exercise the real Sparkle installer locally without touching the installed app."""
import base64
import http.server
import os
import plistlib
import subprocess as sp
import sys
import tempfile
import time
import threading
import uuid
from pathlib import Path
from xml.etree import ElementTree as ET
os.chdir(Path(__file__).resolve().parents[1])
sys.path.insert(0,str(Path.cwd()/'Scripts'))
from appcast import make_feed

def run(*args, **kwargs):
    sp.run(args, check=True, **kwargs)


temp = tempfile.TemporaryDirectory()
here = Path(temp.name)
candidate = here/'candidate'
candidate.mkdir()
run('sh', Path.cwd()/'Source/make.sh', cwd=candidate)
release=plistlib.loads((candidate/'SideFlash.app/Contents/Info.plist').read_bytes())
target=release['CFBundleVersion']
previous=str(int(target)-1)
run('sh','Source/sparkle.sh',here/'sdk')
run('swiftc','-module-cache-path',here/'swiftcache','Tests/UpdateKey.swift','-o',here/'key')
run('clang','-O2','-Wall','-Werror','-fobjc-arc','-I.','-F',here/'sdk','-framework','Sparkle',
    '-Wl,-rpath,@executable_path/../Frameworks','-framework','Carbon','-framework','ServiceManagement',
    '-framework','ColorSync','-framework','AppKit','-framework','CoreGraphics','-framework','QuartzCore',
    '-framework','IOKit','-framework','Foundation','Tests/UpdateHost.m','-o',here/'Host')

testdir=Path(tempfile.mkdtemp(dir=str(here),prefix="trial."))
print(testdir,flush=True)
key=sp.check_output([here/'key'])
assert len(key)==64
pub=base64.b64encode(key[32:]).decode()
def sign(*args):
    return sp.check_output([here/'sdk/bin/sign_update','--ed-key-file','-',*args],input=base64.b64encode(key[:32])+b'\n').decode().strip()
class Loop(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        f=self.path.split('?')[0]
        if f not in routes: self.send_error(404);return
        data=routes[f].read_bytes()
        self.send_response(200)
        self.send_header("Content-Type","application/xml" if f.endswith("xml") else "application/octet-stream")
        self.send_header("Content-Length",str(len(data)))
        self.end_headers()
        self.wfile.write(data)
server=http.server.ThreadingHTTPServer(('127.0.0.1',0),Loop)
url='http://127.0.0.1:%d/'%server.server_port
threading.Thread(target=server.serve_forever,daemon=True).start()
for case in ('good','bad-feed','bad-dmg','same-version'):
    root=testdir/case; root.mkdir()
    apps=root/'apps';apps.mkdir()
    new=root/'new';new.mkdir()
    uuidtag='local.sideflash.t'+uuid.uuid4().hex
    for directory,build in [(apps,previous),(new,target)]:
        app=directory/'SideFlash.app'
        run('ditto',here/'candidate/SideFlash.app',app)
        run('ditto',here/'Host',app/'Contents/MacOS/PadSwitch')
        plist=app/'Contents/Info.plist'
        info=plistlib.loads(plist.read_bytes())
        info.update(CFBundleIdentifier=uuidtag,CFBundleVersion=build,SideFlashTestUpdated=build==target,
                    CFBundleShortVersionString=release['CFBundleShortVersionString'] if build==target else '1.16.2',
                    SUFeedURL=url+'appcast.xml',SUPublicEDKey=pub,SUAutomaticallyUpdate=True,
                    NSAppTransportSecurity={'NSAllowsLocalNetworking': True})
        plist.write_bytes(plistlib.dumps(info))
        run('codesign','--force','-s','-',app)
    dmg=root/'update.dmg'
    run('hdiutil','create','-quiet','-format','UDZO','-volname','SideFlash Test','-fs','HFS+','-srcfolder',new,dmg)
    signature=sign('-p',dmg)
    rss=make_feed(info,dmg,url+'update.dmg','<p>Local integration test</p>',signature)
    if case=='same-version':
        rss.find('channel/item/{http://www.andymatuschak.org/xml-namespaces/sparkle}version').text=previous
    feed=root/'appcast.xml'
    ET.ElementTree(rss).write(feed, encoding="utf-8", xml_declaration=True)
    sign(feed)
    if case=='bad-dmg':
        with dmg.open('r+b') as f:
            f.seek(64); b=f.read(1); f.seek(64);f.write(bytes([b[0]^1]))
    if case=='bad-feed':
        feed.write_bytes(feed.read_bytes().replace(b'Local integration test',b'Invalid integration test'))
    routes={'/appcast.xml':feed,'/update.dmg':dmg}
    print('Testing',case,flush=True)
    path=apps/'SideFlash.app'
    p=sp.Popen([path/'Contents/MacOS/PadSwitch'])
    start=time.monotonic();events=apps/'events.txt';prev=''
    try:
        while time.monotonic()-start<75:
            data=events.read_text() if events.exists() else ''
            if prev!=data:
                print('%.2f'% (time.monotonic()-start),data[len(prev):].rstrip(),flush=True);prev=data
            if 'launch '+target in data or 'finished ' in data:break
            time.sleep(.2)
    finally:
        if p.poll() is None:
            try:p.wait(timeout=3)
            except sp.TimeoutExpired:p.terminate();p.wait(timeout=4)
    result=plistlib.loads((path/'Contents/Info.plist').read_bytes())
    run('codesign','--verify','--deep','--strict',path)
    if case=='good':
        assert all(x in data for x in ['automatic','found '+target,'downloaded','verified','held while busy','restart','launch '+target]),data
        assert result['CFBundleVersion']==target
    else:
        assert 'finished ' in data and 'restart' not in data and 'verified' not in data and result['CFBundleVersion']==previous,data
        if case=='bad-feed':assert 'finished 1000' in data and 'found '+target not in data
        if case=='same-version':assert 'finished 1001' in data and 'found '+target not in data
        if case=='bad-dmg':assert 'downloaded' in data and 'finished 4005' in data
    print('PASS',case,flush=True)

server.shutdown()
server.server_close()
