"""Exact replacements, each found once, line endings kept: from sub import sub; sub(path, [(old, new), ...])"""
def sub(p,prs):
    s=open(p,'rb').read().decode('utf-8'); crlf='\r\n' in s; s=s.replace('\r\n','\n')
    for a,b in prs:
        assert s.count(a)==1,(s.count(a),a); s=s.replace(a,b)
    open(p,'wb').write((s.replace('\n','\r\n') if crlf else s).encode('utf-8'))
