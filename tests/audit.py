"""Audit a Floevale build using only Python's standard library (no execution)."""
from pathlib import Path
import hashlib,struct,sys
path=Path(sys.argv[1] if len(sys.argv)>1 else "dist/Floevale.exe")
raw=path.read_bytes()
def value(fmt,at):
    return struct.unpack_from("<"+fmt,raw,at)[0]
def must(b,s):
    if not b:raise SystemExit("FAIL: "+s)
    print("PASS:",s)
pe=value("I",60)
must(raw[:2]==b'MZ' and raw[pe:pe+4]==b'PE\0\0',"PE signature")
must(value('H',pe+4)==0x8664 and value('H',pe+24)==0x20b,"AMD64 PE32+")
opt=pe+24;sec=opt+value('H',pe+20)
must(value('H',opt+68)==2,"Windows GUI subsystem")
must(value("H",opt+70)&0x160==0x160,"ASLR, high entropy, NX")
intervals=[]
for k in range(value("H",pe+6)):
    s=sec+k*40;vs,rva,n,at=struct.unpack_from('<IIII',raw,s+8)
    intervals.append((rva,rva+n,at))
    flags=value('I',s+36)
    if flags&0x20000000 and flags&0x80000000:
        raise SystemExit('FAIL: section is both executable and writable')
def off(r):
    for a,b,p in intervals:
        if a<=r<b:return r-a+p
    raise ValueError("RVA not in file: "+str(r))
def string(r):
    p=off(r)
    return raw[p:raw.index(0,p)].decode('ascii')
imports=set();names=set();p=off(value("I",opt+120))
while value("I",p+12):
    dll=string(value("I",p+12)).lower()
    imports.add(dll)
    q=off(value("I",p) or value("I",p+16))
    while value("Q",q):
        name=value("Q",q);q+=8
        if name&1<<63:continue
        names.add(string(name+2))
    p+=20
allowed={'dwmapi.dll','gdi32.dll','kernel32.dll','msvcrt.dll','shell32.dll','user32.dll','wtsapi32.dll','ole32.dll','windowscodecs.dll'}
must(imports and imports<=allowed,'System DLLs only: '+', '.join(sorted(imports)))
must(not value('I',opt+112+13*8),'No delay-loaded DLL table')
must(not value('I',opt+112+14*8),'No external .NET runtime')
forbidden={'SetWindowsHookExA','SetWindowsHookExW','GetAsyncKeyState','GetWindowTextA','GetWindowTextW',
           'ShellExecuteW','ShellExecuteA','CreateProcessW','CreateProcessA','RegSetValueExW',
           'CreateServiceW','SetWindowDisplayAffinity','SetWindowsHookW','WinHttpOpen','InternetOpenW'}
must(not names&forbidden,'No named global-hook, capture exclusion, service, launcher or registry-write imports')
must({'UpdateLayeredWindow','Shell_NotifyIconW','WTSRegisterSessionNotification'}<=names,'Overlay, tray and session notifications')
must(b'level="asInvoker" uiAccess="false"' in raw,'Runs as the invoking user')
must(b'PerMonitorV2' in raw,'Per-monitor DPI manifest')
must(not value("I",opt+112+4*8),"Unsigned build (no Authenticode certificate claimed)")
must(not any(s in raw for s in [b'/workspace/',b'/home/',b'/tmp/',b'BEGIN '+b'PRIVATE KEY',b'github'+b'_pat_']),"No build workspace paths or private key markers")
print(len(raw),"bytes")
print(hashlib.sha256(raw).hexdigest()," ",path.name)


